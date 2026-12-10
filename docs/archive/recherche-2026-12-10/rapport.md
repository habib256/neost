# Six relevés du fer attendent encore NeoST

Recherche du 2026-12-10, synthèse de cinq notes (vidéo et GLUE, CPU et bus, son et E/S, TT et
Falcon, collections et communautés). Chaque affirmation sur le matériel porte son grade NeoST :
**A** mesure sur machine réelle, **B** document primaire, **C** ROM désassemblée, **D** autre
émulateur, RTL ou FPGA, **E** affirmé sans source, **F** inconnu.

Pour aucune des six machines, la recherche n'a trouvé de source de la qualité des tests BLiTTER
de Cyprian. Ceux-ci réunissent trois choses : un programme publié, des photos de sa sortie sur un
STE réel, et l'accord de l'auteur. Ailleurs, il manque toujours au moins un des trois. Soit le
relevé est de grade A mais sans licence, ou son binaire est réservé aux membres d'atari-forum. Soit
le programme est libre mais ses attendus viennent d'un émulateur (grade D). Six relevés de grade A
restent pourtant exploitables. Leurs valeurs publiées se citent comme des faits, sans permission :

- les **captures OSSC des bordures d'overscan** d'un STfm dans ses quatre wakestates et d'un STe ;
- les **relevés du hardscroll à 4 px** de Paulo Simoes et de Nicolas Pomarède ;
- la **loi de volume YM2149 de gwEm**, mesurée à l'oscilloscope ;
- la **ligne SOUND DMA d'HWTST** ;
- les **débits NemBench, CoreMark et CENTEK** du TT et du Falcon. Ils mesurent entre autres une
  perte de 25 % de débit de la ST-RAM du Falcon en True Color, un nombre que NeoST tient
  aujourd'hui pour inconnu ;
- les **cartes de bus errors du TT et du Falcon** d'Hatari. NeoST les a déjà encodées et les
  contrôle par empreinte dans le selftest, mais ne rejoue pas leurs programmes de bout en bout.

Ces relevés comptent parce qu'ils jugent ce qu'aucun RTL ne juge : la géométrie visible, le
partage du bus avec la vidéo, les états d'attente. Hors bus errors, NeoST n'a aujourd'hui aucun
verdict `hardware` sur le TT et le Falcon. Côté CPU nu, rien de public ne dépasse le grade D.

## Ce qui manque presque partout : le binaire, la licence ou le fer

Le critère « Cyprian » exige que l'attendu vienne du silicium et que le programme puisse être
rejoué. Les cinq axes de recherche bloquent aux mêmes endroits.

**Les sites de relevés.** Sur atari-forum, les pièces jointes sont réservées aux membres
connectés : « You do not have the required permissions to view the files attached to this post »
([atari-forum p=236046](https://www.atari-forum.com/viewtopic.php?p=236046)). Les fils les plus
riches sont donc lisibles mais pas rejouables sans compte. C'est le cas d'HWTST, des programmes de
hardscroll de ljbk, des captures NemBench et des schémas d'ijor.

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

## NeoST exploite déjà neuf sources, dont deux seulement à l'échelon `hardware`

Le tableau sépare ce qui est rejoué de ce qui est seulement cité. Les statuts ont été contrôlés
dans le dépôt le 2026-12-10.

| Source | Machines | Grade | Licence | Usage actuel dans NeoST |
|---|---|---|---|---|
| Hatari `tests/buserror/results` : `st`, `mst4`, `ste`, `mste4` | 1040 STF, Mega ST4, STE, Mega STE (carte VME Crazy Dots) | [A] tiers, révision des puces non consignée | GPL-2.0+ | Rejoué de bout en bout : `tools/run_hatari_suite.py`, 8 cas `hardware` |
| Hatari `tests/buserror/results` : `tt_{b,w}`, `fal_{c,n}_{b,w}` | TT sous TOS 3.06 ; Falcon en mode compatible et en mode normal | [A] tiers ; `fal_n` corrigé à la main en 2021 | GPL-2.0+ | **Pas rejoué** par `run_hatari_suite.py`. Les plages sont encodées dans `src/core/Bus.cpp` (TT, l. 843-857), et le selftest compare une empreinte FNV-1a du décodage aux relevés (`tests/selftest_logic.cpp`, l. 1368-1378 pour le Falcon, l. 1635-1643 pour le TT) |
| HWTST de ljbk, horloges CPU/MFP et rapport de vitesse du Mega STE | Mega STE, STE, STF, Mega ST4 | [A] tiers | Aucune ; pièce jointe réservée aux membres | `tools/run_hwtst_loop.py`, `hardware`. La boucle reconstruite est [F] |
| Table YM 16×16×16 de Paulo Simoes | « real ST/STF » | [A] déclaré, transmis par [D] | GPL-2.0 (copie Hatari) | Table par défaut de `YM2149.cpp`, citée [D] |
| WSDETECT de Troed | ST, wakestates | Attendus tirés du source, échelon `rom` | CC0 | `tools/run_wsdetect.py`, 7 cas |
| Images Pasti `.stx` | Lecture du WD1772 sur ST | [A] pour le contenu, [C] pour le format | Images surtout commerciales | Lecteur STX |
| Cartouche Field Service du Mega STE | Mega STE | [C] | ROM Atari, média privé | `run_megaste_diag.py`, échelon `rom` |
| fx68k | 68000 | [D] RTL | GPL-3.0 | `run_fx68k_bench.py`, échelon `rtl` |
| SingleStepTests `m68000` | 68000 | [D] (microcode de MAME) | MIT | `tools/run_moira_runner.sh`, hors paliers |

**Correction des notes sur les bus errors du TT et du Falcon.** La note sur le TT et le Falcon les
dit « déjà intégrés », ce qui est vrai à moitié :

- **Ce qui est contrôlé.** `docs/TT_BRINGUP.md` et `docs/FALCON_BRINGUP.md` disent juste
  (« [A] Le selftest compare les réponses BERR… »), mais ce contrôle porte sur la table de décodage
  du modèle.
- **Ce qui ne l'est pas.** NeoST ne lance jamais `buserr_b.prg`/`buserr_w.prg` sous TOS sur un TT
  ou un Falcon émulé. Ce rejeu exercerait aussi le chemin d'exception du 68030 et le gestionnaire
  du programme.
- **Les réserves sur les relevés.** Le relevé du Falcon en mode normal a été pris avec une carte
  Magnum qui intercepte `$FF8060-$FF8063`. Il a été corrigé d'après un témoignage : « Stock Falcons
  generate a bus error here. Thanks to Christian Zietz for the hint! »
  ([Hatari 95ba6079](https://github.com/hatari/hatari/commit/95ba60799cb9edc8f9ef77cc2f6aa07b33db40bf)).
  Ces quatre octets sont donc de grade [E] relayé, pas [A]. NeoST ne mentionne ni la carte Magnum
  ni ce commit. Les six verdicts manquent aussi au tableau de `docs/REFERENCE_LADDER.md`.

**HWTST et le son DMA.** `TODO.md` note des fréquences « son DMA à 50 066 Hz concordants ». Mais
`run_hwtst_loop.py` ne juge pas la ligne SOUND DMA : le banc ne contrôle que la vitesse CPU et le
quartz MFP.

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

La page publie la boucle d'overscan et sert huit PNG (HTTP 200 vérifié). Elle ne donne ni auteur,
ni licence, ni révision de carte. L'attribution à Anders Eriksson n'est qu'une inférence.

**Pourquoi c'est important pour NeoST.** `TODO.md` garde ouvert l'item `screen/flixfull.prg` en
[F] : « NeoST est 4 px à gauche d'Hatari… Tranche : une capture sur machine. » La réserve [F] de
`shforstv` sur le repère horizontal attend elle aussi une capture réelle. L'OSSC n'échantillonne pas
la même origine que NeoST, donc une constante de décalage par machine est inévitable. Les mesures
**relatives** se jugent pourtant sans elle :

- les écarts entre wakestates (51/48/51/49 px à gauche) ;
- l'écart entre bordure gauche et droite ;
- le décalage de 4 px par rapport à ST-LOW, mesuré dans une même capture.

C'est le témoin que réclament ces items. L'hypothèse reste à vérifier : réassembler la boucle,
puis mesurer la sortie NeoST dans le même repère.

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
garderait que les cas stables, jugés qualitativement (plans décalés ou non). Les binaires
demandent un compte du forum, et aucune licence n'est énoncée.

Un fait isolé s'y ajoute, de grade [A] en une phrase. Steven Seagal a mis à 1 le bit 0 de
`$FF820A` (synchro externe) sur un STE avec un moniteur CRT : « instant black display, reset
necessary » ([atari-forum p=291746](https://www.atari-forum.com/viewtopic.php?p=291746)). NeoST
mémorise et relit ce bit sur STE, d'après la feuille 10 du ST-4081 ([B], `Shifter.cpp:1997`). Je
n'ai trouvé en revanche aucun effet de ce bit sur l'image ST/STE : c'est un écart probable, à
confirmer.

### Le son : loi de volume YM et fréquence DMA

**La loi de volume YM de gwEm.** Gareth Morris l'a mesurée « on my Atari Mega2 ST and a Tektronic
digital oscilloscope », sur une voie seule, normalisée à $F = 1. Ses 16 valeurs vont de .000 à
1.00 ($8 = .069, $C = .287, $E = .648). C'est le seul relevé YM publié avec sa machine et son
instrument, grade [A], sans licence : citer les valeurs, ne rien redistribuer
([Alive 9](https://alive.atari.org/alive9/ymvolum.php)). C'est un relevé nouveau pour NeoST. Il
jugerait la forme de la loi par voie, en comparant une colonne de `dacTable()`. Il ne juge pas le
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

## Pour le TT et le Falcon, le débit mémoire est le seul juge du fer

Aucun programme de test VIDEL, DSP, Crossbar, SCSI, SCC ou PMMU n'a été trouvé avec une sortie
relevée sur un TT ou un Falcon. Il ne reste que des **benchmarks chiffrés sur des machines
nommées**. Ils sont grossiers, mais de grade A, et c'est précisément ce que NeoST n'a pas.

### NemBench 2.1, le plus riche

**Falcon d'origine (Xerus).** « control key down (not activated CPX or ACC) and RGB monitor:
640x400x2C RGB 68030-16MHz » ([atari-forum p=212023](https://www.atari-forum.com/viewtopic.php?p=212023),
grade [A]). Le même relevé est fait en True Color :

| Accès linéaire, ST-RAM | 2 couleurs | True Color | Rapport |
|---|---|---|---|
| Lecture 32 bits | 5,475 Mo/s | 4,113 Mo/s | 0,75 |
| Écriture 32 bits | 6,660 Mo/s | 4,983 Mo/s | 0,75 |
| Copie 32 bits | 3,336 Mo/s | 2,501 Mo/s | 0,75 |

Les lectures en cache, elles, ne bougent pas. Ce **rapport de 0,75 est une mesure [A] de la
contention vidéo de la ST-RAM**, que `docs/FALCON_BRINGUP.md` note sans chiffre. Il est compatible
avec l'analyse de Rodolphe Czuba : le VIDEL lit « par BURST de 17 LONG… 3, 1, 1, … 1 » et prend
32 % du bus en True Color. Cette analyse reste de grade [E], affirmée sans relevé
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

**Le blocage** : le binaire de NemBench et sa licence restent introuvables. L'auteur est seulement
nommé « TITAN » par CENTEK. Sans binaire, il faudrait reconstruire ses boucles, et le jugement
tomberait au rang de calcul.

### CoreMark de Christian Zietz, le plus facile à lancer

Le tableau CoreMark donne des scores de machines réelles, grade [A] tiers, sur les lignes de
machines :

- **ST, Mega ST et Mega STE** : 1,92 à 8 MHz ;
- **Mega STE à 16 MHz** : 2,12 sans cache, 3,62 avec ;
- **Falcon** : 3,17 à 8 MHz en 16 couleurs, 5,38 à 16 MHz en True Color, 6,49 à 16 MHz en ST haute ;
- **TT** : 7,80 sur la ligne « TT 68030 @ 16 MHz », 8,70 sur la ligne « Ran from ST-RAM »
  (fréquence de cette ligne à relire dans le message source).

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

**GemBench** ne donne que des pourcentages contre une référence interne
([AtariAge t=286578](https://forums.atariage.com/topic/286578-atari-falcon-dram-wait-states/)).
CENTEK le juge lui-même « not serious » (`CT2B_BNH.TXT`,
[bench.zip](http://centek.free.fr/atari/ct2/bench.zip)).

**Les notes de `crossbar.c` d'Hatari** sont mesurées « on a real Falcon ». Elles portent sur
SNDINT selon le bit 0 de `$FF8900` et sur le mode boucle verrouillé pendant le DMA. Ce sont de
l'[A] relayé sans programme, déjà citées [D] dans `Crossbar.cpp`
([crossbar.c @ 36a8acf0](https://github.com/hatari/hatari/blob/36a8acf02bb3f08749d1a4db165f85328e60793b/src/falcon/crossbar.c)).

**Le prochain saut de grade (B, pas A)** viendra du décapsulage du VIDEL. Sa puce est délayée et le
Combel est « fully traced » au 16 octobre 2026. La netlist est annoncée, mais pas encore publiée
([mikrosk.github.io/decap](https://mikrosk.github.io/decap)).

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
| Bus errors TT et Falcon d'Hatari, rejeu de bout en bout | TT, Falcon | [A] ; [E] sur `$FF8060-63` du `fal_n` | GPL-2.0+ | Faible : 6 cas dans `run_hatari_suite.py`, profils et mode de bus du Falcon | Aucune |
| Ligne SOUND DMA d'HWTST | STE, Mega STE | [A] | Valeurs citables | Faible : sonde Timer A contre fins de trame DMA, ±1 Hz | Aucune pour les valeurs |
| Loi YM de gwEm | Mega ST | [A] | Aucune ; valeurs citables | Faible : extraire une voie de `dacTable()` | Aucune pour les valeurs |
| Captures OSSC des bordures | STfm WS1-4, STe | [A] | Aucune | Moyen : réassembler la boucle, recadrer, compter les pixels | Auteur de la page, pour les PNG et le binaire |
| CoreMark | ST à TT et Falcon | [A] (lignes réelles) | NOASSERTION | Faible : binaire en AUTO, lire le score | C. Zietz, pour versionner |
| NemBench 2.1 | Falcon, TT | [A] | Inconnue ; binaire introuvable | Moyen : trouver le binaire, lire l'écran texte | Auteur inconnu (« TITAN ») |
| CENTEK `bench.zip` | Falcon | [A] « ORIGINAL F030 », [E] analyse | Publication interdite sans accord écrit | Comparaison de chiffres | R. Czuba, pour versionner |
| Hardscroll de ljbk | STF WS1-4 | [A] texte | Aucune ; binaires réservés aux membres | Moyen : compte atari-forum ou réécriture | P. Simoes |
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
- **le rapport 0,75 de NemBench** remplace un [F] du Falcon par un [A].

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

## Prochaines étapes pour NeoST, par priorité

Ce sont des constats et des pistes, sans engagement public.

**Intégrables maintenant, sans permission**

1. **Rejouer les bus errors du TT et du Falcon de bout en bout.** Ajouter `buserror-tt-{b,w}` et
   `buserror-falcon-{compat,normal}-{b,w}` à `run_hatari_suite.py`, en échelon `hardware`.
   - Le commentaire du code doit citer la correction Magnum ([E] relayé) sur `$FF8060-$FF8063`,
     Hatari `95ba6079`.
   - Ajouter les six lignes, et les deux empreintes du selftest, à `docs/REFERENCE_LADDER.md`.
2. **Juger la fréquence du son DMA.** Ajouter à `run_hwtst_loop.py`, ou à une sonde voisine, un
   verdict SOUND DMA : 50 067 Hz sur STE, 50 067 à 50 068 Hz sur Mega STE, à ±1 Hz, grade [A], fil
   t=24853.
3. **Comparer la loi de volume YM.** Confronter la loi mono-voie de `YM2149::dacTable()` aux
   16 valeurs de gwEm et consigner l'écart en [A], sans redistribuer la table.
4. **Monter un banc OSSC.** Réassembler la boucle publiée et mesurer, dans NeoST, les bordures en
   STfm WS1 à WS4 et en STe. Juger d'abord les grandeurs relatives : écarts entre wakestates,
   rapport gauche/droite, 4 px par rapport à ST-LOW, 9 lignes de fond. Puis rouvrir les items
   `flixfull` et `shforstv` du `TODO.md` avec ce témoin.
5. **Vérifier le bit 0 de `$FF820A` sur STE.** Il donne un écran noir sur le fer ([A]), mais semble
   sans effet sur l'image dans NeoST. À confirmer, puis à inscrire au `TODO.md`.
6. **Lancer CoreMark localement.** Lancer `coremark-68k.zip` en local, sans le versionner, sur ST,
   Mega STE à 8 et 16 MHz, Falcon dans les trois modes et TT. Comparer aux scores publiés après
   avoir relu la configuration de chaque ligne.
7. **Poser deux oracles de grade D/E, en priorité basse.**
   - `div68kCycleAccurate.c`, comme oracle de cycles dans `neost-selftest` ;
   - la cible Atari de cputest, en échelon D, pour les trames d'erreur dans le vrai plan mémoire.

**Utiles avec l'accord d'un auteur**

8. **Paulo Simoes (ljbk)** : licence de `4bit.prg`, `beemove0.prg` et `beeshft0/1/2.prg` ; protocole
   et machine de la table YM 16³.
9. **Cyprian** :
   - ses relevés NemBench du TT ;
   - les « good test programs » remerciés par Steem SSE ;
   - le cas échéant, l'exécution du kit de mesure TT, Falcon et Mega STE déjà décrit au `TODO.md`.
10. **Christian Zietz** :
    - licence du portage CoreMark ;
    - configuration des machines de son tableau ;
    - provenance de `blitemu` : a-t-il été relevé sur un STE ?
11. **L'auteur de la page OSSC (domaine ae.dhs.nu, DHS)** : droit de versionner les huit PNG et le
    binaire, révision des cartes.
12. **Rodolphe Czuba** : accord écrit pour versionner les fichiers CENTEK.
13. **ijor (Jorge Cwik)** : pièces jointes et licence des schémas des fils t=29658 (Shifter) et
    t=30241 (MMU).
14. **Miro Kropáček** : date et conditions de publication de la netlist du VIDEL et du Combel.
15. **qq1975b et Xerus** : configuration exacte de leurs Falcon (révision de carte, FPU à 32 MHz).

## Recherches non abouties

Ces recherches n'ont pas abouti ; cela ne prouve pas que les sources n'existent pas.

**Binaires et auteurs introuvables**

- Binaire et licence de **NemBench 2.1**, de **GemBench 6** et d'**HWTST** (ce dernier réservé aux
  membres d'atari-forum).
- **Auteur de la page OSSC**, et révision des cartes STfm et STe mesurées.
- Identité de `FRACTAL.PRG (v2)` de CENTEK : est-ce le *Fraktal* déjà joué par NeoST ?

**Documents et sources non lus**

- La page wiki **`ST_STE_Scanlines` de Troed** : la copie Wayback n'a rendu que le bandeau. La
  conférence STNICCC 2015 n'a pas été visionnée, et ses traces d'analyseur logique n'ont pas été
  retrouvées.
- La **documentation des tests matériels de Steem SSE** et les notes de `SSEShifter.cpp`. C'est la
  piste la plus prometteuse qui reste ouverte.
- Les fils de mesures d'**exxosforum**, hors celui de Cyprian. Ils ne sont pas indexés par les
  moteurs, et atari-forum bloquait par intermittence derrière Cloudflare (p=238938 non lu).
- Les **pages de projets de chzsoft.de** (la version anglaise rend 404) : aucune mesure de la GSTMCU
  ou de la MMU trouvée.
- La **licence EEMBC amont de CoreMark**, non relue.

**Origines inconnues**

- Le **fil d'origine de la table YM de Paulo Simoes** (2011-2012) et le fil EAB où Toni Wilen décrit
  sa vérification de cputest sur le fer.
- Le résultat du test de Cyprian sur la lecture synchronisée du compteur DMA du STE, sur STE, Mega
  STE et TT, annoncé dans t=24853.
- Les **relevés de Christian Zietz pour `blitemu`**, absents des archives hatari-devel interrogées.

**Sujets où aucune source n'a été trouvée**

- **TT et Falcon** : relevés de registres VIDEL sur moniteur réel, oscillogrammes de synchro,
  modes vidéo du TT, phases SCSI, IACK des deux MFP et du SCC, blitter du Falcon, débit du port
  hôte du DSP, vecteurs de test DSP56001 de Motorola.
- **ST et STE** : écritures de palette mesurées à l'oscilloscope (Spectrum 512), contention
  DMA/vidéo, cache du Mega STE en vidéo, LMC1992, RTC RP5C15, et disquette libre relue sur un vrai
  WD1772.
