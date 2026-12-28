# Arbitrage du Falcon et mesures de bus

Le 27 décembre 2026, trois résultats donnent des cibles de test à NeoST sur le Falcon030
de redpixel. Les rafales vidéo coupées par un second RAS durent trois horloges de plus
entre les deux CAS extrêmes. Le rafraîchissement revient en moyenne toutes les **192 horloges à 16 MHz**.
Dans la copie continue sans cache, les concessions de 63 accès au blitter suivent
généralement un 65ᵉ accès hors concession. Ces trois observations permettent de
tester séparément la vidéo, le rafraîchissement et la reprise du blitter.

Les treize acquisitions Saleae proviennent d’Atari-Forum. Le dossier local
`extern/datasheets/exxos/mesures/` contient leur relecture, sans recopier les originaux.
La recherche sur Exxos a indexé 3 147 messages distincts dans 151 fils. La sélection
locale, `extern/datasheets/exxos/discussions.tsv`, annote **77 messages de 29 fils**
et renvoie à leurs originaux. Ouvrir `extern/datasheets/exxos/index.html` pour retrouver
les relevés, les schémas et les photographies associés.
Les traces de la [CT60](CT60_SOURCES.md) concernent un autre maître du bus.

## Deux mécanismes d’attente

[B] Atari, [Falcon030 Service Guide C303062-001](https://archive.org/details/Atari_Falcon030_Service_Guide_P_C303062-001_Oct_1_1992),
1er octobre 1992, § 2.1.8, p. 25–26, SHA-256 `05c2d222…`. La priorité d’accès à la
mémoire va du port d’extension haut à la vidéo, au DMA, au rafraîchissement, au
blitter puis au port d’extension bas. Le 68030 est le maître par défaut.

| Événement | Ce qu’il faut observer |
|---|---|
| Transfert disque ou audio demandé par SDMA, ou blit | La demande BR, la propagation de BG et la prise du bus par BGACK. Le DMA peut interrompre le blitter. Vérifier la reprise après restitution. |
| Lecture vidéo ou rafraîchissement pendant un accès | Le COMBEL peut retarder DTACK au milieu du cycle en cours, sans transfert du bus système. Conserver la phase du cycle et éviter de compter deux fois une même attente. |

[B] *COMBEL SPEC REV A07*, § 2.1, p. 3, `techpubs/WP/SPARROW/COMBO.A07` lignes
123–143 et 159, `14fe4377…`. *Sparrow DMA ASIC Description*, `SDMA.TXT`, entrées BR,
BGI, BGO et BGACK, `3c3d86e4…`. Ces deux versions préliminaires complètent le guide.
Le [concepteur de la DFB](https://github.com/dh219/DFB/wiki/Bus-arbitration-and-DMA)
place le disque devant l’enregistrement puis la lecture audio et décrit la position
basse de sa carte. [F] Vérifier cet ordre interne sur un Falcon en déclenchant les trois
demandes ensemble. Le guide regroupe les trois sous DMA. Le RTL [D]
`DFB1/ise/arbdfb1.v:46–76` @ `ad24fc55` décrit la carte de David, pas le SDMA.

## Acquittement des registres du VIDEL

[A] redpixel, Falcon030, [7 août](https://www.atari-forum.com/viewtopic.php?p=484031#p484031)
et [8 août 2025](https://www.atari-forum.com/viewtopic.php?p=484047#p484047). Le premier
essai avec EDTACK du DMA est écarté. [B] VCS est actif haut d’après *VIDEL.A05*,
§ 7.19, ligne 444, `987ee108…`, et *COMBO.A07*, § 4.32. Les fichiers 4, 5 et 6 présentent
chacun 54 sélections dans autant de cycles AS distincts, dont 19 lectures et 35 écritures
selon R/W à la montée de VCS. Les adresses individuelles ne figurent pas dans ces captures.

| Écart entre fronts | Observation à 250 Méch/s, par pas de 4 ns |
|---|---|
| AS↓ → VCS↑ | 6 ou 7 échantillons, soit 24 ou 28 ns |
| AS↓ → XDTACK↓ | 17 ou 18 échantillons, soit 68 ou 72 ns |
| AS↓ → premier XDSACK1↓ | 25 ou 26 échantillons, soit 100 ou 104 ns, fichiers 5 et 6 |
| XDTACK↓ → premier XDSACK1↓ | 8 ou 9 échantillons, soit 32 ou 36 ns, fichiers 5 et 6 |
| AS↓ → AS↑ | 46 ou 47 échantillons, trois fronts descendants de CPUCLK. La durée du cycle complet comprend aussi la phase haute. |

Le fichier 4 observe XDSACK0, resté haut. Dans le fichier 5, chaque sélection a un
seul XDSACK1↓. Au seuil de 1,8 V du fichier 6, 42 sur 54 présentent un second front
descendant 8 ou 12 ns après le premier, sans seconde sélection. Utiliser le fichier 5
pour le banc. Le fichier 6 illustre le risque de compter un double accès sur une seule
voie. Le tableau `videl.tsv` conserve les 162 sélections, sans suppression des parasites.

[A] Relecture du 28 décembre 2026. Pour chaque montée de VCS, compter les CPUCLK↓
de AS↓ inclus au AS↓ suivant exclu, même si ce dernier sélectionne un autre circuit.
Les trois acquisitions donnent chacune les mêmes effectifs.

| Accès sélectionné | 4 horloges | 5 horloges | 6 horloges |
|---|---:|---:|---:|
| Lecture | 3 | 16 | 0 |
| Écriture | 24 | 8 | 3 |

Le **minimum de quatre horloges** vaut dans les deux sens. La partie basse de AS dure
toujours trois horloges. Les intervalles plus longs se distinguent par la partie haute
de AS. Dans les ID 5 et 6, le premier XDSACK1↓ arrive après le premier CPUCLK↓,
12 ou 16 ns avant le second. Le banc `testFalconVidelBus` vérifie le minimum sur
la palette avec des MOVEM.L de longueurs différentes. Le choix de la palette appartient
au banc. Les relevés ne permettent ni de reconnaître le registre ni de généraliser
à toutes les E/S.

## Rafales vidéo en ST-RAM

[A] redpixel, [acquisitions du 4 août 2025](https://www.atari-forum.com/viewtopic.php?p=483849#p483849),
VLD corrigé sur la broche 69 du VIDEL, à 250 puis 500 Méch/s, ID 1 et 2.
Le [mode annoncé par l’auteur](https://www.atari-forum.com/viewtopic.php?p=483992#p483992)
est le VGA 640 × 480 en 256 couleurs. Les voies ne permettent pas de relire les registres
du mode ni l’adresse de départ.

[B] Le *Falcon030 Service Guide*, § 2.1.4, p. 18 du PDF, décrit les rafales de 17 mots
de 32 bits. D’après *VIDEL.A05*, § 7.20 et 7.23, lignes 448 et 459, et *COMBO.A07*,
§ 4.33, compter les fronts descendants de CAS0 sous VLD haut. Le nombre de fronts
montants de CAS0 est identique dans chaque fenêtre. Les résultats suivants sont
les mêmes **pour chacune** des deux acquisitions.

| CAS0↓ par VLD | RAS0↓ sous VLD | Fenêtres | CPUCLK↓ du premier au dernier CAS0↓ |
|---|---:|---:|---:|
| 17 | 1 | 255 600 | 16 |
| 7 | 1 | 28 800 | 6 |
| 17 | 2 | 3 600 | 19 |

Les 288 000 chargements se décomposent en 28 800 groupes identiques de neuf rafales
de 17 et une de 7. On retrouve 160 longs par groupe, soit 640 octets, pour un total
de 4 608 000 CAS0↓. Avec deux RAS0↓, la coupure sépare 9 + 8, 11 + 6, 13 + 4 ou
15 + 2 longs, dans 900 cas chacun. Entre les CAS0↓ qui l’encadrent, on compte
62 ou 63 échantillons à 250 Méch/s et 124 ou 125 à 500 Méch/s. Juste avant et juste
après, on n’en compte que 15 ou 16 et 31 ou 32 respectivement.

### Position des coupures

Soit `n` le nombre cumulé de CAS0↓ sous VLD depuis le début de la capture, avant
la rafale courante de longueur `L`. La première coupure donne la phase 64.
Calculer le reste positif ou nul `r = (64 − n) mod 1024`. Pour **0 < r < L**,
attendre un second RAS0↓ après le rᵉ long. Le calcul retrouve les 3 600 coupures
et leur position sans produire de faux positif. Les 900 autres frontières tombent
entre deux chargements. Voir `video-ram.tsv`, `coupures.tsv` et `histogrammes.tsv`.

[F] Une frontière de page tous les **4 Kio** expliquerait cette périodicité. La phase
64 est relative au premier transfert observé. Pour trancher, décaler la base vidéo
de quatre octets à largeur constante et rechercher une avance d’un long, en sondant
également l’adresse. Les 16 et 19 horloges ci-dessus excluent l’entrée et la sortie de
la rafale. La pénalité pour le maître du bus se lit ailleurs, dans la [loi du retard](#loi-du-retard).
Depuis le 28 décembre 2026, NeoST coupe une rafale à chaque multiple de 4 Kio et lui
ajoute trois horloges (`src/core/FalconRam.hpp`).

### Essai discriminant sur la base vidéo

[F] Pour un essai court, compter 480 groupes complets de dix VLD à partir du même
repère vidéo. Vérifier d’abord le motif des neuf rafales de 17 et une de 7, sans
décalage horizontal ni saut en fin de ligne. Rechercher une base donnant la phase 64
ci-dessus, puis ajouter quatre octets à cette base et attendre son rechargement.
Si les coupures suivent l’adresse, la phase passe à 63. Les 76 800 longs lus pendant
ces 480 groupes couvrent exactement 75 intervalles de 1 024 longs.

| Phase | Découpages des rafales de 17 | Découpage des rafales de 7 | Total de VLD avec deux RAS0↓ |
|---|---|---|---:|
| 64, relevé rapporté à 480 groupes | 13 + 4, 9 + 8, 15 + 2, 11 + 6 | Aucun | 60 |
| 63, prévision à +4 octets | 12 + 5, 8 + 9, 14 + 3, 10 + 7 | 6 + 1 | 75 |

Chaque découpage indiqué survient quinze fois dans le calcul. Les quinze frontières
entre chargements tomberaient désormais **dans la dernière rafale de la ligne**.
Chercher les quinze cas 6 + 1 permet de tester l’hypothèse sans devoir mesurer une
variation du débit du 68030. Si la phase initiale diffère, reprendre le calcul de
`r` avec la première phase effectivement observée, puis cette phase moins un.

### Onze demandes pour dix chargements

[B] *VIDEL.A05*, § 4.1 et 7.9, et *COMBO.A07*, § 4.36. VREQ est une demande active
à l’état haut. Le VIDEL dispose de deux tampons utilisés en alternance.

[A] Dans les ID 1 et 2, les largeurs brutes de VREQ haut forment deux groupes,
de 2 à 6 ns pour les impulsions courtes et à partir de 232 ns pour les autres.
Conserver celles de plus de 100 ns élimine respectivement 64 497 et 134 067 impulsions.
Tout seuil compris entre 8 et 200 ns donne la même sélection. Chaque acquisition
conserve **316 800 impulsions**. Un VLD↑ survient pendant chacune des dix premières
demandes de chaque groupe de onze. La onzième reste haute environ 1,125 µs sans
VLD↑. Les grands intervalles de plus de 100 µs entre débuts de groupes séparent
60 séries de 480 groupes, cohérentes avec les lignes actives du VGA annoncé.

| Écart entre débuts de demandes | 250 Méch/s | 500 Méch/s |
|---|---:|---:|
| Première → deuxième | 415 à 545 échantillons | 831 à 1 031 |
| Deuxième → troisième | 950 à 1 080 | 1 959 à 2 159 |
| Troisième → quatrième et suivantes, jusqu’à la onzième | 674 à 676 | 1 349 à 1 352 |
| Première → première du groupe suivant, hors retour vertical | 7 944 ou 7 945 | 15 888 à 15 890 |

La cadence régulière d’environ 2,70 µs apparaît à partir de la troisième demande.
Ne pas répartir uniformément les dix chargements dans un banc de comparaison.
Le signal de demande seul conduirait à compter une rafale en trop par ligne.
Les histogrammes bruts et `demandes.tsv` permettent de vérifier le filtrage.
Sans HSYNC ou DE sur les mêmes voies, la phase absolue par rapport à HDB reste à mesurer.

### Dates des demandes

[A] Dans les ID 1 et 2, prendre le premier RAS0↓ sous chaque VLD et compter
les CPUCLK↓ sur des intervalles fermés à gauche, ouverts à droite. Les deux prises
donnent exactement la même répartition du premier RAS0↓ à VLD↓.

| Chargement | Horloges | Nombre par prise |
|---|---:|---:|
| 17 longs | 19 | 255 600 |
| 17 longs avec second RAS | 22 | 3 600 |
| 7 longs | 9 | 28 800 |

Cette fenêtre dure `n + 2` horloges, plus trois à la coupure. La durée `n + 3`
de la [loi du retard](#loi-du-retard) concerne l’attente du maître.

[A] Sur la première rafale de chaque ligne, VREQ↑ précède RAS0↓ de **5 à 13**
horloges dans l’ID 1 et de **5 à 11** dans l’ID 2. Le minimum est de 328 ns
dans les deux prises. Les rafales suivantes descendent à trois horloges.
L’intervalle le plus fréquent entre les deux premiers VREQ↑ vaut 27 horloges.
Entre les deux premiers RAS0↓, il vaut **25** horloges (22 656 et 22 642 lignes
sur 28 800). Les dates de demande et de service ne sont donc pas interchangeables.

[A] Au [démarrage sur moniteur monochrome](https://www.atari-forum.com/viewtopic.php?p=486145#p486145),
[pendant le test mémoire](https://www.atari-forum.com/viewtopic.php?p=486378#p486378),
la prise MONO à 250 Méch/s contient 28 603 impulsions DE hautes de plus de 18 µs.
Toutes durent de 4 985 à 4 987 échantillons. Dans les 8 µs précédant chaque DE↑,
il y a exactement deux montées VREQ après élimination des impulsions de 100 ns
ou moins. La première précède DE↑ de 1 625, 1 626 ou 1 627 échantillons
(1 467, 24 789 et 2 347 lignes), soit **6,500 à 6,508 µs**. La prise ne donne
ni HDB ni RAS. [B] Le mode ST haute à 32 MHz est décrit dans *VIDEL.A05*, p. 3.

Dans `Videl::ramOccupation`, l’avance en ST haute monochrome passe de 97 à
104 horloges de 16 MHz. Le test `testRamSharing` couvre les deux demandes
qui tombent sur la ligne précédente du modèle. En RGB et VGA, les premières
demandes précèdent DE de 4,23 µs en 320 RGB, 3,11 µs en 640 RGB et 3,29 µs
en 640 VGA sur les prises étudiées. [F] Le lien avec HDB, l’extrapolation aux
autres réglages et le service fixe quatre horloges après chaque demande restent
des approximations. Pour mesurer la phase du service par rapport à DE sur une
même ligne, sonder ensemble DE, VREQ, VLD, RAS et CPUCLK.

Depuis la racine du dépôt avec les originaux locaux, `python3 tools/check_videl_captures.py`
vérifie les SHA-256, les intervalles AS, les fenêtres RAS/VLD et l’avance monochrome.
Les catalogues sont `exxos/mesures/sources.tsv` et `atari-forum/15-Falcon-bus/captures.tsv`
sous `extern/datasheets/`.

## Rafraîchissement en ST-RAM

[A] redpixel, Falcon030, août 2025, [horloges et bus STE](https://www.atari-forum.com/viewtopic.php?p=484120#p484120),
[attente DRAM](https://www.atari-forum.com/viewtopic.php?p=484176#p484176).
Sur chaque capture à 250 Méch/s, repérer le front descendant de RAS1 lorsque CAS1 est
déjà bas (CAS avant RAS, CBR). Compter les fronts descendants de CPUCLK entre deux
événements et calculer la moyenne sur les intervalles complets. La période individuelle
varie. L’étendue du résidu indique l’écart entre les valeurs extrêmes de
`numéro du front CPUCLK − rang du CBR × période nominale`.

| ID | Réglage annoncé | CBR | Période en horloges | Période en µs | Étendue en horloges |
|---|---|---:|---:|---:|---:|
| 7 | 16 MHz | 83 555 | 192,00013 | 11,96812 | 28 |
| 8 | 8 MHz | 83 555 | 95,99993 | 11,96810 | 15 |
| 9 | 8 MHz, bus STE | 83 556 | 96,00000 | 11,96810 | 15 |
| 10 | 16 MHz, attente 1 | 83 555 | 192,00002 | 11,96812 | 29 |
| 11 | 8 MHz, attente 1 | 83 555 | 95,99995 | 11,96811 | 15 |

Contrôle indépendant [A] sur les deux [captures VLD corrigées](https://www.atari-forum.com/viewtopic.php?p=483849#p483849).
Dans la première, les deux banques donnent 83 639 événements chacune, dont 69 065
au même échantillon et 14 574 où RAS1 devance RAS0 d’un échantillon de 4 ns. Compter
une seule fois chaque paire. Dans la seconde à 500 Méch/s, RAS0 et CAS0 seuls donnent
83 639 événements et une moyenne de 191,99996 horloges.

### Rafraîchissement après un chargement vidéo

[A] Les prises 1 et 2 donnent simultanément CAS0, RAS0, VLD et CPUCLK. Pour chaque
RAS0↓ de rafraîchissement, noter `cᵢ` le nombre de CPUCLK↓ strictement antérieurs.
Retrancher la grille de période 192 calée sur l’événement le plus en avance,
soit `retardᵢ = cᵢ − 192i − minⱼ(cⱼ − 192j)`. Le retard est compris entre 0 et
28 horloges dans les deux prises. Il ne s’agit pas d’un écart à la moyenne.

| Acquisition | CBR | Retard supérieur à 3 horloges | Parmi eux, CBR trois horloges après VLD↓ |
|---|---:|---:|---:|
| 250 Méch/s | 83 639 | 27 393 | 27 393 |
| 500 Méch/s | 83 639 | 27 382 | 27 382 |

Pour ces **54 775 événements**, le RAS0↓ du rafraîchissement suit donc exactement
de trois horloges le dernier VLD↓. Cela place le rafraîchissement 12, 22 ou 25
horloges après le premier RAS0↓ du chargement, selon que celui-ci dure 9, 19 ou
22 horloges. On retrouve indépendamment le `D + 2` de la [loi du retard](#loi-du-retard)
pour la vidéo. La réciproque ne tient pas, des rafraîchissements proches de la grille
tombent aussi à cette distance. Le contrôle `tools/check_videl_captures.py` recompte
ces fronts. [F] Il manque le signal interne de demande de rafraîchissement pour
isoler le délai propre au COMBEL dans les trois premières horloges.

### Délai jusqu’à DTACK

Sur les cinq premières acquisitions du tableau, sélectionner chaque intervalle AS bas
complet contenant exactement un CBR, un front descendant DTACK et un seul front
descendant de RDAT ou WDAT au total. Les bornes sont inclusives à gauche, exclusives
à droite. Des 417 776 événements CBR, cette sélection en retient 146 868.

| ID | Cas retenus | RAS↓ du CBR → DTACK↓ en échantillons de 4 ns | Fronts CPUCLK↓ dans cet intervalle |
|---|---:|---|---|
| 7 | 27 906 | 67 ou 68 | 5 |
| 8 | 30 172 | 67, 68, 83 ou 84 | 3 |
| 9 | 30 032 | 67, 68, 83 ou 84 | 3 |
| 10 | 28 621 | 67, 68, 79 ou 80 | 5 dans 22 573 cas, 6 dans 6 048 |
| 11 | 30 137 | 67, 68, 83 ou 84 | 3 |

Un accès peut commencer bien avant le CBR. Un front RDAT ou WDAT peut également le
précéder. Cette statistique conditionnelle donne une distance entre signaux. Elle ne
mesure ni le surcoût isolé du rafraîchissement, ni la provenance de chaque accès.
Les adresses et les demandes vidéo ne sont pas toutes présentes sur ces voies.

Jusqu’à la 0.7.9, NeoST comptait 8 horloges toutes les 250 [F]. Il suit maintenant la
période relevée et la loi ci-dessous.

## Loi du retard

[A] Relecture du 28 décembre 2026 de deux captures de redpixel : ID 7 pour les accès du
68030, ID 15 pour le blitter en HOG. Soit `x` la date de l’AS↓ d’un accès, comptée en
horloges de 16 MHz depuis le RAS↓ d’une occupation de la RAM, et `D` la durée de celle-ci.

| Date de l’accès | Retard |
|---|---|
| `−2 ≤ x < D` | `D − x`, donc `D + 2` au plus |
| Plus tôt | Aucun. L’occupation suit l’accès, et l’accès suivant attend `D + 1` ou `D + 2` |
| Plus tard | Aucun |

`D` vaut 4 pour un rafraîchissement, `n + 3` pour une rafale de `n` longs, et trois de
plus si elle change de page. Une demande qui arrive pendant l’attente est servie à la
suite, en entier, pour `D + 2` horloges de plus. Les intervalles entre deux AS↓ du
blitter montrent ces sommes :

| Occupations rencontrées | Intervalle relevé en horloges |
|---|---|
| Aucune | 5 |
| Rafraîchissement | 10 à 11 |
| Rafale de 7 longs | 16 à 17 |
| Rafale de 7 et rafraîchissement | 22 à 23 |
| Rafale de 17 longs | 26 à 27 |
| Rafale de 17 et rafraîchissement | 32 à 33 |
| Rafale de 17, rafraîchissement et rafale de 17 | 54 à 55 |

Après un accès plus avancé, le suivant attend `D + 1` dans 81 % des 212 314 rafales
isolées et 80 % des 38 963 rafraîchissements isolés. Le code est dans `src/core/FalconRam.hpp`.

**Contrôles**

| Banc | Falcon réel [A] | NeoST avant | NeoST |
|---|---:|---:|---:|
| Blitter en HOG, VGA 256 couleurs, horloges par accès | 8,220 | — | 8,166 |
| NemBench, lecture, écart en 2 couleurs | 0 | — | −0,9 % |
| NemBench, écriture, écart en 2 couleurs | 0 | — | +0,2 % |
| NemBench, lecture, écart en True Color | 0 | +11,0 % | +1,2 % |
| NemBench, écriture, écart en True Color | 0 | +6,4 % | +1,3 % |
| NemBench, copie, écart en 2 couleurs et en True Color | 0 | — | 0,0 % et +1,0 % |

La ligne du blitter n’est pas indépendante : la loi vient en partie de la même capture ID 15.
En lecture et en écriture, NemBench l’est : aucun de ces temps n’a servi au réglage. La copie, elle, a choisi le
recouvrement de `MOVE.L (An)+,(An)+` : une horloge, celle du manuel sans attente ([B] MC68030 UM § 11.3.4), entre 0
(−5,3 %) et 2 (+5,4 %). La même horloge vaut pour les deux modes, et le TT ne bouge pas.

### Processeur à 8 MHz

[A] Même relecture sur les ID 8 et 11. Chaque capture isole environ 5 300 rafales de 17 longs, 2 700 de 7
et 10 400 rafraîchissements. Les dates restent en horloges de 16 MHz.

| Date de l’accès | Retard |
|---|---|
| `−3 ≤ x < D` | `D − x`, arrondi au nombre pair inférieur |
| Plus tôt | Aucun. Le RAS↓ est reporté à 10 horloges au moins après l’AS↓, et l’accès enchaîné attend `D` |
| Plus tard | Aucun |

L’arrondi vient de l’horloge du processeur, qui vaut deux horloges de 16 MHz. Une demande arrivée pendant
l’attente coûte encore `D + 2`. Aucun des 1,4 million d’accès de chaque capture ne dure moins de
**quatre horloges de 8 MHz** entre deux AS↓ ; NeoST en comptait trois jusqu’à la 0.7.9.

Le score CoreMark publié à 8 MHz (3,17 en 16 couleurs, [A] rapporté) est à −5 % en RGB 640 × 200, comme les quatre
modes à plans à 16 MHz. Le relevé ne nomme pas le moniteur. RGB est déduit de cet accord [F] : en VGA 640 × 480,
l’écart serait de −13 %. [Détail](PERFORMANCE.md#recouvrement-des-instructions-du-68030). Tranché par le même essai avec le mode vidéo noté.

[F] Les deux lois viennent d’un seul Falcon, en VGA 256 couleurs.

## Blitter continu avec et sans cache

[A] [Programme de Cyprian](https://www.atari-forum.com/viewtopic.php?p=484606#p484606),
[captures de redpixel](https://www.atari-forum.com/viewtopic.php?p=484654#p484654)
et [précisions sur les essais](https://www.atari-forum.com/viewtopic.php?p=484666#p484666).
Les ID 15 à 17 sont les prises `continuous` à 250 Méch/s. Une concession complète
va de BGACK↓ inclus à BGACK↑ exclu. Compter les AS↓ à l’intérieur, puis les AS↓
entre deux concessions. L’attribution au blitter repose sur la charge de test.
BGACK seul n’identifie pas un maître quelconque sur un Falcon en activité.

| ID | Réglage | AS↓ sous BGACK | Intervalles AS↓ → AS↓ d’une même concession égaux à 5 horloges CPU |
|---|---|---|---|
| 15 | HOG, cache | 1 048 576 dans une seule concession | 875 277 / 1 048 575 |
| 16 | Non-HOG, cache | 8 854 concessions de 64 | 460 694 / 557 802 |
| 17 | Non-HOG, sans cache | 11 618 de 63, 3 874 de 64, une de 17 | 802 233 / 964 394 |

Le minimum et le mode sont de **5 horloges** dans les trois acquisitions. Le maximum
est de 58. L’intervalle entre deux AS↓ inclut les éventuelles attentes. En HOG,
134 316 511 échantillons sous BGACK représentent 537,266 ms, 8 619 164 fronts
CPUCLK↓ et 524 288 fronts R/W↓ pour la copie de 1 Mio.

En non-HOG, associer la pause à la concession **suivante**. Repérer le dernier BR↓
dans la pause et séparer les AS↓ qui le précèdent de ceux qui le suivent.

| ID | AS avant BR | AS de BR à BGACK | AS sous BGACK ensuite | Occurrences |
|---|---:|---:|---:|---:|
| 16 | 64 | 0 | 64 | 8 853 |
| 17 | 64 | 0 | 64 | 3 873 |
| 17 | 64 | 1 | 63 | 11 617 |
| 17 | 64 | 1 | 17 | 1 |
| 17 | 31 | 0 | 63 | 1 |

Avec le cache, chacune des 8 853 pauses complètes dure **1 269 fronts CPUCLK↓**
pour 64 AS↓, dans la boucle de scrutation de ce programme. Sans cache, les deux
cas isolés restent dans la table. Le couple 65 + 63 donne une cible pour la fenêtre
de reprise déjà prévue par `Blitter::noteCpuBusAccess` et `armPreStartWindow`.
Il ne démontre ni sa durée exacte ni un changement du registre de version.

### Prise et restitution du bus

[A] Mêmes captures ID 16 et 17, relues le 28 décembre 2026 sur 24 346 concessions.
Valeurs les plus fréquentes, en horloges de 16 MHz.

| Intervalle | Horloges |
|---|---:|
| Dernier AS↓ du CPU → BR↓ | 3 |
| Dernier AS↓ du CPU → BGACK↓ | 7 |
| BGACK↓ → premier AS↓ du blitter | 5 |
| BGACK↑ → premier AS↓ du CPU | 2 |

Avec le cache, 64 accès du CPU alternent avec 64 du blitter. Sans cache, 75 % des
concessions valent 63 accès après 65 du CPU. [F] Lecture proposée : le 68030 a déjà lancé un
accès quand BR tombe, et le blitter le compte. NeoST applique ces délais au Falcon à 16 MHz
(`Blitter::noteCpuBusAccess`, `src/core/Blitter.cpp`). Le délai entre l’écriture de BUSY et la
prise du bus ne repose que sur une occurrence (ID 15). [F] À 8 MHz, les valeurs du ST
restent en place, faute de capture.

## Contrôles tirés du forum Exxos

### Chemin du DSP et horloges

[A] Le [relevé de David sur Falcon sans accélérateur](https://github.com/dh219/DFB/wiki/DSP)
montre quatre impulsions de DSACK0 lors d’une écriture longue au port hôte, à
100 ns par division (`Falcon-DFB/wiki_resources/DSACK0_stock.jpeg`, `6546e03e…`).
[A] Sur la photo de 512 × 384 pixels, à mi-hauteur du signal, les quatre fronts
descendants passent vers les abscisses 108, 162, 216 et 270. Les six divisions
centrales couvrent environ 174 pixels. L’intervalle moyen est donc voisin de
`(270 − 108) / 3 × 600 / 174 = 186 ns`, compatible avec **trois horloges**
à 16 MHz et nettement inférieur aux 250 ns de quatre horloges. Il s’agit
des trois intervalles internes à cette écriture. [F] Sans AS, CPUCLK ni opcode,
on ne peut dater le premier acquittement depuis le début de l’accès, identifier
l’instruction ou étendre la mesure aux lectures. Le banc `testFalconDspWrite`
contrôle séparément les coûts cumulés de Nimbench.

La photo en DFB1 et les captures de l’ancienne révision instrumentent des configurations
différentes. Le signal DSACK relevé sur le connecteur ne se confond pas avec le
DSACK0 du processeur. Voir aussi les [deux chemins dans U68](SILICIUM_MESURES.md#deux-chemins-dans-u68).

[A] Sur un [Falcon en panne](https://www.exxosforum.co.uk/forum/viewtopic.php?p=85023#p85023),
foft documente l’absence d’acquittement autour de `$FF8940`. L’exemple aide à reconnaître
un cycle sans réponse. Il ne fixe pas le délai normal du SDMA. Même précaution pour
la [recherche de panne de MiKRO](https://www.exxosforum.co.uk/forum/viewtopic.php?p=131549#p131549).
Les [comparaisons de résistances sur les branches FPU et SDMA](https://www.exxosforum.co.uk/forum/viewtopic.php?p=88918#p88918)
et le [montage V4](https://www.exxosforum.co.uk/forum/viewtopic.php?p=88919#p88919)
concernent des circuits modifiés. Conserver le point de sonde de chaque courbe.

### Erreur du bus et sélection du DSP

[A] [Badwolf, accès bloqué à `$0F3FC0`](https://www.exxosforum.co.uk/forum/viewtopic.php?p=133734#p133734)
sur un Falcon en panne. Il [rapporte ensuite](https://www.exxosforum.co.uk/forum/viewtopic.php?p=133760#p133760)
XBERR à l’entrée d’U63 sans sortie EBERR correspondante. La pièce jointe est un schéma
annoté. Dans [le compte rendu final](https://www.exxosforum.co.uk/forum/viewtopic.php?p=133984#p133984),
AXDSP reste vers 2 V après avoir commuté normalement. Le redémarrage fonctionne après
intervention sur U44. La cause électrique exacte reste incertaine.

[D] [Équations reconstruites publiées par Czuba](https://www.exxosforum.co.uk/forum/viewtopic.php?p=134136#p134136),
`F030_GALs_Czuba.zip`, `bead7487…`, 30 mai 1997. Dans `U63.GAL:45–51`,
la validation de la sortie EBERR et la valeur pilotée obéissent à deux équations
distinctes. EDSP peut interdire la validation de cette sortie. Dans `U68.GAL:36–37`,
AXDSP contribue à EDSP avec AS, DSP et A5–A3. La [révision de pakman](SILICIUM_MESURES.md#deux-chemins-dans-u68),
`F030_U68.pld:64`, reprend ce terme. Comparer les deux côtés d’U63 en enregistrant
également EDSP, DLYAS et les acquittements. Ce cas ne donne pas une durée de
temporisation sur Falcon sain.

### Test de réception du son par le DSP

[B] Atari, [ECO 1643](https://mikrosk.github.io/clockpatch/Eco1643.pdf), 1993, f. 1–3,
`7933d9e1…`, dossier `Falcon-horloges/Atari-MiKRO/`. Pour les craquements en lecture
DMA, l’ordre de modification prévoit R221 à 0 Ω et C208 absent sur les cartes
concernées. Il ajoute au disque d’usine C303237 rév. E les deux fichiers DMA2DSP.
La procédure lance le test par F8 et suit un passage complet de la bande verte
de gauche à droite. Une bordure qui vire au rouge indique une erreur.

Les deux membres du [miroir de MiKRO](https://mikrosk.github.io/clockpatch/f030test.zip)
coïncident octet par octet avec `silicium/01-Falcon/f030test.zip`. Les ZIP diffèrent.
Le PRG fait 1 692 octets (`4b8fb44eecfb…`) et le LOD 897 (`0099a1820ba8…`).
Les tailles concordent avec la feuille 2. Il manque une empreinte Atari pour certifier
l’identité avec la disquette de production.

[C] Lecture statique de la section TEXT du PRG, adresses relatives à son début,
après l’en-tête de 28 octets. De `+$20A` à `+$236`, l’essai écrit 8 puis 0 dans
`$FF8936` et initialise `$FF8930/32/34` à 0, `$0080`, 1. De `+$23C` à `+$26C`,
il établit un tampon de 65 536 octets. Il lance le DMA en écrivant 3 à `$FF8900`
à `+$290`. La boucle demande quatre longs au DSP, teste le troisième
(`+$15C`, `+$194`) et écrit `$0400` à `$FF8240` par `+$2B6` s’il est non nul.
Comparer le flux reçu et l’écriture palette lors d’un futur essai. Aucun résultat
d’exécution dans NeoST n’est déduit de cette inspection.

### DMA et blitter du ST

[A] [Oscilloscope deux voies d’exxos](https://www.exxosforum.co.uk/forum/viewtopic.php?p=100496#p100496),
mai 2023. Sur les courbes ACK/DRQ, DRQ est pris **en sortie d’inverseur**. Les
[comparaisons de supports](https://www.exxosforum.co.uk/forum/viewtopic.php?p=100499#p100499)
placent la demande du disque mécanique plutôt près du front montant de CLK8,
celle de l’UltraSatan sur le plateau haut et celle du Pico plutôt au front descendant.
Le seuil de panne proposé dans le fil reste une hypothèse [F] liée au montage.
Comparer chaque polarité, le modèle de carte et le sens du transfert avant de modifier
les temporisations DMA. Les photos sont rangées par numéro de publication dans `ST-DMA/`.

Dans [sa note sur les FIFO](https://www.exxosforum.co.uk/forum/viewtopic.php?p=124798#p124798),
Jorge Cwik décrit la logique interne du DMA ST. Le PDF joint est identique à
`Cwik_ST_DMA_FIFO_2025.pdf` (`b4c4727e…`). [L’auteur précise](https://www.exxosforum.co.uk/forum/viewtopic.php?p=125093#p125093)
qu’il a relevé les connexions sur le silicium. Les délais de propagation des portes
sont estimés. Éviter de déduire une durée en nanosecondes de ses simulations.

[F] Pour l’arbitrage à trois fils du ST, [ijor propose](https://www.exxosforum.co.uk/forum/viewtopic.php?p=16651#p16651)
un intervalle d’une horloge entre réception de BG et activation de BGACK, puis une
horloge et demie jusqu’au relâchement de BR. Tester avec trois sondes simultanées
sur ST. Ce témoignage ne décrit pas l’arbitrage interne du COMBEL du Falcon.

[C] Le [BLITTST d’ijor sur Exxos](https://www.exxosforum.co.uk/forum/viewtopic.php?p=91864#p91864)
est identique au ZIP d’Atari-Forum (`67801123…`). Dans le TEXT de `BLITTST.TOS`, le test
charge X à 72 et Y à 1 (`+$2C–$32`), lance le blitter par `$FF8A3C` à `+$40`, puis
arrête et relit X à `$FF8A36`. Le résultat à `+$52` est **72 moins X restant**.
Ce nombre mesure le travail réalisé avant l’arrêt. Il ne provient pas d’un registre de version.

[A] [Sur un STE de série, exxos](https://www.exxosforum.co.uk/forum/viewtopic.php?p=91912#p91912)
rapporte `$003F` puis `$0040` après échange du CPU avec le même blitter.
[Autres combinaisons essayées](https://www.exxosforum.co.uk/forum/viewtopic.php?p=91930#p91930).
[F] [Explication d’ijor](https://www.exxosforum.co.uk/forum/viewtopic.php?p=91953#p91953) à vérifier
en capturant la fin de l’écriture de BUSY, BR, BG et AS ensemble. Une demande assez
tardive laisserait au CPU un accès compté dans les 64. Distinguer ce retard au
démarrage de l’effet du [rappel de BGACK en fin de cycle](https://www.exxosforum.co.uk/forum/viewtopic.php?p=95670#p95670).
Les [photos de la H5](https://www.exxosforum.co.uk/forum/viewtopic.php?p=120928#p120928)
comparent un blitter réel et une implémentation FPGA sur cette plateforme.

### Accès sans acquittement sur Mega ST4

[A] [asapreta, Exxos p121075](https://www.exxosforum.co.uk/forum/viewtopic.php?p=121075#p121075),
`Mega-ST4/p121075/INICIO-FIM.csv`, SHA-256 `1dcd2ce0940e…`, **machine en panne**.
Les 194 327 lignes de données suivent une grille de 1/24 µs déduite des horodatages.
On dispose de AS, DTACK, HALT, A1–A3, UDS et LDS. CLK, R/W, BERR, les données et le
reste de l’adresse manquent.

[L’auteur rapporte ensuite](https://www.exxosforum.co.uk/forum/viewtopic.php?p=121108#p121108)
un redémarrage du TOS après intervention sur la DRAM. La capture précède la réparation.

Sur 34 863 intervalles AS bas complets, 1 639 gardent DTACK haut du début à la fin.
UDS et LDS s’activent dans chacun de ces intervalles. Chercher seulement un front
descendant de DTACK ajouterait quatre faux cas où DTACK est déjà actif au début.

| Durée sur la grille du CSV | Nombre de cas |
|---|---:|
| AS bas 199 pas, soit 8,292 µs | 1 446 |
| AS bas 200 pas, soit 8,333 µs | 193 |
| AS↓ du cycle sans réponse → prochain AS↓, 233 ou 234 pas | 475 et 1 163 |

Les deux derniers cycles sont sans acquittement. HALT↓ survient 20 pas après le
dernier AS↑. Pour refaire le comptage, lancer `python3 lecture.txt` dans le dossier
du CSV et comparer la sortie à `sans-dtack.tsv`.

[B] Atari, [MegaST Bus](https://mikrosk.github.io/doitarchive/doit_st/030b.htm),
9 mai 1991, section BERR. Le délai de 64 horloges concerne le déclenchement de BERR.
La largeur d’AS inclut aussi la réaction du processeur.

Depuis le 28 décembre 2026, `kBerrTimeoutWait` (`src/core/Cpu68k.cpp`) vaut 64 horloges
d’attente au lieu de 60, ce qui porte l’accès à 68. Cette capture n’en est pas la seule
raison. [A] Les [801 erreurs de bus chronométrées par Dio](ATARI_FORUM_MESURES.md#résultats-de-neost-sur-les-tables-de-dio)
sur STE tombent alors au même décalage constant que ses 856 erreurs d’adresse, qui ne
comptent aucun délai de bus. Avec 60, les deux familles s’écartaient de quatre cycles.
Il reste à sonder BERR et CLK sur une carte saine avec un accès connu. Ne pas
généraliser cette mesure au Mega STE ou au Falcon.

## Refaire les comptages

Depuis la racine du dépôt, avec Python 3, NumPy et les fichiers locaux. Le répertoire
de sortie doit être neuf ou vide. La lecture prend quelques minutes.

```sh
resultats="$(mktemp -d)"
python3 extern/datasheets/exxos/mesures/lecture.txt "$resultats"
for table in "$resultats"/*.tsv
do
    cmp "$table" "extern/datasheets/exxos/mesures/$(basename "$table")" || exit 1
done
```

`sources.tsv` reprend les empreintes des treize acquisitions, leur cadence et les bornes
réellement conservées dans chaque fichier. Le lecteur vérifie les empreintes et
les longueurs de blocs. `filtre.tsv` garde les effectifs après chaque filtre.
`acquittement.tsv` et `occupation.tsv` permettent de changer le regroupement sans relire
les acquisitions. Les captures n’ont pas été modifiées.
