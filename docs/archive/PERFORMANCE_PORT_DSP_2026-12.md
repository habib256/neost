# Port hôte du DSP du Falcon et cadence de BadMooD Hangar : relevés de décembre 2026 (dossier clos)

Ce que couvre cette archive : les mesures de **temps invité** de décembre 2026 sur le port hôte du DSP du Falcon030 de série
(DSPBench, BUS030, Nimbench, Warum mot par mot) et sur la cadence de BadMooD 2.01 dans Hangar, NeoST face à Hatari.
Texte d'origine de [`docs/PERFORMANCE.md`](../PERFORMANCE.md) § 9 (à partir de la ligne 560, sous-sections « Cadence produite
par le Falcon invité » à « Flux séquentiel de mots vers le DSP »), sorti de ce document lors du nettoyage du 2027-01-01.
Les documents vivants qui y renvoient : [PERFORMANCE § 9](../PERFORMANCE.md#9-badmood-201-dans-hangar-neost-face-à-hatari-2026-12-10),
[FALCON_BRINGUP § Port hôte vu du 68030](../FALCON_BRINGUP.md#port-hôte-vu-du-68030) et
[HATARI_DIVERGENCES § 17](../HATARI_DIVERGENCES.md#bande-passante-de-la-st-ram-en-true-color--nembench-21-écart-voulu-ne-pas-réaligner).

> Les relevés sont dans l'ordre où ils ont été faits : chaque section appelle « modèle actuel » ou « NeoST livré » l'état
> de son jour, dépassé par la suivante. L'état livré et le tableau des variantes écartées sont dans
> [FALCON_BRINGUP § Port hôte vu du 68030](../FALCON_BRINGUP.md#port-hôte-vu-du-68030) ; l'écart de débit avec Hatari dans
> [HATARI_DIVERGENCES § 17](../HATARI_DIVERGENCES.md#bande-passante-de-la-st-ram-en-true-color--nembench-21-écart-voulu-ne-pas-réaligner).
> Les passages que ces deux documents ont gardés mot pour mot (méthodes, tableaux en vigueur, recalage du 29 décembre) ne
> sont pas répétés ici : un renvoi les remplace.
> Le banc Hangar (installation, commandes, débit hôte) reste dans
> [PERFORMANCE § 9](../PERFORMANCE.md#9-badmood-201-dans-hangar-neost-face-à-hatari-2026-12-10) ; « le banc ci-dessus » et
> « la première mesure » y renvoient.
>
> Débit 16 bits vers le DSP (ST-RAM → DSP, DSPBench), valeurs successives : 1,853 (5 + 5) ; 1,969 (5 + 4) ; 2,175
> (trois horloges par octet après une lecture physique de ST-RAM) ; 2,337 (recouvrement de deux horloges par paire) ;
> 2,278 relevé le 29 décembre 2026 ; 2,347 du 29 au 30 décembre (alternance deux puis trois, retirée) ; 2,278 gardé.
> Fer : 2,343 Mo/s.

## BadMooD Hangar : changements de tampon VIDEL par seconde invitée

[D] 241 captures consécutives, soit 240 intervalles d'environ 1/60 s. Une image
est comptée lorsque la variation absolue moyenne des canaux RGB dépasse un niveau
dans le tiers horizontal central, entre 1/3 et 3/5 de la hauteur. Cette zone suit le
décor pendant la rotation. Les deux états commencent dans la même salle avec une
phase d'animation propre à chaque émulateur.

| Observation | NeoST | Hatari |
|---|---:|---:|
| Changements de base vidéo entre les deux tampons | 30 | 45 |
| Changements du décor | 29 | 44 |
| Changements du décor précédés d'un changement de base à l'indice précédent du relevé | 29/29 | 44/44 |
| Intervalle médian entre changements de base | 8 VBL | 5 VBL |
| Intervalle moyen, en horloges 68030 nominales (16,04 MHz, VGA ~60 Hz) | ~2,09 M | ~1,44 M |

NeoST échantillonne la base en fin de trame. Le relevé Hatari date la dernière
écriture ($FF820D) des trois octets de base par rapport à la trace VBL. Les
indices de capture ont leurs propres conventions. Les compteurs localisent
l'écart en amont de la présentation hôte. Ils ne datent pas la dernière
instruction de dessin de chaque tampon.

[D] Sur une trace séparée de 36 VBL, les retours immédiats à une instruction
qui teste le registre d'état DSP $FFFFA202, après un branchement, occupent
671 468 / 9 638 998 horloges 68030 dans NeoST (7,0 %) et 429 126 / 9 522 504
dans Hatari (4,5 %). Le nombre de retours est respectivement 33 545 et 45 232.
Le temps entre l'AND.B D7,(A5) visant ce registre et l'instruction suivante
vaut le plus souvent 14 horloges dans NeoST et 6 dans Hatari. Il s'agit de
temps observés dans les modèles, avec caches et interruptions. Ces boucles
courtes n'englobent ni le travail interne du DSP ni tous les transferts.

[A] Repère du fer : sur le Falcon de Xerus, NemBench RGB garde environ 75 % du débit ST-RAM monochrome en True Color
([HATARI_DIVERGENCES § 17](../HATARI_DIVERGENCES.md#bande-passante-de-la-st-ram-en-true-color--nembench-21-écart-voulu-ne-pas-réaligner)). (Depuis le 2026-12-28, NeoST en garde 76 à 77 %, d'après la
[loi du retard](../BUS_FALCON_MESURES.md#loi-du-retard) ; les chiffres qui suivent datent du 10 décembre.)
Avec la contention du VIDEL, NeoST passe de 100 % à 83,5 % en lecture, 79,2 % en écriture et 80,3 % en copie sur les mêmes
modes 640 × 400 RGB. Sur les 241 captures du parcours VGA ci-dessus, rejoué depuis
le même état avec les attentes vidéo, les changements de base passent de 30 à 25,
les changements du décor de 29 à 24 et l’intervalle médian de 8 à 9,5 VBL.
C'est un indice
indépendant sur l'arbitrage vidéo. Appliquer ce facteur au débit global de
Hangar en VGA serait injustifié. Le partage de l'écart de Hangar entre les
cycles 68030, les accès DSP et la mémoire reste ouvert. Pour le trancher,
mesurer sur le fer le port hôte puis le parcours VGA dans la même version
du jeu. [Mesures NemBench](../HARDWARE_SOURCES.md#nembench-21--débits-st-ram-du-falcon-et-du-tt) ·
[Hypothèses de timing du port DSP](../FALCON_BRINGUP.md#port-hôte-vu-du-68030)

## Contre-épreuve sans MMU dans les deux émulateurs (2026-12-10)

[D] Même salle, rotation, TOS, WAD, son et protocole. NeoST a été reconstruit entre
les séries (binaire `6777d90780be+a90b4260`, SHA-256 `a5f0d7c126f1fe87…`).
Avec TC, TT0 et TT1 désactivés et le cache de données actif, NeoST reste sur une
image uniforme jusqu'à 12 100 VBL depuis le démarrage. Hatari entre dans Hangar.
Le temps passé sur l'image uniforme est exclu de la comparaison.

Pour mesurer une scène animée dans les deux moteurs, une même copie privée de
BADMOOD.TOS désactive aussi le cache de données. Le cache d'instructions reste
actif. Les deux débogueurs donnent CACR = 00002001 en jeu. NeoST donne
TC = 00F04445, TT0 et TT1 désactivés, Hatari est lancé avec `--mmu off`.
Pour reproduire la copie à partir du binaire `a6b25c562ddf1bd4…`, effacer le
bit 7 des octets aux offsets hexadécimaux 59278, 592AC, 592BA, 592C6 et 59306,
et le bit 0 aux offsets 4858, 59200 et 72CAE. Le SHA-256 de la copie commence
par `de399b99350ff319`. Aucun changement du WAD ni du cœur émulateur.

| Paire, dans l'ordre de mesure alterné | NeoST, s | Hatari, s |
|---|---:|---:|
| 1 | 33,83 | 41,78 |
| 2 | 19,10 | 26,52 |
| 3 | 18,18 | 22,29 |
| 4 | 17,97 | 22,20 |
| 5 | 17,21 | 21,50 |

Pour 3 600 VBL, le rapport des débits médians vaut 1,226 en faveur de NeoST.
Les médianes de temps CPU sont de 18,17 et 22,22 s. La charge hôte à une minute
a varié de 4,3 à 14,5. Sur 240 intervalles VGA, le décor change 22 fois dans
NeoST et 44 fois dans Hatari, les bases vidéo 23 et 45 fois. Sur le même binaire
NeoST avec la MMU active, on compte 23 changements du décor avec cache de données
coupé et 24 avec le jeu d'origine. Ces fenêtres d'environ quatre secondes partent
de la même salle avec des phases d'animation qui peuvent différer.

## Attribution de l'écart de cadence de Hangar

Sur le banc sans MMU ni cache de données ci-dessus, 36 VBL de trace couvrent
9,639 millions d'horloges 68030 dans NeoST et 9,644 dans Hatari. Le jeu y
exécute respectivement 0,766 et 1,266 million d'instructions. La copie
du port DSP vers la RAM ressort dans les deux traces. De $08502A à $085048,
BadMooD enchaîne seize `move.w (a4),(a6)+` depuis $FFFFA206, puis un DBRA.
En comptant d'une entrée de boucle à la suivante, pour la même suite de
17 instructions sans interruption, la médiane vaut **362 horloges dans NeoST
(4 306 tours) et 192 dans Hatari (9 807 tours)**. Sur tout l'échantillon,
les seize MOVE occupent respectivement 17,8 % et 21,9 % du temps invité.

Une copie expérimentale du headless a repris le même état NeoST pour
720 rafraîchissements observés (environ 12 s). Avec ses réglages normaux,
les 71 changements de base vidéo ont exactement les mêmes indices que dans le
binaire de production. Une variante réduit le coût d'un octet du port DSP de
5 à 3 horloges (minimum du protocole asynchrone). L'autre supprime les attentes
de RAM induites par la vidéo ; les cycles de RAM de base restent actifs.

| Variante | Changements de base vidéo |
|---|---:|
| NeoST de production | 71 |
| NeoST, port DSP à 3 horloges | 76 |
| NeoST, attentes vidéo supprimées | 87 |
| NeoST, les deux modifications | 92 |
| Hatari de référence | 137 |

Les deux hypothèses changent la cadence. Même ensemble, ces modifications
expérimentales ne réduisent l'écart que de 21 changements sur 66 dans cette
fenêtre. La phase d'animation peut diverger à mesure que le jeu progresse.
Ces variantes n'ont pas été intégrées au cœur.

Le test indépendant NemBench 2.1 départage les modèles pour la bande passante : conditions, tableau (Falcon réel,
NeoST, Hatari avec et sans MMU) et lecture dans
[HATARI_DIVERGENCES § 17, « Bande passante de la ST-RAM en True Color »](../HATARI_DIVERGENCES.md#bande-passante-de-la-st-ram-en-true-color--nembench-21-écart-voulu-ne-pas-réaligner).
Le banc RGB ne fixe pas une cadence cible pour Hangar en VGA. Le coût
exact du port DSP et le recouvrement des écritures 68030 restent ouverts.
[Mesures publiées sur Falcon](../HARDWARE_SOURCES.md#nembench-21--débits-st-ram-du-falcon-et-du-tt) ·
[Port DSP et bus du Falcon](../FALCON_BRINGUP.md#port-hôte-vu-du-68030)

## DSPBench sur le port hôte et accélérateurs 68030

Relevé publié sur Falcon de série avec DSPBench 3.0b (dml, octobre 2026).
Le transfert de mots de 16 bits du DSP vers la ST-RAM atteint 2,758 Mo/s.
Sur la même machine équipée d'une DFB1X, le relevé varie avec sa logique de
bus : 1,790 Mo/s avec la carte active dans le premier essai, puis 2,767 Mo/s
avec le nouveau micrologiciel et U68turbo. Le MAC interne vaut 16,000 Mips
sur le Falcon de série.
[Relevés de la carte et de la machine d'origine](https://www.exxosforum.co.uk/forum/viewtopic.php?f=112&start=90&t=8042)

Rejeu local du binaire publié 3.0a (novembre 2025, version différente de la
capture 3.0b), EmuTOS 512, Falcon 4 Mio, RGB monochrome, lanceur de NemBench.
Sur le transfert RX 16 bits, NeoST donne 1,800 Mo/s (65 % de la référence
intégrée à 3.0a), Hatari 2,608 (95 %, MMU active ou coupée). La variante NeoST
à trois horloges par octet du port remonte à 2,340 (85 %). Sur le MAC avec
programme et opérandes en mémoire interne, le banc affiche 16,000 Mips dans
NeoST et environ 32,1 dans Hatari. Ces deux tests distinguent le débit du port
et celui du calcul interne. Les résultats justifient de revoir les attentes
du port dans NeoST ; les autres chemins matériels et les tests de perte de
mots gardent leur rôle de contrôle. [Binaire 3.0a de dml](https://www.exxosforum.co.uk/forum/download/file.php?id=44094)

Dans Hatari, BadMooD 2.01 pour Falcon de série, MMU coupée, même installation
et rotation que la première mesure, 3 600 rafraîchissements observés depuis
deux démarrages indépendants. Les cinq fenêtres successives de 720 VBL donnent
137/137/138/136/136 changements de tampon avec le réglage CPU 16 MHz, et
145/145/145/145/146 à 32 MHz. Gain de 6,1 % sur ce parcours. L'option de
fréquence générique ne reproduit aucune carte d'extension particulière.

La cible accélérée directement prise en charge par l'auteur du jeu est le
Falcon à DFB1/X à 40 ou 50 MHz avec Alt-RAM. Le complément officiel inclut
deux exécutables dans `platforms/dfb1_50/`, l'un avec ombrage CPU, l'autre
avec traitement DSP. Le firmware et les schémas de la carte sont publics.
[BadMooD 2.01](https://www.leonik.net/dml/sec_bm.py) ·
[DFB1](https://github.com/dh219/DFB)

## Correction de la lecture DSP → ST-RAM sur Falcon030 à 16 MHz

| Transfert DSPBench | Falcon de série (3.0b) | NeoST avant (3.0a) | NeoST après (3.0a) | Hatari (3.0a) |
|---|---:|---:|---:|---:|
| DSP → ST-RAM, mots de 16 bits | 2,758 Mo/s | 1,800 Mo/s | 2,748 Mo/s | 2,608 Mo/s |

La lecture brute du port atteint 3,326 Mo/s sur 16 bits et 3,049 Mo/s sur 24 bits.
Le modèle associe un cycle de trois horloges par octet en lecture et le recouvrement
de la lecture avec l’écriture dans le MOVE.W du 68030. Les timings internes de la GAL
restent à mesurer directement. Dans le sens ST-RAM → DSP, il reste un écart de 21 %
(1,853 contre 2,343 Mo/s). Les cinq cas de `tools/run_falcon_dsp.py` passent,
y compris la rafale de 200 mots sans poignée de main.

Dans Hangar (BadMooD 2.01, 14 Mio), reprise du même état et rotation à droite pendant
720 intervalles VGA à 59,94 Hz. Sur 721 captures, le centre de la scène change
71 fois avant correction et 76 fois après (5,91 → 6,33 images/s en temps émulé).
Le VIDEL change de tampon 72 puis 77 fois. La fourchette historique de 9 à 13 images/s
en fenêtre réduite n’a pas de protocole publié permettant de comparer ce parcours.

## Écriture ST-RAM → DSP sur Falcon030 à 16 MHz

DSPBench 3.0a enchaîne seize `move.w (a0)+,(a4)` avant le `dbf` (offset $1256
dans le fichier). Le test brut utilise seize `move.w d1,(a4)` (offset $E58).
Dans les deux cas, A4 pointe sur TXM/TXL. Référence publiée sur Falcon avec
la 3.0b pour ST-RAM → DSP, 2,343 Mo/s.

| Horloges d’écriture du premier octet puis des suivants | ST-RAM → DSP, mots 16 bits | Rafale de 200 mots sans poignée de main |
|---|---:|---|
| 5 puis 5, avant | 1,853 Mo/s | Réussie |
| 5 puis 4, retenu | 1,969 Mo/s | Réussie |
| 4 puis 4 | 2,100 Mo/s | Aucune réponse du DSP |
| 3 puis 3 | 2,427 Mo/s | Aucune réponse du DSP et écrasements TX dans Warum et Autowaschen Verboten |

Le nouveau modèle réduit de 21 à 16 % l’écart de débit en écriture. La lecture
des mots vers la RAM reste à 2,748 Mo/s. Sur le même parcours dans Hangar,
BadMooD 2.01 donne encore 76 changements visibles et 77 changements de tampon
en 721 captures. Cette deuxième correction n’apporte aucun gain mesurable sur ce parcours.

Pour reproduire, exécuter `python3 tools/run_dspbench.py /chemin/dspb300a.zip`
et `python3 tools/run_falcon_dsp.py`. Le premier vérifie l’archive, le mode
RGB monochrome 640 × 400 et la fin du programme. Avec `--strict`, son seuil
de 2 % autour du matériel signale encore l’écart en écriture.
[Archive de DSPBench 3.0a](https://www.exxosforum.co.uk/forum/download/file.php?id=44094)

## Coût d’une écriture DSP selon la source du mot

Sur le Falcon030 émulé à 16 MHz, `BUS030.PRG` écrit seize mots consécutifs vers TXM/TXL
($FFFFA206) à chaque tour. Le cache d’instructions reste actif. Chaque mesure dure huit
VBL en RGB PAL sous TOS 4.04. Du temps par tour, on retranche celui d’une boucle témoin
avec le même calcul de pointeur et le même CACR, puis on divise par seize. Ces durées
mesurent le côté émetteur. Le contrôle des données reçues est assuré séparément par le
cas 5 de `run_falcon_dsp.py`.

**Tableau d'avant la correction des écritures depuis registre.** `MOVE.W Dn,(An)` mesure depuis 7,10 horloges
(trois par octet, `src/core/Cpu68k.cpp`, commentaire « Nimbench donne 4/7/13 ») : voir « Correction des écritures
vers le DSP du Falcon de série » plus bas.

| Source pour seize MOVE.W | Cache D | Horloges CPU par mot, port de l'époque (5 + 4) | Contre-épreuve (3 + 3) |
|---|---|---:|---:|
| Registre D2 | coupé | 10,06 | 7,04 |
| Registre D2 | actif | 10,05 | 7,04 |
| Mêmes 32 octets de ST-RAM | coupé | 14,32 | 11,33 |
| Mêmes 32 octets de ST-RAM | actif | 13,06 | 10,05 |
| Lecture séquentielle dans un tampon circulaire de 1 Kio | coupé | 14,26 | 11,28 |
| Même flux de 1 Kio | actif | 15,79 | 12,84 |

Trois démarrages de NeoST donnent les mêmes valeurs au centième. Pour reproduire la
colonne du modèle de l'époque, lancer `python3 tools/run_bus030_bench.py --machine falcon --only bench`.
Le tampon est aligné sur 256 octets. Les 32 octets réutilisés tiennent dans le cache D,
le flux de 1 Kio dépasse sa capacité. Sur le même flux, activer ce cache coûte 1,53 horloge
par mot dans NeoST. Il manque un relevé matériel de cette boucle pour juger ce surcoût.

Dans DSPBench 3.0a, l’écriture brute depuis D1 atteint **3,003 Mo/s**, pour une référence
de **4,410 Mo/s** inscrite dans le binaire (immédiat à l’offset $EC4 du fichier). Le modèle
est donc déjà trop lent sur une boucle qui ne lit aucun opérande en ST-RAM. À 16 MHz,
neuf horloges de bus par mot imposent à elles seules un plafond théorique de 3,56 Mo/s
avant même de compter les instructions de boucle. À trois horloges par octet, DSPBench
remonte à 4,222 Mo/s depuis D1, mais les écritures depuis le cache chaud arrivent alors
toutes les 10,05 horloges CPU environ, contre 13 nécessaires au consommateur DSP du cas 5
(26 cycles à 32 MHz). Les pertes observées dans les rafales contraignent donc aussi le
modèle d’exécution du MOVE.W mémoire → port. Les mesures de débit seules ne permettent
pas de dater les fronts HEN et DSACK0.

## Warum, mot par mot du 68030 au DSP

Même TOS 4.04, Falcon 4 Mio RGB, même exécutable WARUM.PRG, 6 000 trames.
Le bloc audio comparé commence par $8080, $7779, $7573 et se termine à l’écriture
de TXH de la commande suivante. Les deux 68030 envoient les 80 mêmes mots dans
le même ordre. Le DSP les lit en P:$25AA.

| Première rafale de 80 mots | Écrits par le 68030 | Lus par le DSP avant la commande suivante | Premier écart |
|---|---:|---:|---|
| Modèle actuel, 5 puis 4 horloges par octet | 80 | 80 | Aucun |
| Contre-épreuve, 3 puis 3 | 80 | 79 | Mot 49, $7D7D écrit, $7A7D lu |

Dans la contre-épreuve, le 68030 termine le mot 49 au cycle DSP 1 097 624 458.
Douze cycles plus tard, il écrit déjà $7A dans TXM pour préparer le mot 50, alors que
TXDE vaut 0 et HRDF vaut 1. Au cycle suivant, la lecture de HRX libère la place et
déclenche la copie des octets en attente. Le DSP reçoit donc $7A7D pour le mot 49
au cycle 1 097 624 497. Le mot 51 subit la même altération. Le mot 53 ($7D7F)
est entièrement écrasé par le 54 ($8087) au cycle 1 097 624 574, un cycle avant
la lecture suivante. Le compteur d’écrasements à l’écriture de TXL voit ce dernier
événement. Il ne voit pas les deux remplacements partiels de TXM. Le manuel du
DSP56001 (§ 10.2.3.7) décrit les trois registres d’octet et leur transfert vers HRX.
Leur chronologie sur ce parcours est une mesure de NeoST.

Pour reproduire, activer `NEOST_DSP_HOST_TRACE=25aa:160000` sur la [recette Warum](../CASE_STUDIES.md#warum-et-cinq-autres-démos-falcon--le-68030-écrivait-trop-vite-au-port-hôte-du-dsp-2026-12-04) (ligne « Warum » du premier tableau),
rediriger stderr dans un fichier et exécuter `python3 tools/check_warum_dsp_trace.py fichier.log`.
Le déclencheur est le PC du DSP en hexadécimal, suivi du nombre maximal d’événements.
Les lignes donnent les valeurs et les drapeaux **avant** l’accès. Pour TXH/TXM/TXL, la
date est celle demandée par le bus lors du rattrapage du DSP. Pour HRX, c’est le
début de l’instruction de lecture dans le modèle. Le champ `cursor` indique où
l’interpréteur est arrivé et peut dépasser la date du bus. Les captures finales
sont identiques octet pour octet à celles des deux réglages relevées sans cette sonde.

## Warum, intervalles entre deux écritures du 68030

Même première rafale de 80 mots que ci-dessus. Les mots 49 à 54 proviennent de six
`move.w (a2)+,(a3)` consécutifs, aux PC $01F74C à $01F756. A2 parcourt
$FF0B5FD0 à $FF0B5FDA. Le cache D est actif (CACR $3111). Chaque mot à une adresse
multiple de quatre remplit une entrée de cache de quatre octets par deux lectures de
ST-RAM de quatre horloges chacune. L’instruction suivante y trouve le second mot.
La trace ne relève aucune attente vidéo supplémentaire sur ces six lectures physiques.

| Mot | Source | Durée du MOVE, horloges CPU (5+4 / 3+3) | Intervalle depuis le TXL précédent, cycles DSP (5+4 / 3+3) |
|---:|---|---:|---:|
| 49 | Remplissage | 19 / 14 | 36 / 32 |
| 50 | Cache | 13 / 10 | 28 / 16 |
| 51 | Remplissage | 17 / 16 | 36 / 32 |
| 52 | Cache | 13 / 10 | 24 / 20 |
| 53 | Remplissage | 19 / 14 | 36 / 32 |
| 54 | Cache | 13 / 10 | 28 / 16 |

Pourquoi 16 cycles DSP entre les TXL 53 et 54 alors que le MOVE du mot 54 prend
10 horloges CPU ? Dans le modèle 3+3, le mot 53 écrit TXL dix horloges CPU après le
début de son instruction. Il reste quatre horloges avant la suivante. Celle-ci trouve
sa source en cache et écrit TXL après quatre horloges supplémentaires. Cela fait huit
horloges du 68030 entre les deux écritures. Le modèle compte la suite de l’instruction
après TXL. Moira reporte aussi les horloges impaires du temps de table au prochain
paiement (`syncCyclePenalty`), expliquant l’alternance sur les remplissages.

Deux contre-épreuves ont été limitées aux MOVE.W de la sonde, avec le port à 3+3.
Facturer au premier octet les deux horloges normalement comptées en fin d’instruction
décale le premier mot incorrect de 49 à 53. Régler à chaque fin de MOVE l’horloge impaire
encore due donne aussi 53. En combinant les deux variations, la première erreur
revient au mot 49. Dans les trois cas, 79 mots sont lus pour 80 envoyés. Ces essais
ne justifient pas de changer le timing livré. L’écart de débit brut demeure ouvert.

Pour reproduire la fenêtre sur le profil et l’installation de la [recette Warum](../CASE_STUDIES.md#warum-et-cinq-autres-démos-falcon--le-68030-écrivait-trop-vite-au-port-hôte-du-dsp-2026-12-04) (ligne « Warum » du premier tableau), ajouter
`NEOST_HTRACE=bus030 NEOST_HTRACE_PC=1f74c NEOST_HTRACE_SKIP=1 NEOST_HTRACE_N=6`
et `NEOST_DSP_HOST_TRACE=25aa:2500`. Dans le journal, `HT030 CPU` donne les bornes de
l’instruction, `BUS` les cycles physiques et `DSP` les accès au port. `clk` est l’horloge
du 68030 avant attribution du coût, `duration` la durée modélisée du cycle et
`tableCredit` la part déjà prévue au tableau. `carry` est le reliquat de Moira. Les
dates d’écriture vues par le DSP restent celles des lignes `DSP-HOST`.

## DSPBench 3.0b sans traduction de pages

Conditions du banc et tableau DSPBench 3.0b (Falcon de série publié, NeoST, Hatari) :
[HATARI_DIVERGENCES § DSP56001 — débit du port hôte et du calcul interne](../HATARI_DIVERGENCES.md#dsp56001--débit-du-port-hôte-et-du-calcul-interne--dspbench-30b).

Les trois démarrages de NeoST sans traduction de pages donnent des sorties identiques
au millième. Dans NeoST, l’écriture brute depuis registre donne 3,003 Mo/s. Les mêmes débits
sur 16 bits apparaissent avec les tables de pages d’EmuTOS actives. Le cas 5 du
banc DSP termine aussi sa rafale de 200 mots sans poignée de main.
Dans Hangar, reprise de l’état de référence avec les tables actives et rotation sur
720 intervalles VGA : 76 changements visibles, 77 changements de tampon, soit
6,33 images visibles par seconde émulée, comme avant cette correction.
Commande de reproduction après compilation de `neost-headless` :
`python3 tools/run_dspbench.py /chemin/dspb300b.zip --no-mmu`.

**Blocage reproduit et corrigé dans NeoST.** Avec TC.E à zéro, le cœur court-circuitait
la vérification de TT1.CI. Le 68030 attendait RXDF en relisant $FFFFA202, alors
que le registre physique valait $07 et que le DSP attendait la consommation du mot.
Le manuel spécifie que TT0 et TT1 restent actifs lorsque TC.E est à zéro. Le cœur
consulte désormais ces registres avant de rendre l’adresse sans parcourir les
tables. DSPBench termine ses contrôles de mémoire et d’interruption. Le test Falcon
de `tt_ciin_logic.cpp` vérifie simultanément la lecture d’un compteur MFP qui évolue
et la conservation en cache d’un mot de ST-RAM hors de la plage de TT1.
[MC68030 User’s Manual, § 9.7.3](https://www.nxp.com/docs/en/reference-manual/MC68030UM-P2.pdf#page=81)

**Deux contrôles pour localiser les 16 % manquants en écriture.** En RGB monochrome,
NemBench 2.1 donne 7,902 Mio/s sur les lectures 16 bits en cache chaud, contre
7,898 chez Xerus. Les écritures 16 bits en RAM donnent 6,410 contre 6,211.
En True Color, les lectures restent à 7,902 contre 7,898, les écritures à 5,246
contre 4,672. Ces lectures testent le cache seul. Elles ne chronomètrent pas le
recouvrement du MOVE.W mémoire → périphérique. [Relevé de Xerus](https://www.atari-forum.com/viewtopic.php?p=212023)

Nicolas Pomarède publie aussi les mesures Nimbench de Doug Little sur son Falcon.
Avec le seul cache d’instructions actif, la ligne `DSP Host W:16` donne
**7,00 horloges par opération** sur le matériel et la ligne `R:16` en donne 9,00.
Les neuf horloges facturées au seul bus par NeoST pour chaque écriture de mot
dépassent déjà les sept horloges observées en régime soutenu. La boucle assembleur
exacte de Nimbench reste à confronter à BUS030 avant de déduire une durée par octet.
Le débit et les 80 mots de Warum doivent être validés ensemble.
[Comparaison Nimbench sur Falcon, février 2017](https://listengine.tuxfamily.org/lists.tuxfamily.org/hatari-devel/2017/02/msg00081.html)

## Port DSP depuis registre selon la largeur du MOVE

Méthode (seize MOVE entre D2 et (A5), temps par accès), conditions, réserve sur le protocole de Nimbench et tableau des
horloges par largeur, lecture et écriture :
[FALCON_BRINGUP § Port hôte : débits, largeurs et variantes écartées](../FALCON_BRINGUP.md#port-hôte--débits-largeurs-et-variantes-écartées), « Largeur du MOVE depuis un registre ».

**État à la date de ce relevé.** « NeoST livré » désigne ci-dessous le modèle 5 + 4 et « la variante expérimentale »
l'écriture à trois horloges par octet, livrée depuis pour `MOVE Dn,(An)` (section suivante ; `src/core/Cpu68k.cpp`,
commentaire « Nimbench donne 4/7/13 »).

Sur le matériel, passer de un à deux octets coûte trois horloges supplémentaires
en écriture. Passer de deux à quatre en coûte six. Dans NeoST livré, les mêmes
différences valent 4,00 et 8,08. La variante expérimentale reproduit la pente
sur les trois largeurs. Le contrôle de la première rafale de Warum donne 80 mots
reçus sur 80 avec le modèle livré, contre 79 avec la variante, dont un mot
mélangé en position 49. La prochaine mesure doit contraindre le MOVE à source
mémoire et la cadence de lecture du DSP pendant cette rafale.

Commandes de rejeu des deux colonnes (`tools/run_bus030_bench.py --only dsp-widths`, avec et sans `--hatari`) : même
section de FALCON_BRINGUP.

## Correction des écritures vers le DSP du Falcon de série

Modèle livré des écritures (trois horloges par octet depuis un registre ou après une lecture physique de ST-RAM, cinq
puis quatre depuis le cache D), tableau DSPBench avant et après, conditions et cas 5 de la rafale :
[FALCON_BRINGUP § Port hôte : débits, largeurs et variantes écartées](../FALCON_BRINGUP.md#port-hôte--débits-largeurs-et-variantes-écartées), « Modèle livré des écritures ».

Dans BadMooD 2.01, Hangar, reprise du même état à 14 Mio sous TOS 4.04,
MMU et caches actifs. Sur 3 600 intervalles VGA (59,94 Hz), une rotation continue
donne 399 changements de tampon avant et 401 après (+0,50 %). Les nombres par
tranche de 720 intervalles passent de 77/81/79/81/81 à 78/81/79/82/81.
Sur les 721 premières captures, la scène change 77 fois après, contre 76 dans
le relevé avant correction. Le jeu, le WAD et les réglages correspondent aux
empreintes de la mesure de référence.

## Flux séquentiel de mots vers le DSP

Le mécanisme (entrée de cache de quatre octets remplie en deux cycles de bus, deux horloges de recouvrement par paire
de `move.w (a0)+,(a4)`, crédit annulé par un accès physique intercalaire) et sa source au manuel :
[FALCON_BRINGUP § Port hôte : débits, largeurs et variantes écartées](../FALCON_BRINGUP.md#port-hôte--débits-largeurs-et-variantes-écartées), « Recouvrement du flux séquentiel ».
Premier calage :

| DSPBench 3.0b, Falcon 16 MHz, mots de 16 bits | Avant | Après | Mesure sur Falcon |
|---|---:|---:|---:|
| ST-RAM → DSP | 2,175 | 2,337 | 2,343 Mo/s |
| DSP → ST-RAM | 2,748 | 2,748 | 2,758 Mo/s |

**Avant recalage, 29 décembre 2026.** Sur cette même archive 3.0b, NeoST donne
2,278 Mo/s en émission (−2,8 %) et 2,735 Mo/s en réception (−0,8 %),
avec les options par défaut comme avec `--no-mmu`. Le seuil strict de 2 %
reste dépassé en émission. Avant et après la modification du SCI, le rapport
par défaut est identique octet pour octet. Le rapport sans MMU reste aussi identique après
correction du contrôle du port hôte. Ces relevés ne justifient pas de modifier
les attentes par octet.

Pour les valeurs du tableau historique, même archive officielle, EmuTOS,
4 Mio, RGB monochrome, caches actifs, TC nul.
La fréquence de calcul interne du DSP reste à 16,000 Mips. Les 200 mots du
cas 5 sont relus dans l’ordre, ainsi que les 80 premiers mots de Warum.
Dans Hangar, la même sauvegarde v91, la même rotation et les mêmes 3 600
relevés VIDEL donnent 407 changements de tampon avant et après correction
(6,78 images/s sur 60,043 secondes émulées).
Dans la contre-épreuve avec le seul cache d’instructions actif, la boucle
d’émission atteignait déjà 2,748 Mo/s avant correction. Le relevé publié
indique « STOCK » sans préciser CACR. [Mesures d’exxos sur Falcon](https://www.exxosforum.co.uk/forum/viewtopic.php?f=112&start=90&t=8042)

Commandes de reproduction (`tools/run_dspbench.py … --no-mmu --strict`, `tools/run_falcon_dsp.py`) : fin de la même
section de FALCON_BRINGUP.

**Recalage du 29 décembre 2026.** Tableau des cinq variantes de recouvrement, retrait de l'alternance « deux puis trois
horloges » (Warum et Autowaschen Verboten perdaient un mot), règle gardée (deux horloges par paire, 2,278 Mo/s en
émission) et relevé qui trancherait l'écart de 2,8 % :
[FALCON_BRINGUP § Port hôte : débits, largeurs et variantes écartées](../FALCON_BRINGUP.md#port-hôte--débits-largeurs-et-variantes-écartées), « Recalage du 29 décembre 2026 ».
