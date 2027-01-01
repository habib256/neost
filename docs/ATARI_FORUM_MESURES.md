# Mesures Atari-Forum pour NeoST

Relevés publiés sur Atari-Forum et par ses membres, sur de vrais ST, STE, Mega STE, TT et Falcon : 68000, MFP, GLUE et
Shifter, BLITTER, YM2149, COMBEL, VIDEL et DSP. Chaque section donne la machine, la source, et ce que NeoST en rejoue.
À ouvrir pour choisir une référence de silicium ou retrouver le banc d’un relevé : partir de la machine, du mode
vidéo, des horloges et du signal observé. Les grades suivent [CLAUDE.md](../CLAUDE.md#grades). Selon la section, la valeur
de NeoST vient d’une sonde locale ou du rejeu du programme d’origine. [Bancs](#rejouer-les-contrôles)

| Question | Première référence |
|---|---|
| Le 68000 profite-t-il de la phase laissée par l’instruction précédente ? | [A] [Dio sur STE](#68000-sur-ste), [résultats](#résultats-de-neost-sur-les-tables-de-dio) |
| Que place le 68000 sur la pile lors d’une faute ? | [A] [Quatre tables de Dio](#exceptions-du-68000-sur-ste) |
| Quelle latence entre DE et l’interruption du Timer B ? Que disent les manuels de service ? | [Timer B et diagnostic Atari](#timer-b-et-diagnostic-atari) |
| D’où vient l’horloge du YM ? Quel quartz sur Mega 2 ? Le SC1224 change-t-il à 50 Hz ? | [Manuels Atari](#horloge-du-ym-quartz-du-mega-2-et-sc1224-daprès-les-manuels-atari) |
| Combien de temps la RAM du Falcon occupe-t-elle le bus ? | [A] redpixel et ijor, [p484195](https://www.atari-forum.com/viewtopic.php?p=484195#p484195), [accès RAM](#accès-ram) |
| Quelle voie, quel mode dans une capture de redpixel ? | [Corrections de câblage et de mode](#corrections-de-câblage-et-de-mode) |
| Quand la couleur apparaît-elle après DE sur le Falcon ? | [A] [Quatre captures RGB de redpixel](#fronts-du-videl-en-rgb) |
| Que font les bits de `$FF8007` ? | [Registre de contrôle et contention](#registre-de-contrôle-et-contention) |
| Existe-t-il une netlist du VIDEL ? Quels jeux de registres essayer ? | [VIDEL et jeux de registres](#videl-et-jeux-de-registres) |
| Que coûtent le BLITTER, les rafales et le MFP du Falcon ? | [Retours de f030probe](#retours-de-f030probe) |
| Le Mega STE exécute-t-il la boucle du test à la bonne vitesse ? | [A] bullis1 et AtariZoll, [indices HWTST](#mega-ste-et-hwtst) |
| Quel est le coût des écritures du BLITTER sur Mega STE ? | [A] [Retour BLITTIME de DarkLord](#blittime-sur-mega-ste) |
| Les attentes du DSP coûtent-elles le bon nombre de cycles ? | [A] Falcon030 d’Anima, [DSPPROBE](#dsp56001-et-ssi), [port hôte](#port-hôte-et-st-ram) |
| Les niveaux fixes du YM sont-ils justes ? | [A] 1040 STF de Paulo Simoes, [tables brutes](#niveaux-fixes-du-ym2149-tables-de-paulo-simoes) |
| Le YM suit-il la bonne cadence sur STFM et sur STE ? | [Prises de Tattersall](#signaux-du-ym2149-sur-stfm-et-ste) |
| Comment le STE décode-t-il une commande Microwire ? | [Microwire du STE](#microwire-du-ste-lmc1992) |
| Que lit-on de `$0` à `$7`, et qui peut écrire sous `$800` ? | [Quatre premiers mots en ROM](#quatre-premiers-mots-en-rom-et-frontière-800) |
| Jusqu’à quand une écriture en RAM change-t-elle la ligne affichée ? | [Écriture en RAM pendant la ligne](#écriture-en-ram-pendant-la-ligne) |
| Quelles bascules donnent 0, 14 ou 162 octets, et dans quel état de réveil ? | [Lignes de ljbk](#lignes-de-0-et-162-octets-stop-et-états-de-réveil), [14 octets](#la-ligne-de-14-octets-et-le-classeur-de-2013), [empreintes](#archives-et-empreintes-des-programmes-de-ljbk) |
| Que donne une impulsion haute résolution sur le HSYNC ? | [HSYNC manqué](#hsync-manqué) |
| Quand une écriture atteint-elle le Shifter ? | [CS et LOAD du Shifter](#cs-et-load-du-shifter-sur-un-vrai-st) |
| Combien de cycles attend un accès au MFP ? | [Attente du MFP sur STFM](#attente-du-mfp-sur-stfm) |
| Où sont le tracé du WD1772 et les tables de longueurs de ligne ? | [WD1772 et ST STE Scanlines](#tracé-du-wd1772-et-tables-st-ste-scanlines) |
| Dans quel sens GPIP3 suit-il BUSY ? | [Polarité de GPIP3](#polarité-de-gpip3) |
| Combien d’accès par tranche du BLITTER partagé ? | [63 accès sur 65 cycles](#blitter-du-ste-et-du-mega-ste-63-accès-sur-65-cycles) |
| Le joystick fait-il giguer le Timer B ? | [Gigue du MFP](#gigue-du-mfp-avec-le-joystick) |
| Quelles longueurs de ligne servir de cas de test ? | [DrCoolZic et Troed](#longueurs-de-ligne-de-drcoolzic-et-test-haute-résolution-de-troed) |
| Quel débit en ST-RAM sur TT ? | [NemBench](#débit-st-ram-du-tt-sous-nembench) |

Les pièces restent hors Git dans `extern/datasheets/atari-forum/`. Ouvrir `index.html` ou consulter
`inventaire.tsv`, `complements.tsv`, `suite.tsv`, `silicium.tsv` et `retours.tsv`. Les chemins numérotés ci-dessous partent de ce dossier.
Pour l’intégrité, y lancer `shasum -a 256 -c SHA256SUMS.txt` ; celle des captures Saleae est décrite dans
`26-Saleae/verification.txt`. Les 26 captures Saleae sont
accessibles dans les sections 04, 10 et 15. `26-Saleae/canaux.tsv` répertorie les 237 voies
numériques, leurs libellés, les fréquences et les seuils configurés. Lire les rectificatifs
de `15-Falcon-bus/captures.tsv` avant d’interpréter les signaux.

Pistes suivies sans résultat, versions incertaines de HWTST, recherche de la netlist du VIDEL et détail de l’hypothèse
SCLK/bus écartée : [archive des recherches](archive/ATARI_FORUM_RECHERCHES.md).

## 68000 sur STE

[A] [Dio, 25 mars 2009](https://www.atari-forum.com/viewtopic.php?p=142298#p142298)
a mesuré les instructions du 68000 en RAM sur STE. Il a recoupé les durées sur STFM.
La vérification des phases reste limitée au STE. Sa [méthode](https://www.atari-forum.com/viewtopic.php?p=142343#p142343)
utilise la HBL et deux lectures de `$FF8209`. Il soustrait le coût des lectures et du NOP
de fin. Il signale des lectures instables du compteur en phase impaire sur STE.

`21-68000/cycles-phase.tsv` associe les **979 cases renseignées** des deux tables, avec
le numéro de ligne et la colonne d’origine. Dix lignes supplémentaires sans tableau de
phase correspondant restent dans `t16240.txt`. Selon Dio, une instruction marquée **L**
laisse une phase impaire. Une instruction **A** peut l’accepter, avec un gain annoncé
de quatre cycles pour la paire. [F] Rejouer les deux instructions en RAM, isolées puis
enchaînées, en conservant la même phase de départ. Vérifier les accès bus si le gain diffère.

[A] Sur [STFM, Dio a relevé les accès en lecture et en écriture](https://www.atari-forum.com/viewtopic.php?p=255994#p255994).
Dans `21-68000/p255994/tracegen_write_1.png`, WDAT est actif pour la RAM, la palette
et la résolution. Il reste inactif pendant les écritures annotées de synchronisation
et du MFP. [F] Comparer d’abord le nombre de fronts CLK entre AS et DTACK pour ces cinq
accès. L’ordre des lectures est incertain. [Dio signale deux sondes flottantes](https://www.atari-forum.com/viewtopic.php?p=256289#p256289)
et une résolution insuffisante pour interpréter les pics brefs.

### Exceptions du 68000 sur STE

[A] Dio, STE réel, 18 mars 2013, fil [Program counter and exception](https://www.atari-forum.com/viewtopic.php?t=24770).
Les quatre tableaux publiés sont conservés dans `33-Dio/p228066.txt` à `p228069.txt`.
`exceptions.tsv` reprend **1 719 cases renseignées**. Les 13 cas du
[30 mars 2009](https://www.atari-forum.com/viewtopic.php?p=142653#p142653)
concordent sur tous les champs de `21-68000/erreurs-adresse.tsv`.

| Faute | Phase « early » (A0) | Phase « late » (A1) |
|---|---:|---:|
| Adresse | [682](https://www.atari-forum.com/viewtopic.php?p=228066#p228066) | [174](https://www.atari-forum.com/viewtopic.php?p=228067#p228067) |
| Bus | [685](https://www.atari-forum.com/viewtopic.php?p=228068#p228068) | [178](https://www.atari-forum.com/viewtopic.php?p=228069#p228069) |

`paires.tsv` rapproche **778 couples** à instruction, colonne et phase identiques.
L’IR et le code de faute concordent sur les 778. Le PC empilé diffère pour deux lignes
de la colonne `I(A)` en phase `early`, les lectures `MOVEM.W` et `MOVEM.L` vers D0–D3
(`4CB0`, `4CF0`). Le PC vaut début + 4 sur erreur d’adresse et début + 8 sur erreur de bus.
Pour ces deux instructions, Dio donne respectivement 68 et 136 cycles.
Sur les 24 cas de `move.w *,-(a1)` en phase `late`, l’IR empilé vaut `4E71`.

Dio émet des réserves sur le SR et sur le décalage de faute. Il signale aussi des
[dépassements de ligne dans son chronométrage](https://www.atari-forum.com/viewtopic.php?p=142885#p142885).
Les valeurs extrêmes et les astérisques sont conservés. [F] Rejouer les deux MOVEM
avec le même registre d’index, le même déplacement et le même point de faute avant
de généraliser un écart. Le [source du testeur](https://www.atari-forum.com/viewtopic.php?p=243250#p243250)
reste distinct des tables publiées.

### Résultats de NeoST sur les tables de Dio

`tests/dio_ste_logic.cpp` rejoue les tables dans `neost-selftest`,
sur un STE simulé. `tools/gen_dio_cases.py` produit les cas à partir des fichiers locaux.
9 751 contrôles, aucun échec.

| Table | Cas rejoués | Résultat |
|---|---:|---|
| Durées et phases | 957 | Même durée et même phase que sur le STE, seule, après une instruction **L** et avant une instruction **A** |
| Erreurs d’adresse | 856 | Même PC, même IR, même code. Durée au même décalage constant de 4 cycles |
| Erreurs de bus | 863 | Même PC, même IR, même code. Durée au même décalage constant de 4 cycles pour 802 d’entre elles |

[F] Ce décalage constant viendrait de l’étalonnage de Dio, qui soustrait un gestionnaire dont
il ne donne pas la durée. Sa source le confirmerait.

Le délai de l’erreur de bus relie les deux familles. `kBerrTimeoutWait` (`src/core/Cpu68k.cpp`) vaut 64 horloges
d’attente, ce qui porte l’accès à 68. [A] Les 802 erreurs de bus chronométrées par Dio sur STE tombent alors au même
décalage constant que ses 856 erreurs d’adresse, qui ne comptent aucun délai de bus. Avec 60, les deux familles
s’écartaient de quatre cycles. La [capture d’un Mega ST4 en panne](SILICIUM_MESURES.md#accès-sans-acquittement-sur-mega-st4)
va dans le même sens, sans être une mesure sur carte saine. Une rédaction antérieure en comptait 801 : le test attend
679 + 123 durées concordantes (`tests/dio_ste_logic.cpp:113-116`), soit 802.

Décompte, d’après `tests/dio_ste_cases.inc` et les nombres attendus par le test :

- durées et phases : 957 des 979 cases publiées ; le générateur écarte les 22 autres, multiplications, divisions et formes
  qu’il n’assemble pas ;
- fautes : les 1 719 cases publiées, soit 682 + 174 erreurs d’adresse et 685 + 178 erreurs de bus ;
- durées des fautes : 1 658 au décalage constant. 61 erreurs de bus restent hors du compte, parce que NeoST en diffère ou que
  le relevé n’est pas exploitable : six opérations `.L` immédiates vers un opérande `.L`, en phase « early »
  ([TODO](../TODO.md), « Dio : six opérations .L immédiates où NeoST diffère »), et 55 fautes tardives, où Dio signale un
  débordement de ligne dans son chronométrage.

## Timer B et diagnostic Atari

[E] Dans son [rectificatif de 2020](https://www.atari-forum.com/viewtopic.php?p=391373#p391373),
ijor précise que sa [remarque de 2016](https://www.atari-forum.com/viewtopic.php?p=292608#p292608)
concernait la propagation de INTR à IPL dans GLUE. Il juge ce délai faible et attribue
au MFP presque toute la latence hors CPU, sans chronogramme ni distribution de la gigue.
Note locale : `22-MFP/t37990-lecture.txt`.

[B] Atari, *Mega 2 / Mega 4 Field Service Manual*, C399010-001 rév. A, janvier 1988,
§ 3.8, p. 39 du [scan](https://retronik.silicium.org/DOCUMENTS/Info/Atari_ST/Atari%20Mega%202%20et%204%20Field%20Service%20Manual%20Rev.A%20%28Atari%201988.01%29.pdf#page=39),
SHA-256 `5be8f5f865e0c757fa9ac4223bd626079da58494d1d7bca09bb90b56f6686b79`.
Pour la mire, Atari attend une requête sur la broche 32 du MFP tous les deux DE
de la broche 20, soit environ 126 µs dans ce test. Cette période ne mesure pas
la latence DE → INTR. Le manuel signale des interruptions parasites si le clavier
est débranché. Il indique aussi une rampe de huit niveaux sur Q6 bleu, Q7 vert et Q8 rouge.

[B] Atari, *520STF / 1040STF Field Service Manual*, 3 mars 1990,
[p. 75 du scan](https://retronik.silicium.org/DOCUMENTS/Info/Atari_ST/Atari%20520-1040STF%20Field%20Service%20Manual%20%28Atari%201990.03.03%29.pdf#page=75),
SHA-256 `571a9f50a22415059c666d6703358b19e6dd365b444fa143b82e61e499d8ae01`.
Comme au § 3.11 du manuel Mega, T3 couvre DE et l’interruption MFP, T4 le compteur
vidéo, T5 et T6 les accès PSG et 1772. Les deux manuels se trouvent dans `25-Atari/`.
Le [recueil attribué à Atari France](https://retronik.silicium.org/DOCUMENTS/Info/Atari_ST/Atari%20ST%20premiere%20schematique%20%28Atari%20France%201989%29.pdf#page=6)
y ajoute le schéma de distribution des horloges p. 6. [E] Sa date est incertaine.

[F] Pour isoler la gigue, garder le clavier branché et au repos puis provoquer
une interruption ACIA. Dater DE, INTR, IPL, IACK et la lecture du vecteur sur une
base commune. Conserver les délais par intervalle et par phase. Le
[protocole IACK du Mega STE](MFP_IACK_MEASUREMENT.md) couvre une partie de ce trajet.

### Horloge du YM, quartz du Mega 2 et SC1224 d'après les manuels Atari

[B] Les deux manuels de service et le recueil cités ci-dessus (`25-Atari/`) règlent trois points de plus :

- **Horloge du YM sur ST** : le GLUE divise le 8 MHz et sort 2 MHz (br. 54) vers CLK du 2149 (br. 22). Manuel Mega, § 2.2
  et fig. 16, p. PDF 31 ; manuel STF, p. PDF 20. La hauteur du son suit donc le quartz : −2,3 cents sur un ST NTSC.
- **Quartz du Mega 2** : « the only difference between the Mega 2 and Mega 4 is the size of its RAM » (p. 1.1), OSC1 à
  32,0424 MHz dans la liste de pièces commune (p. PDF 66).
- **SC1224 à 50 Hz** : p. PDF 18 et 19 du recueil (SHA-256 `d47ade410e9165b7cdabbb4b532a6021268a26077c4c832a128a5b7fc62cc097`), la synchro n'entre que dans l'oscillateur vertical d'IC701 et la rampe se
  charge par des composants fixes, sans commutation. La hauteur d'une ligne est donc la même à 50 et à 60 Hz.

## Falcon et Combel

`15-Falcon-bus/t45254.txt` rassemble les 87 messages du [fil 45254](https://www.atari-forum.com/viewtopic.php?t=45254).
`captures.tsv` relie les 26 acquisitions de redpixel aux messages, aux fichiers et aux corrections.
Lire ce tableau avant d’utiliser une étiquette de voie ou une résolution du nom de fichier.

### Accès RAM

[A] Falcon de redpixel, [réglage normal](https://www.atari-forum.com/viewtopic.php?p=484120#p484120),
[attente supplémentaire](https://www.atari-forum.com/viewtopic.php?p=484176#p484176).
Les deux images de [l’analyse d’ijor](https://www.atari-forum.com/viewtopic.php?p=484195#p484195)
montrent les valeurs suivantes. Le repère 0 ouvre le cycle, le 1 le ferme et le 2 marque
l’activation de DTACK. La largeur de l’impulsion AS seule sous-estime le cycle.

| Réglage DRAM | Périodes CPUCLK entre 0 et 1 | AS bas | Deux fronts descendants AS | Du repère 0 au 2 |
|---|---:|---:|---:|---:|
| Par défaut | 4 | 188 ns | 252 ns | 116 ns |
| Attente supplémentaire | 5 | 252 ns | 312 ns | 164 ns |

Ce sont des minima observés. Conserver les deux expériences à 8 MHz et le mode de bus STE
à part. Les sources d’evil décrivent les écritures de mode dans
[fal8mhz.zip](https://www.atari-forum.com/viewtopic.php?p=484104#p484104) et la suite de lectures,
changement et restauration du mode dans [videlrw.zip](https://www.atari-forum.com/viewtopic.php?p=483980#p483980).

Comparer les fronts CPUCLK de début et de fin, en séparant le cavalier, la fréquence et le maître du bus.

[D] Reconstruction d’ijor, [C302995 v0.1, novembre 2026](https://www.atari-forum.com/viewtopic.php?p=504492#p504492),
`CombelSpiceNetlist.sp:1-178` : la notice attribue l’attente au retard d’AS avec BMODE bas. Vérifier la logique des
fronts sur la capture avant tout calcul de délai. Empreinte de l’archive, simulation logique et limites :
[netlist du COMBEL](COMBEL_NETLIST.md). `combel-brochage.tsv` associe les 208 broches
aux 150 ports du sous-circuit, alimentations regroupées. Repères du **Combel** pour l’analyse
du bus vidéo et du BLITTER — BMODE 4, VLD 30, VREQ 60, BR 116, DTACK 119, AS 186, CPUCLK 191 et BGACK 198.

### Corrections de câblage et de mode

| Source sur le Falcon de redpixel [A] | Interprétation à garder |
|---|---|
| [p483849](https://www.atari-forum.com/viewtopic.php?p=483849#p483849) | Sur le **VIDEL**, lire VLD sur la broche 69. La broche 66 du premier essai correspond à la vidéo bleue. |
| [p484031](https://www.atari-forum.com/viewtopic.php?p=484031#p484031) et [p484047](https://www.atari-forum.com/viewtopic.php?p=484047#p484047) | XDTACK remplace EDTACK du DMA. Choisir ensuite XDSACK1. L’essai à 1,8 V, seuil à 0,9 V, ajoute des parasites. |
| [p484068](https://www.atari-forum.com/viewtopic.php?p=484068#p484068) | Oscillogrammes 16 et 32 MHz au VIDEL. Tenir compte du seuil de 1,6 V pour le rapport cyclique. La mesure au SDMA reste ouverte. |
| [p484654](https://www.atari-forum.com/viewtopic.php?p=484654#p484654) et [p484666](https://www.atari-forum.com/viewtopic.php?p=484666#p484666) | Pour le mode HOG, ijor retient `Falcon BLITTER continuous hog cache.sal`. Il exclut le premier blit de la capture au démarrage. Il lit cinq horloges par accès RAM du BLITTER, hors attente vidéo. |
| [p486444](https://www.atari-forum.com/viewtopic.php?p=486444#p486444) et [p486989](https://www.atari-forum.com/viewtopic.php?p=486989#p486989) | Le mode RGB au démarrage reste incertain. Le second écran blanc à bordures noires a été acquis sans sonde 25 MHz, avec filtrage sauf sur le 32 MHz. |
| [p487008](https://www.atari-forum.com/viewtopic.php?p=487008#p487008), [p487010](https://www.atari-forum.com/viewtopic.php?p=487010#p487010) et [rectificatif](https://www.atari-forum.com/viewtopic.php?p=487025#p487025) | Bureau noir, bordures blanches, **640 × 200 × 256 non entrelacé** malgré « 640x400 » dans le nom. ijor lit G5 bas pendant 640 cycles sur la plupart des lignes. Le blanking reste à mesurer. |

Sur le même Falcon, la [prise MONO du test mémoire](BUS_FALCON_MESURES.md#dates-de-vreq-par-rapport-à-ras0-et-à-de)
place la première demande vidéo 6,500 à 6,508 µs avant DE [A]. La phase du service
mémoire reste inconnue sur cette prise.

### Fronts du VIDEL en RGB

[A] Falcon030 de redpixel, 12 octobre 2025, analyse numérique locale des quatre dernières
prises de `15-Falcon-bus/captures.tsv`. Dans chaque mode, **50 trames complètes** contiennent
chacune 313 lignes et 200 impulsions DE. Le nombre de fronts montants DOTCK pendant DE
correspond à la largeur annoncée sur les **40 000 lignes actives**. Les VREQ sont comptés
du front descendant HSYNC au suivant.

| Mode RGB | Fronts montants VREQ par ligne active | G5 observé | Lignes retenues sur 10 000 | Fronts montants DOTCK de DE à G5 |
|---|---:|---|---:|---:|
| [320 × 200, 256 couleurs](https://www.atari-forum.com/viewtopic.php?p=486989#p486989) | 6 | haut | 9 900 | 19 |
| [320 × 200, couleurs directes](https://www.atari-forum.com/viewtopic.php?p=487001#p487001) | 11 | haut | 9 750 | 1 |
| [640 × 200, couleurs directes](https://www.atari-forum.com/viewtopic.php?p=487001#p487001) | 20 | haut | 9 750 | 1 |
| [640 × 200, 256 couleurs](https://www.atari-forum.com/viewtopic.php?p=487008#p487008), [mode corrigé](https://www.atari-forum.com/viewtopic.php?p=487025#p487025) | 11 | bas | 7 600 | 19 |

La sélection conserve les lignes dont le plus long créneau G5 du niveau indiqué dure
autant que DE à trois échantillons près, soit 12 ns. Elle ne dépend pas du retard mesuré.
Sur **chacune des 37 000 lignes retenues**, on retrouve le compte indiqué, du front montant
de DE exclu au début du créneau G5 inclus. Les autres lignes restent consultables.
L’acquisition est à 250 Méch/s, avec filtrage de 10 ns sur les signaux étudiés.
G5 dépend du motif. Ce relevé ne fixe ni le blanking analogique ni le délai interne
d’un étage du circuit. Un front VREQ ne suffit pas à compter les accès mémoire.

Dans `27-VIDEL-RGB/`, `lignes.tsv` et `trames.tsv` donnent les relevés individuels,
`sources.tsv` les empreintes des captures. Les durées sont en unités de 4 ns. Pour
recalculer les trois tableaux avec Python et NumPy, suivre `methode.txt`. Le lecteur
vérifie la continuité et la durée de chaque bloc de la version 2. Le
[codage des durées documenté pour la version 3](https://github.com/nemanjan00/sigrok2sal/blob/fedd91c6b640348b2275235e5eea7de6ad771cba/SAL_FORMAT.md#L102-L142)
sert de référence pour cette partie du format.

[F] Pour contrôler NeoST, comparer une ligne de couleur constante et des bordures de
couleur opposée dans chaque mode. Dater séparément DE, VREQ, DOTCK et la sortie verte.
Le [rapport du 25 décembre](https://github.com/AnimaInCorpore/F030TREX/blob/b236f5cafe485135d138d429da40e426fb84ee17/OPTIMIZATION.md#L750-L763)
précise que `f030probe` s’arrête à 640 octets par ligne. Le relevé à 1 280 octets par
ligne ci-dessus renseigne sur VREQ. Le coût CPU de ce mode reste à mesurer.

### Registre de contrôle et contention

- [A] Sur son Falcon sous EmuTOS, [czietz](https://www.atari-forum.com/viewtopic.php?p=484169#p484169)
  rapporte un plantage quand il réactive le BLITTER avec le bit 3 de `$FF8007` à 1.
  [D] D’après la [netlist du COMBEL](COMBEL_NETLIST.md#registres), le blitter ne répond alors plus et le chien de garde finit
  le cycle par une erreur de bus.
- [A] Le même auteur décrit les [écritures avec le bit 5 à zéro](https://www.atari-forum.com/viewtopic.php?p=484168#p484168)
  sur la ROM et la zone protégée sous `$800` comme acquittées sans modification. Il associe les
  [bits 7 et 1](https://www.atari-forum.com/viewtopic.php?p=484249#p484249) aux délais de faute
  de bus et de coprocesseur. La [netlist](COMBEL_NETLIST.md#erreurs-de-bus) et la spécification Falcon d’Atari du 18 septembre 1992
  confirment le bit 7 : 16 ou 32 µs. Le délai du coprocesseur n’a pas été simulé.
- Les coûts du BLITTER et des rafales mesurés par `f030probe` sont dans les [retours de f030probe](#retours-de-f030probe).

### VIDEL et jeux de registres

[A] [ijor, 2 avril 2026](https://www.atari-forum.com/viewtopic.php?p=494420#p494420)
compare les cellules d’E/S de deux puces du Falcon. Les originaux de `20-VIDEL/p494420/`
montrent le polysilicium. Le câblage métallique complet du VIDEL reste à retrouver
auprès du [projet de décapsulation](https://mikrosk.github.io/decap/).

[D] [ijor, le 7 octobre 2025](https://www.atari-forum.com/viewtopic.php?p=486755#p486755),
compare une ligne VGA réelle à la simulation d’une netlist extraite du VIDEL.
Le [tracé du lendemain](https://www.atari-forum.com/viewtopic.php?p=486812#p486812)
compte environ 2 300 portes, 20 000 segments et 16 000 vias, sans le tracé individuel des cellules répétées des quatre blocs
de RAM des angles. Le [modèle de simulation](https://www.atari-forum.com/viewtopic.php?p=486814#p486814)
est presque entièrement synthétisable et comporte de la logique asynchrone.
Le [18 octobre 2026](https://www.atari-forum.com/viewtopic.php?p=502401#p502401),
ijor confirme que le relevé du VIDEL s’arrête aux portes. **Aucune netlist complète du VIDEL retrouvée dans les sources
publiques vérifiées le 27 décembre 2026.**

[D] Deux fichiers à distinguer du tracé d’ijor. Le [VIDEL de Falcon_MiSTer](https://github.com/apolkosnik/Falcon_MiSTer/blob/55f6a48f8c3661bb979ea06d06887c7025a89fc2/rtl/falcon/falcon_videl.sv#L10)
cite Hatari comme référence comportementale. Celui d’[atarichips](https://github.com/fifteenhex/atarichips/blob/3ded9e33d6e4c91b9c1ad01ad5b1d16f804cfcf5/rtl/videl/videl.sv#L11-L16)
reprend les interprétations de Hatari et du pilote Linux. Les révisions, empreintes et
chemins vérifiés figurent dans `extern/datasheets/ct60/controleurs/lectures.tsv`.
Pour exploiter un futur export, vérifier la présence des modèles de RAM et de la
bibliothèque des cellules, puis comparer la ligne VGA de `p486755` en tenant compte
du rôle du COMBEL dans la fin de VREQ.

[B] Atari, *Sparrow Video Chip Specification*, A5, 19 décembre 1991, § 1,
`20-VIDEL/VIDEL.A05.txt`, SHA-256 `c1d132b6bff271b35d0860e0e7fb71b93c3b7ccdd8eca25319d9cb4ff0851e3a`,
décrit le projet avant commercialisation.

[D] Les deux archives RTL de la même section permettent de préparer les essais.
Les 117 modes de [Falcon_MiSTer, hatari_modes.inc, lignes 1 à 8](https://github.com/apolkosnik/Falcon_MiSTer/blob/55f6a48f8c3661bb979ea06d06887c7025a89fc2/tb/videl/hatari_modes.inc#L1-L8)
viennent de Hatari. Cinq jeux supplémentaires sont issus de la simulation.
FalconFPGA fournit 142 vecteurs de [géométrie](https://github.com/dave-1024/falconfpga/blob/7bc34e23879ae71d4f1af4b0b18863ebdc27a4bb/Falcon030_rtl/sim/video/tb_videl_geom.v#L1-L7)
et 149 de [position](https://github.com/dave-1024/falconfpga/blob/7bc34e23879ae71d4f1af4b0b18863ebdc27a4bb/Falcon030_rtl/sim/video/tb_videl_pos.v#L1-L6).
Le second banc écarte les cas du chemin ST. [F] Comparer les registres, DE et la première
lecture de ligne sur Falcon réel, à type de moniteur identique.

### Retours de f030probe

[A] rapporté : `24-Anima/f030probe.tsv` reprend 17 valeurs attribuées au Falcon030
par Sascha Springer. Les sept comptes rendus archivés permettent de séparer les résultats
matériels des paramètres ajustés dans Hatari. Les sorties et journaux bruts de cette sonde manquent.
[Anima, 18 décembre 2026](https://www.atari-forum.com/viewtopic.php?p=507756#p507756)
donne des écarts agrégés sur 400 lignes et sur 56 lignes du BLITTER. La diffusion
[F030Arcade du 27 octobre](https://www.atari-forum.com/viewtopic.php?p=503220#p503220)
précède les mesures du 23 novembre. Le répertoire du ZIP ne contient aucune sortie de cette sonde.
Les trois premières lignes du tableau viennent du relevé du 23 novembre 2026, Falcon030, TOS 4.02, RGB.

| Expérience | Valeur publiée | Point à isoler dans NeoST |
|---|---:|---|
| [A] rapporté : BLITTER en 640 × 400 16 couleurs : remplir, copier, XOR. [Source et modèle D](https://github.com/AnimaInCorpore/hatari/blob/a305097b80c3bda264576570b56db6e2b34e7448/src/blitter.c#L529-L544) | **5,65**, **11,25** et **16,90** cycles CPU/mot en moyenne | Un coût effectif par mot inclut les attentes et dépend du nombre d’accès. |
| Même mode, copie avec le BLITTER à 8 MHz | **17,80** cycles CPU/mot | |
| [A] rapporté : Lecture longue en ST-RAM sur défaut de cache pendant l’affichage, à **80 / 160 / 320 / 640** octets par ligne | surcoûts de **0,41 / 0,73 / 1,31 / 3,17** cycles CPU | [D] Les 25 cycles retenus par le [modèle COMBEL](https://github.com/AnimaInCorpore/hatari/blob/a305097b80c3bda264576570b56db6e2b34e7448/src/includes/combel.h#L26-L34) résultent d’un ajustement. Comparer les quatre écarts à une ligne sans affichage avant de changer le coût des rafales. |
| [Copie avec attente BTST, non-HOG](https://github.com/AnimaInCorpore/hatari/commit/f5d5ba1115100c07f4a7da749e35d88471f28762) | 40,2 cycles CPU/mot | Compter les accès bus du CPU pendant chaque tour. |
| [Copie avec CPU à 8 MHz](https://github.com/AnimaInCorpore/hatari/commit/f5d5ba1115100c07f4a7da749e35d88471f28762) | 18,10 cycles CPU/mot | Distinguer le bit 0 de `$FF8007` du réglage BLITTER à 8 MHz. |
| [Interruption MFP](https://github.com/AnimaInCorpore/hatari/commit/cd928a627e116c9aed2661348b3ffe790003e37f) | 92,7 cycles CPU | Aller-retour complet sur Falcon. La durée du seul IACK reste inconnue. |
| [Écriture longue en ST-RAM à 2 modulo 4](https://github.com/AnimaInCorpore/hatari/commit/059f5068bc0d1938d92909413739f20ce68dda10) | 10,20 cycles CPU | Comparer les deux transferts au cas aligné. |
| [Lecture de mot à 1 modulo 4, cache de données coupé](https://github.com/AnimaInCorpore/hatari/commit/a305097b80c3bda264576570b56db6e2b34e7448) | 12,56 cycles CPU | Les écritures de mot et les accès longs aux adresses impaires restent à mesurer. |

## Mega STE et HWTST

[A] `23-HWTST/avant-02A.tsv` réunit huit résultats des 2 et 3 avril 2013 de
[ljbk](https://www.atari-forum.com/viewtopic.php?p=229120#p229120),
[wietze](https://www.atari-forum.com/viewtopic.php?p=229160#p229160) et
[DarkLord](https://www.atari-forum.com/viewtopic.php?p=229217#p229217).
La version exacte exécutée reste incertaine. Selon le [correctif 02A](https://www.atari-forum.com/viewtopic.php?p=229221#p229221),
une erreur de branchement empêchait le test du son DMA au-delà du STE.
`23-HWTST/versions-prg.tsv` distingue six binaires par empreinte, dont trois nommés `HWTST001.PRG` ; le message initial
distribue désormais la v004, et la v002 originale manque. [D] L’[image de Steven Seagal](https://www.atari-forum.com/viewtopic.php?p=229153#p229153)
dans `34-Recherches/hwtst.png` montre Steem SSE beta sans numéro de révision du PRG.
Les [valeurs par machine](HARDWARE_SOURCES.md#hwtst-de-paulo-simoes-ljbk) sont dans les sources du fer ; cette section garde le rejeu local.

Lecture statique de [HWTST004 de ljbk](https://www.atari-forum.com/viewtopic.php?p=229120#p229120),
`HWTST004.PRG` SHA-256 `f078025fb1f69acf5c88a6150d47bc345d79e454678473fd8341a8579b396074`.
Décalages relatifs à TEXT, après les 28 octets d’en-tête du PRG. En `+$BE` et `+$1BC`, les mots
`D282 BC45 6600 FFFA` codent `add.l d2,d1`, `cmp.w d5,d6`, `bne.w` vers la boucle.
Pour la seconde mesure, D6 démarre à −2 et atteint 0 avant le comptage. Le vecteur VBL
incrémente D6 en `+$4E2`. D2 vaut 1, D5 vaut 12. En `+$1C8` et `+$1CA`, le score devient
**2 × tours + 84**. C’est un indice calculé sur douze VBL. Une période vidéo se mesure séparément.

[F] `19-Controles/mesure-vbl.s` reproduit le compteur à `$20010` en RAM sous EmuTOS,
sur Mega STE 1 Mio sans disque, IRQ4 autorisée par le SCU. La sonde réécrit le contexte et
l’amorçage. Le banc existant `tools/run_hwtst_loop.py` teste le rapport de vitesse avec une
autre boucle (`addq.l`, `nop`, `dbf`). Garder les deux résultats distincts.

| Mode | NeoST | [A] Machine réelle | Écart NeoST moins relevé |
|---|---:|---:|---:|
| NTSC 8 MHz | 133 604 | 133 606 | −2 |
| NTSC 16 MHz sans cache | 133 618 | 133 616 | +2 |
| NTSC 16 MHz avec cache | 291 480 | 291 478 puis 291 476 | +2 puis +4 |
| PAL 8 MHz | 160 256 | 160 268 | −12 |
| PAL 16 MHz sans cache | 160 272 | — | — |
| PAL 16 MHz avec cache | 349 632 | 349 604 à 16 MHz, cache inconnu | +28 si actif |

[A] [bullis1, Mega STE NTSC, passes 1 à 4](https://www.atari-forum.com/viewtopic.php?p=237860#p237860)
et [AtariZoll, Mega STE PAL, TOS 2.06 UK](https://www.atari-forum.com/viewtopic.php?p=240430#p240430).
Le second message ne précise ni la fréquence initiale ni l’état du cache à 16 MHz.
Pour lever l’ambiguïté, relever `$FF8E21`, les dates d’entrée IRQ4 et l’adresse du compteur
sur le même Mega STE. Éviter toute compensation globale de 28 cycles.

### BLITTIME sur Mega STE

[A] [DarkLord, 8 novembre 2026](https://www.atari-forum.com/viewtopic.php?p=504508#p504508),
Mega STE, TOS 2.06, 60 Hz. `32-BLITTIME/BLIT.ZIP` contient le relevé matériel
`BLITTIME.TXT` et le même `BUILD.JSN` que le [banc d’Anima](https://www.atari-forum.com/viewtopic.php?p=504435#p504435).
Version `ecea4b1a94d50645`, **390 lignes** couvrant 65 profils, deux répétitions et
trois modes CPU. Chaque ligne compte 16 384 passes. Aucun mot erroné signalé.
Les références `HATREF.TXT` et `MMIOREF.TXT` du banc proviennent de l’émulateur [D].

Moyennes en µs par passe sur les deux répétitions, interruptions minimales, quatre lignes
et zéro NOP. Conversion avec la fréquence nominale de 12 288 coups MFP par seconde.

| Profil du banc | 8 MHz | 16 MHz sans cache | 16 MHz avec cache |
|---|---:|---:|---:|
| 61 · Écritures à vide des registres | 7,0234 | 6,5168 | 4,3834 |
| 63 · Mêmes écritures en RAM | 7,0234 | 6,5193 | 5,0068 |
| 10 · Écritures de destination | 18,5470 | 18,0453 | 18,0354 |
| 19 · Lecture-modification-écriture immédiate | 17,5461 | 17,5411 | 17,5362 |

**Résultat de NeoST.** `python3 tools/run_blittime.py` lance le même programme
([étalon](../disks/etalons/blittime/README.txt)) et compare les 390 mesures :

| Régime | Pire écart |
|---|---:|
| Interruptions minimales, trois modes | 0,09 % |
| Sous TOS, 8 MHz | 0,33 % |

L’Hatari d’Anima s’en écarte de 23 % au pire, sur les écritures de registres à 16 MHz avec cache.
Le banc est entièrement en HOG : il ne dit rien des blits partagés avec le CPU.

Commencer par les deux témoins à vide pour isoler le coût des E/S. `32-BLITTIME/mesures.tsv`
donne les comptes matériels et les deux colonnes de comparaison. Les [résultats d’Anima](https://github.com/AnimaInCorpore/STEArcade/blob/efcfad1c022b3e6190c349b5267c1c1c6ca46926/docs/blittime.md#L183-L210)
concordent pour les quatre profils à 16 MHz avec cache.
Les [trois lignes CAL de Darklord](https://github.com/AnimaInCorpore/STEArcade/blob/efcfad1c022b3e6190c349b5267c1c1c6ca46926/tools/test_blittime.py#L8-L13)
donnent **12 272, 12 237 et 12 276** coups MFP pour 200 ticks TOS et 60 VBL chacun,
dans l’[ordre des modes](https://github.com/AnimaInCorpore/STEArcade/blob/efcfad1c022b3e6190c349b5267c1c1c6ca46926/tools/blittime.s#L665-L671)
8 MHz, 16 MHz sans cache et 16 MHz avec cache. `24-Anima/darklord-cal.tsv` conserve
les valeurs hexadécimales et décimales, vérifiées dans le retour original.

Le [retour PULSE](https://github.com/AnimaInCorpore/STEArcade/blob/efcfad1c022b3e6190c349b5267c1c1c6ca46926/docs/megaste-border-timing.md#L401-L432)
classe trois impulsions P01 sur huit comme visuellement corrompues. [F] Séparer la sortie
du Mega STE de la chaîne de conversion vidéo par une acquisition RGB simultanée.

## DSP56001 et SSI

[A] Anima, Falcon030, [DSPPROBE du 2 septembre 2026](https://github.com/AnimaInCorpore/F030MXDRV/blob/2a740695fcd5d96ef241b2602b11f73401adc869/docs/hatari-timing.md#L320-L344).
Le programme mesure huit millions de mots par cas avec l’horloge TOS à 200 Hz.
Après `Dsp_ExecBoot`, BCR vaut `$FFFF` sur cette machine.

| BCR | P interne | P externe | Lecture X externe | Lecture Y externe |
|---|---:|---:|---:|---:|
| `$FFFF` | 2 | 17 | 17 | 17 |
| `$0000` | 2 | 2 | 2 | 2 |

En horloges DSP par mot, les huit coûts concordent avec la sonde directe de NeoST.
Elle impose BCR, exécute 16 instructions par cas et vérifie aussi les alias
`Y:$2000 = P:$2000`, `X:$2000 = P:$6000` et les miroirs X et Y en `$6000`.
Elle contourne le chargeur. Pour tester celui-ci, relever BCR dès la première instruction
après transfert par le port hôte, puis rejouer les longues boucles.

[A] Même Falcon, [RATETEST du 8 septembre](https://github.com/AnimaInCorpore/F030MXDRV/blob/2a740695fcd5d96ef241b2602b11f73401adc869/docs/hatari-timing.md#L393-L426).
Sur dix secondes, les prédiviseurs 3, 1 et 2 donnent **24 585,5**, **49 171,1** et **32 781**
trames SSI/s. Le premier essai sans horloge du 2 septembre reste inexpliqué. Garder les
registres hérités, le nombre de mots et le nombre de trames. Les sources de cette passe
sont conservées à la [révision 2fd5899](https://github.com/AnimaInCorpore/F030MXDRV/tree/2fd5899710c8b5ea7ed3fc524bab896b73857509).

### Port hôte et ST-RAM

[A] rapporté : dans son [compte rendu sur Falcon030](https://github.com/AnimaInCorpore/F030TREX/blob/b236f5cafe485135d138d429da40e426fb84ee17/OPTIMIZATION.md#L5669-L5692),
Sascha Springer donne **7,10 cycles CPU** pour lire un octet du port hôte et
**16,22 cycles** pour une lecture longue RX avec `dspmark`. Le temps d’attente d’un mot
dépend également du nombre de lectures de statut. Le nombre de sondages et la durée de
chaque accès sont donc deux quantités à comparer séparément.

Pour les accès longs en ST-RAM, son [tableau de septembre](https://github.com/AnimaInCorpore/F030TREX/blob/b236f5cafe485135d138d429da40e426fb84ee17/OPTIMIZATION.md#L8530-L8536)
donne 11,44 cycles en lecture et 10,28 en écriture. Son [compte rendu du 23 novembre](https://github.com/AnimaInCorpore/hatari/commit/1fd48884e12bdf7b3895731b39f99ef4a66ee84d)
donne 11,60 et 10,44. `30-Anima/dspmark.tsv` conserve les deux séries. L’adresse de
chargement, les caches et le mode vidéo restent à confirmer avant d’en tirer une tolérance.

## Niveaux fixes du YM2149 (tables de Paulo Simoes)

[A] Paulo Simoes (ljbk), 1040 STF de 1986, TOS 1.0 UK, entrée ligne d’un PC.
[Tables initiales](https://www.atari-forum.com/viewtopic.php?p=182287#p182287),
[protocole et WAV](https://www.atari-forum.com/viewtopic.php?p=190278#p190278),
[expansion par Hippy Dave](https://www.atari-forum.com/viewtopic.php?p=190388#p190388)
et [rectificatif](https://www.atari-forum.com/viewtopic.php?p=190394#p190394).
Chaque niveau alterne avec le triplet nul. Les deux fichiers contiennent chacun 816 mots
non signés de 16 bits, gros-boutistes. Parcourir A de 15 à 0, B de A à 0, C de B à 0.
Retrouver une permutation en triant les trois volumes par ordre décroissant.

| Table | Bits 2 à 0 de R7 | Maximum brut |
|---|---|---:|
| ST Replay | 111 | 65 119 |
| Quartet | 000 | 46 602 |

Les deux expansions redonnent les en-têtes de `psgtables2.zip`. Les 4 096 valeurs de ST Replay
coïncident avec `src/core/ym2149_fixed_vol.h` et la sonde de NeoST, R7 forcé à 63 pour isoler
les sorties continues, `round(65119 × tapRaw(1))`. Cette comparaison contrôle les valeurs et leur
adressage. Elle ne juge ni Quartet en fonctionnement, ni l’enveloppe, ni le filtrage analogique.
`14-YM2149/mesures-ym.tsv` conserve les deux colonnes originales décodées.

[A] CRC32 des 4 096 triplets de ST Replay, mots en grand-boutiste dans l’ordre C, B, A (A varie le plus vite), après expansion
des 816 mots par permutation des voies et via le mélangeur de NeoST : `4b1c5ae4`. `python3 tools/check_st_ym_measurements.py`
compare l’expansion à `src/core/ym2149_fixed_vol.h` et affiche ce CRC ; `neost-selftest` l’exige de la sortie du mélangeur
(`tests/selftest_logic.cpp`, « YM ST Replay »).

## Signaux du YM2149 sur STFM et STE

[A] [Steven Tattersall, Sync-Square, 14 juillet 2021](https://clarets.org/steve/projects/2021_ym2149_sync_square.html)
a enregistré la voie A sur STFM et STE. `29-SyncSquare/` contient son programme,
le source `sound.s` (lignes 46 à 81), les trois illustrations et les 14 prises originales
en PCM mono à 44 100 Hz. La boucle écrit 2, attend un NOP puis écrit la période choisie.

Dans la fenêtre de 4 à 4,5 s, le comptage des inversions de signe au seuil décrit dans
`methode.txt` donne **194 sur STFM et 252 sur STE** pour `$F1`, **420 et 500** pour `$F2`,
**517 sur les deux** pour `$F4`. Ces trois paires restent identiques aux trois seuils
testés. `$F0` dépend fortement du seuil. `fronts.tsv` conserve les décomptes par prise.
[F] Comparer les durées des demi-périodes en balayant la phase des horloges. Le signal
analogique seul ne permet pas de dater les écritures du CPU.

### Contrôles de NeoST sur les prises du YM

Exécuter `python3 tools/check_st_ym_measurements.py --replay` avec les archives locales.
Sans cette option, seuls les témoins et la table sont contrôlés. Le rejeu pilote le programme
original au clavier, contrôle les périodes imprimées et analyse la voie gauche à 48 kHz.
Les résultats du rejeu sont des comparaisons, sans verdict automatique sur le signal analogique.

- Niveaux fixes : [tables de Paulo Simoes](#niveaux-fixes-du-ym2149-tables-de-paulo-simoes), contrôlées par le même script.
- ST, grille interne à un pas pour 32 cycles du bus. Le reste de la division traverse la VBL. [B] Yamaha, YM2149, septembre 1992, § 5 p. 3 et § (1) p. 5 (`a4b946bf525fc1a7c6dec9e7662ce2342d3a3c627f980c7c3b1a396df7e91d20`) : SEL au repos haut, f = fMaster / (16 × TP), soit huit horloges par pas de demi-période ; horloge de 2 MHz, le quart du bus, [d’après le manuel Mega](#horloge-du-ym-quartz-du-mega-2-et-sc1224-daprès-les-manuels-atari), fig. 16, p. PDF 31.
- STE, grille à SCLK/32 indépendante du bus. [B] C300780-001 rév. A, 3 octobre 1989, f. 2–3 (`408a1394282157945447ede283a78b96050a256316e296e98b583a75fc1fed05`), et YM2149, septembre 1992, p. 5 (`a4b946bf525fc1a7c6dec9e7662ce2342d3a3c627f980c7c3b1a396df7e91d20`). Le schéma donne le chemin d’horloge. Le calcul utilise la fréquence nominale de NeoST.

Inversions par demi-seconde au seuil de 50 % du 95ᵉ percentile des amplitudes absolues.
Pour NeoST, trois fenêtres consécutives à partir de 0,25 s après la commande.

| Machine et période | Prise [A] | NeoST |
|---|---:|---|
| STFM / ST `$F1` | 194 | 194, 194, 194 |
| STFM / ST `$F2` | 420 | 420, 420, 420 |
| STE `$F1` | 252 | 250, 251, 250 |
| STE `$F2` | 500 | 504, 503, 503 |

### Séparer cadence et forme des impulsions

À `$F0`, une impulsion brève suivie d’un long plateau peut franchir le seuil positif
sans franchir le seuil négatif. Le décompte des inversions reste utile pour comparer
les formes. Au seuil médian, le ST émulé donne zéro contre 811 dans la prise.
Le STE, U507 modélisé, donne 11, 11 et 307 contre 959.

Pour contrôler la **cadence**, le script calcule aussi la variation absolue sur
100 µs (arrondis à l’échantillon le plus proche). Il relève les variations
dépassant ou égalant 10, 15 ou 20 % du 99ᵉ percentile, puis ignore celles des
0,5 ms suivantes pour compter les deux flancs ensemble. Cette durée est inférieure
aux 0,97 ms de la boucle et supérieure à la largeur de l’impulsion courte.
[A] Les prises STFM et STE de Tattersall donnent chacune **517 impulsions**
aux trois seuils. NeoST obtient aussi 517 dans chacune des trois fenêtres sur
les deux modèles. Cela valide le nombre d’impulsions dans ces fenêtres. Leur
amplitude, leur polarité et leur largeur restent à vérifier à l’oscilloscope.

### Intervalles doubles du STE

[A] Dans `ste_f2.wav`, au seuil de 50 %, 17 intervalles entre inversions dépassent
1,5 ms. Du début du premier au début du dernier, on compte 489 intervalles,
dont 16 doubles, soit 505 tours de boucle si chaque intervalle long dure deux tours.
Le rejeu STE en donne 13 à 14 par demi-seconde, ce qui explique les inversions
supplémentaires. Le script imprime ces nombres et la distance en tours.

[F] Hypothèse essayée et écartée : un rapport SCLK/bus de `(242 + 32/505) / 242,375`, environ 8 010 934 Hz à bus nominal
(la boucle de 1 939 unités de quatre cycles vaut 242,375 pas, et deux pas de dérive feraient un intervalle double). Il donne 501, 500
et 501 inversions à `$F2`, mais 255 aux trois fenêtres à `$F1` contre 252 mesurées : NeoST conserve la fréquence nominale.
Il faut relever simultanément SCLK, CLK2, le bus et la sortie A sur le même STE, y compris au démarrage, pour séparer
la phase du diviseur, la fréquence des quartz et l’instant de prise en compte des écritures.

## Microwire du STE (LMC1992)

[B] Addendum Atari du 25 mai 1989, p. 26–27
(`STE_Developer_Addendum_1989.pdf`, SHA-256 `e7797ba85823faf068e1594878b9ccb064a6cf946117d27686b8c7f16d1de40e`),
et National Semiconductor, LMC1992 TL/H/10789, décembre 1994, p. 9–10
(SHA-256 `624a6635a803afa6b3e91e97e2749f2e3a0a62e94aa4a697c877d8475f5dac6c`).

1. Les deux premiers bits sélectionnés portent l’adresse 10. Les neuf derniers portent la donnée.
2. Chaque champ est contigu. Les 21 placements possibles dans 16 bits sont testés, y compris les espaces entre champs.
3. Un mot long ne produit qu’une commande. Le test reprend aussi un transfert sauvegardé entre les champs.
4. Le masque `$C1FF` et la donnée `$8000` donnent `$400`. Le code 0 ouvre l’entrée du YM sur le mélangeur du STE (table I et schéma f. 5). Le DMA reste connecté. Voir [la trace de Pacemaker](STEEM_DIVERGENCES.md#écarté).

Contrôles de `tests/dmasound_microwire_timing_logic.cpp`, dans `neost-selftest`.

## Quatre premiers mots en ROM et frontière $800

[B] Atari, *ST Engineering Hardware Specification*, 7 janvier 1986,
§ 8 p. 25 (PDF 27, SHA-256 `93b1670a4fedd0e8b664a8ab276ea95a229adf95207bc0b5f16e4eb9f10e8efe`),
*520/1040ST Field Service Manual* C026118-002 rév. B, janvier 1987, PDF 13
(`2bb10c3c2d0080dfc21d7cab0c5cfd3ad0411793ab533ea715b8f500a66c1da3`),
*STE Field Service Manual* rév. A § 2.6 p. 7 (archive `56336134c6714785a7a14de8d3cfd96466d28322bb58b29b77fa1ad34a0cf68d`).

1. Les quatre premiers mots restent en ROM. Une lecture longue à `$6` combine le dernier mot ROM et le premier mot RAM.
2. Sur ST, écrire dans ces quatre mots provoque une erreur de bus même en superviseur. Pour cette limite, la carte mémoire explicite du § 8 prime sur le test de RAM p. 5 qui commence à zéro.
3. Le banc vérifie aussi la frontière utilisateur à `$800` et la protection des E/S. Ces tests CPU ne déterminent pas le décodage des cycles DMA.

## Écriture en RAM pendant la ligne

[A] [ljbk, 1040 STF, 13 août 2013](https://www.atari-forum.com/viewtopic.php?p=236067#p236067), `02-Hardscroll/p236067/mmuupd0.zip`
(SHA-256 `457e4483b93d461d91d5014f6f1e8244a0e975876b37e2fcc009482d8d94be04`). Le programme rend gris les 16 derniers pixels de la ligne 1, puis réécrit leur mot. Au cycle 384 il est trop
tard, ils restent gris ; au cycle 380 ils changent. La couleur 0 écrite au cycle 416 change au pixel 333. Hatari et Steem
échouaient tous deux à ce test, selon ljbk.

`Shifter::noteRamWrite` garde l'ancienne valeur d'un mot déjà lu. Le banc `tools/check_ljbk_mmuupd.py` rejoue les deux
dates dans les quatre états de réveil : huit cas sur huit. Le programme reste local. Les deux dates bornent la limite à un accès près ;
la valeur retenue dans cet intervalle vient du RTL ([D-RTL] GSTMCU @ 4a6db7cc).

## Lignes de 0 et 162 octets, STOP et états de réveil

[A] rapporté, fil [t=9527](https://www.atari-forum.com/viewtopic.php?t=9527), octobre à décembre 2006. ljbk publie des
programmes qui refont la même bascule 50/60 Hz sur 199 lignes : l'image est fixe si la GLUE la prend, sinon elle clignote.
Il les essaie sur son STF dans deux états de réveil, MiggyMog sur un STE (TOS 1.62, 4 Mo, carte rév. 3.1).

| Essai | STF état 1 (WS3) | STF état 2 (WS2) | STE |
|---|---|---|---|
| 44 programmes `HSTExxyy`, 162 octets | 1 juste | 5 justes | `4731`, `4733`, `4735`, `4739` |
| `HSTE4727` / `HSTE4729` | non / prévu oui | oui / non | oui / oui |
| `0STE43yy`, 0 octet | — | — | à partir de `4327` |
| `GLBnnn_x`, bord gauche après STOP | `372_1` à `372_3` | `372_2`, `372_3`, `376_1` à `376_3` | `368_2`, `368_3` |

`python3 tools/check_ljbk_lines.py` rejoue tout : 90 verdicts sur 90, dont trois déduits par ljbk, y compris les comptes de 1 et 5. En 2006, ljbk ne numérote
que deux états. Leur correspondance avec WS3 et WS2 est déduite des résultats : WS1 et WS4 n'en donnent pas l'ensemble.
Pour ces programmes, WS1 et WS4 restent sans relevé.

ljbk n'avait pas pu essayer `4729` dans l'état 1, et son « non » de `4727` y est déduit. Sur STE, le rendu ne montre
pas les lignes tordues que MiggyMog décrit en haut de l'écran : elles viennent du moniteur.

[A] rapporté, ljbk, son ST, 10 décembre 2006 (`06-GLUE-overscan/t9527.txt`). Le même fil donne la [gigue d'une HBL après STOP](https://www.atari-forum.com/viewtopic.php?p=80624#p80624) sur STF : 8, 0, 4, 0, 4
cycles d'une trame à l'autre, identique dans les deux états.

`FULLTEST` de Leonard (p74464) donne dans NeoST les chiffres des machines : 180 et 178 octets sur son STE, 0 et 0 sur le
STF d'ijor (p74453). Lu à l'écran, hors du banc. [A] rapporté pour les chiffres des machines : Leonard, son STE, 31 août 2006 (p74368), et ijor, son ST,
« REAL=000 » aux deux essais, 3 septembre 2006 (`06-GLUE-overscan/t9527.txt`).

### État de réveil à la mise sous tension

NeoST démarre en WS3 par défaut, comme Hatari. Le modèle des quatre états est confirmé par le détecteur de Troed
(`tools/run_wsdetect.py`, 162, 54, 206, 204 octets, et 180 sur STE). Le choix de WS3 comme défaut a une première source,
faible : Troed, sur un STFM, « Cold: WS3 — possible to get into WS2 quite easily with a short power off/on. WS4 very
seldom. WS1 almost never. Warm: WS1 » ([p254222](https://www.atari-forum.com/viewtopic.php?p=254222#p254222),
24 avril 2014, relu par web.archive.org) — une machine, de mémoire, sans comptage. Une seconde va contre lui : le 1040 STF
rév. C de ljbk démarre en WS2 « more than 90% of the times »
([p235023](https://www.atari-forum.com/viewtopic.php?p=235023#p235023), 2013), et WS3 y est rare
([p235571](https://www.atari-forum.com/viewtopic.php?p=235571#p235571)). Ce qui trancherait : une statistique de relevés
de tiers, ou un tirage au reset en option ([TODO](../TODO.md), « Wakestate WS3 par défaut »).

### La ligne de 14 octets et le classeur de 2013

[A] rapporté, fil [t=24855](https://www.atari-forum.com/viewtopic.php?t=24855). ljbk y publie toutes les bascules de son
1040 STF rév. C (p235815) et `SYNCLIN0`, qui affiche la longueur de chaque ligne et relit le compteur vidéo (p235779).
Le banc le rejoue dans les quatre états : 21 lignes de 0 à 230 octets, 84 longueurs justes.

Parmi elles, la ligne de 14 octets. Haute résolution posée comme pour ouvrir la bordure gauche, puis basse résolution rendue entre 34 et 56
dans les dates du classeur (32 à 54 dans celles de NeoST, `src/core/VideoGlue.cpp`) : la ligne fait 14 octets et sort noire. Le source
d'Hatari @ `f0736b24` ne prévoit pas le cas. Le STF de troed, en WS3, affiche 31854 octets lus dans la trame, soit 31840 + 14 (photo, p235953).

Le modèle GSTMCU en donne la cause ([D] `gstmcu.v:803 @ 4a6db7cc`) : la haute résolution décode un HSYNC de plus vers le cycle 28.
Il coupe DE à 32. Ce HSYNC mal placé expliquerait les couleurs perdues chez troed et l'image décalée sur le téléviseur de ljbk
[F] ; un relevé de HSYNC sur un vrai ST le dirait. Sur STE, la ligne de 14 octets n'a que le modèle pour source [D].

Dans le modèle, un retour en basse résolution à 56 ou après redessine la ligne suivante ; NeoST ne le porte pas
([TODO](../TODO.md), « Ligne de 14 octets, restes »). ljbk note seulement qu'il ne faut pas être en haute résolution à cette date.

### HSYNC manqué

[A] rapporté, ljbk, STF, 5 novembre 2006 ([p77987](https://www.atari-forum.com/viewtopic.php?p=77987#p77987)) : la bascule
d'Enchanted Land, haute résolution puis 50 Hz au pixel 381 de son échelle, vers le cycle 464. Il trouve le même résultat dans ses
deux états de réveil. Comparé au modèle GSTMCU ([D] `gstmcu.v @ 4a6db7cc`, impulsion de 448 à 464) et à NeoST :

| Cas | ljbk | Modèle | NeoST |
| --- | --- | --- | --- |
| Droite fermée, une bascule | ligne suivante vide, 0 octet | 0 | 0 |
| Droite fermée, bascule répétée | vide, normale (160), vide | vide, normale (160), vide | vide, normale (160), vide |
| Droite ouverte, une bascule | 204, puis 256 en noir | 460 d'un seul tenant (204 + 256) | 460 |
| Droite ouverte, bascule répétée : troisième ligne | visible, 212 octets | visible, 160 | visible, 160 |

Les trois premiers cas sont codés, le dernier garde l'écart ([TODO](../TODO.md), « HSYNC manqué, restes »). Sur la bascule simple, le relevé et le modèle s'accordent ; ils ne
divergent que sur la dernière ligne du tableau, où ljbk garde DE ouvert depuis le cycle 464 de la ligne d'avant. Avec un retour en basse résolution à 468 ou après, le modèle change :
244 octets si la droite est ouverte, et des lignes vides à chaque répétition.

**Fenêtre de retour sur STF** ([A] rapporté, ljbk, 30 septembre 2006, [p75800](https://www.atari-forum.com/viewtopic.php?p=75800#p75800)) :
pose au pixel 381 au plus tard, retour au pixel 385 au plus tôt ; deux couples de bascules y arrivent sans `nop`, trois avec un, quatre avec deux.
Avec 293 au cycle 376, cela fait une pose jusqu'à 464 et des retours de 468 à 480, tous à 256 octets : le compte tombe juste. Le modèle du STE
n'accepte que 463 à 467. NeoST prend donc une fenêtre par machine. Aucun relevé sur STE. ljbk cherchait la bascule d'Enchanted Land, et le jeu
la fait bien dans NeoST : trois lignes de 228 octets en 6 000 trames depuis le démarrage.

### CS et LOAD du Shifter sur un vrai ST

[A] ijor, analyseur logique sur un ST, 24 août 2016 ([p300174](https://www.atari-forum.com/viewtopic.php?p=300174#p300174),
`12-MMU/p300174/WrShifter-Cs.png`, SHA-256 `9893522c92054635ce3b684473c3181126dcd1b8f578ec6c0755ed87eb507b9d`), écriture du CPU dans le Shifter. Fronts relus sur
l'image, à 1 ns par pixel environ, contre le modèle du STE ([D] `gstmcu` et `gstshifter @ 4a6db7cc`, CS relevé sur douze écritures, l'encre sur onze) :

| Depuis la montée de LOAD | Vrai ST | Modèle du STE |
| --- | --- | --- |
| Chute de CS | 90 ns, 2,9 périodes de 32 MHz | 3 |
| Montée de CS | 218 ns, 7,0 périodes | 7 |
| La résolution change dans le Shifter | non visible aux broches | 9 |
| La palette change dans le Shifter | non visible aux broches | 4 |

- **Aux broches, ST et STE sont à la même date.** CS et LOAD sortent tous deux de la MMU, donc l'état de réveil n'y change rien. Le
  circuit relevé par ijor le confirme : CS remonte sur le 16 MHz, sans attendre le CPU
  ([p300037](https://www.atari-forum.com/viewtopic.php?p=300037#p300037), `Mmu-Cmpcs.jpg`, SHA-256 `423cae700afa631afc0c241a502b452b7125e9e279abba7cb29dbbbece6d1f6c`).
- **La palette est un verrou transparent** ([D-schéma] ijor, [p378737](https://www.atari-forum.com/viewtopic.php?p=378737#p378737)) :
  la couleur passe dès la chute de CS, cinq périodes avant une résolution écrite au même créneau.
- **Le retard propre au STF reste [F].** NeoST date la résolution 2 périodes (62,5 ns) plus tard que sur le STE, soit 11 après LOAD. Ce choix vient
  de démos filmées sur de vrais ST. Il faudrait donc 4 périodes (125 ns) dans la puce. Or ijor y compte une dizaine de portes
  ([p299888](https://www.atari-forum.com/viewtopic.php?p=299888#p299888)), et la fiche Ricoh 5GH donne 1,5 ns par porte
  ([B] n° 86-01, 1er janvier 1986, p. 3-73, SHA-256 `87ab9a3341ff14a56fa0b8d6dbeb121658fc90020b7b672ddae98c439f9ef1b9`), soit une demi-période. Les deux ne s'accordent pas. Un relevé de
  broches ne suffira pas à trancher : il faut les pixels d'un STF après une bascule datée.
- **DE → LOAD** : 3 à 6 cycles selon l'état de réveil, d'après Steven Seagal sur les tracés de Dio
  (cité en [p336050](https://www.atari-forum.com/viewtopic.php?p=336050#p336050)). [E] Le message cité (`11-Shifter/t29658.txt`) donne « 3-6 cycles, or 12-24 32mhz
  ticks » sans nommer de relevé, et ijor y conteste cette précision. Ce qui trancherait : DE et LOAD sur un analyseur, dans les quatre états.

### Archives et empreintes des programmes de ljbk

Pièces des fils t=9527 et t=24855. Les programmes restent locaux, `06-GLUE-overscan/` et `02-Hardscroll/`. Les `GLB` attendent l'arrêt du moteur du lecteur et ne partent pas
sous EmuTOS : il leur faut les TOS 1.62 et 1.04 UK.

| Archive | SHA-256 |
|---|---|
| `p75784/HARD162E.zip` | `e3f128bca3e8a522418c2be4fd2ab67392f16f1f6235856866b78ba98daec6d6` |
| `p76062/H162_STE.zip` | `0671600577d2d2dca8de1b73e6294d391517826db7facb868125b248149cdb67` |
| `p76101/HSTELAST.zip` | `04cdf199ae174e555d8e674675d4b57e2e3385a2b233da3d36baacb449bfac10` |
| `p76123/LINE0STE.zip` | `1cf76062a7a18e8c501c7e95942132f7a54407454cae65d2617553c7cdab7c8d` |
| `p79151/GL_LB.zip` | `768aacb231fcf249cc484121afe0f436d49832e0f02f52fa48e6fcd1993af8d2` |
| `p74464/FULLTEST.zip` | `ee2c6b7f814899c0712ffc555e4928fa49e7e0edc5cf93819087b9e91ec69a91` |
| `p235779/synclin0.zip` | `2391864c364c0825d0e18a47a47611ade88f8a5455032145a0128120d4da979b` |
| `p235815/1040STF_REVC_PAL_sync_switches.xls` | `c5ef9c27737713e88315f7381347092929b057d81abd036cf9ae0b9c810a5808` |
| `p235953/DSC_0256.jpg` | `e8cda7074e4ac0769951c866476cf52b1f4026dbc4dca6afcc0e8a9a26f19750` |

## Attente du MFP sur STFM

[A] Dio, STFM, 30 juillet 2014, `21-68000/p255994/tracegen_write_1.png` et `tracegen_read_1.png`, fronts relus sur l'image.

| Accès | /AS bas | /AS à /AS |
| --- | ---: | ---: |
| Ordinaire | 2,5 horloges | 4,0 |
| MFP, écriture | 5,45 | 7,0 |
| MFP, lecture | 5,48 | 7,0 |
| RAM, juste après le MFP | | 5,0 |

L'attente est donc de trois cycles, plus un de réalignement en RAM. Le MFP répond au rythme de son horloge à 4 MHz : un accès parti un
cycle à côté en attend quatre ([B] déduit de SGS-Thomson, MK68901, décembre 1988, caractéristiques 4 et 5 p. 21, note 3 p. 22, fig. 21-22 p. 24, `extern/datasheets/MK68901.pdf`,
SHA-256 `8a032fa12da2d0e15fb9f4ca8747d96fffb3d07321d55099464f8a00086a8c9b` ; une boucle ne peut pas durer un nombre impair de cycles).
`tests/mfp_wait_logic.cpp` vérifie 12 cycles depuis la RAM, 11 puis 12 depuis la ROM. Réserves : une seule machine, une occurrence de chaque sens, départ toujours aligné. Le STE reste [F].

## Tracé du WD1772 et tables ST STE Scanlines

- [D] [Reconstruction du WD1772 d’Olivier Galibert](https://og.kervella.org/wd1772/),
  `wd1772-layers.svg`, calques à partir de la ligne 64, SHA-256
  `3ed0e18480a6cf1a63f12e457b5089ef1a668db75c67b9b00d384d6cfe2cf2bd`.
  Les deux scans du silicium font 14 000 × 11 750 pixels. `28-WD1772/WD1772-local.svg`
  relie les calques aux scans locaux. Le [schéma assemblé par x_angel](https://www.atari.org.pl/forum/viewtopic.php?pid=326395#p326395)
  se trouve dans `WD1772_PNG.zip`. La révision exacte du composant et le comportement de la
  commande `$D8` sur un contrôleur réel restent à confirmer.
- [E] [ST STE Scanlines](https://temlib.org/AtariForumWiki/index.php/ST_STE_Scanlines),
  révision 17414, 16 janvier 2020. L’article de Troed et des contributeurs du wiki et ses
  six tables sont dans `31-Scanlines/`. Distinguer les hypothèses du modèle des signaux
  observés. Les traces originales entre les circuits manquent encore.

## Polarité de GPIP3

[A] [czietz sur Mega STE C302183-001](https://www.atari-forum.com/viewtopic.php?p=506923#p506923)
et [neanderthal sur deux STE](https://www.atari-forum.com/viewtopic.php?p=507017#p507017)
observent l’inversion avec le BLITTER intégré au GSTMCU. Le témoin à blitter externe
suit BUSY. [B] Atari, *BLiTTER Manual*, 17 juin 1987, § 4.6 p. 14 (PDF 16), « The interrupt line is a duplicate of this bit »,
SHA-256 `0658761c265e2b2102945f99861393265cacaf6acf635cb42bd93460d617d436`. Aucun de ces résultats ne concerne
le Falcon, dont la ligne I3 est reliée au port DSP.

Le [programme de Darren Birks](https://www.atari-forum.com/viewtopic.php?p=506829#p506829)
lit 200 fois GPIP3 au repos, puis entre les tranches d’un blit partagé de 40 × 100 mots,
puis 200 fois après. Le test de BUSY précède la lecture de GPIP3. La dernière lecture peut
donc tomber après la fin du transfert. Le verdict retient la majorité stricte pendant le blit
(`BLITBUG.S`, lignes 83–104 et 117–167). Archive locale `05-BLITTST-BLITBUG/p506829/BLITBUG.zip`,
SHA-256 `45716f7b9c863a4fe08b91fe666c3f9e1b0ff70e3949899a3d685f3ed313ffeb`.

Lectures hautes dans NeoST avec EmuTOS 256 UK et 4 Mo, par `python3 tools/check_blitbug.py`.
Les nombres sont ceux de l’émulateur. Le verdict de polarité se compare aux relevés des cartes.

| Machine | Blitter | Avant | Pendant | Après |
|---|---|---:|---:|---:|
| STE | externe | 0/200 | 304/304 | 0/200 |
| STE | intégré | 200/200 | 1/282 | 200/200 |
| Mega STE | externe | 0/200 | 338/338 | 0/200 |
| Mega STE | intégré | 200/200 | 0/313 | 200/200 |

`NEOST_C302183=1` sélectionne la polarité intégrée sur STE et Mega STE. Le défaut
reste la carte à blitter externe. Conserver le même réglage à la reprise d'un état,
qui mémorise BUSY. [B] Motorola, MC68901, janvier 1984, § 4.2.2 p. 4-1, AER (`extern/datasheets/MC68901_Jan84.pdf`,
SHA-256 `5441a092562cc5b55bb167298030647622132e0061c0be8d976e25fb60ba959c`). La fin de copie correspond au front
montant sur la carte intégrée et au front descendant sur la carte externe.
`tests/mfp_gpip_lines_logic.cpp` vérifie les deux choix de front et la reprise.
[F] Le décalage entre la dernière écriture et le front physique reste à relever sur les deux cartes.

## BLITTER du STE et du Mega STE, 63 accès sur 65 cycles

[A] [Cyprian](https://www.atari-forum.com/viewtopic.php?p=402257#p402257)
compte 63 accès de données sur 65 cycles de bus sur STE et 63 sur 66 sur Mega STE dans ses
essais. L’explication proposée par [ijor](https://www.atari-forum.com/viewtopic.php?p=402066#p402066) et les
essais à faire sont au [TODO](../TODO.md), « Tranche du blitter après une fin de tranche du processeur », avec la consigne
sur les résultats de BLITTST.

## Gigue du MFP avec le joystick

[A] [chrhe sur STE](https://www.atari-forum.com/viewtopic.php?p=496638#p496638)
observe une gigue avec le joystick et une séparation par Timer B à la ligne 184. Le relevé à faire est au
[TODO](../TODO.md), « Gigue du MFP avec le joystick ». [Détails STF de Nicolas Pomarède](https://www.atari-forum.com/viewtopic.php?p=292415#p292415)
et [discussion du masquage](https://www.atari-forum.com/viewtopic.php?p=329205#p329205).
[Shifter Inside](https://codeberg.org/zerkman/shifter_inside/src/commit/583f38ec257328914a8a85245fbb9323d904137f/shin.s#L103)
fournit une séquence de contrôle avec attente sur TBDR, arrêt, HBL, puis écritures 42, 8 et 4
sur TBDR, TBCR et TBDR. `17-MFP-IKBD/H6301.S2` est un programme utilisateur de Stéphane Catala.

## Longueurs de ligne de DrCoolZic et test haute résolution de Troed

[E] DrCoolZic, [Overscan Techniques v1.0](https://www.atari-forum.com/viewtopic.php?p=76804#p76804),
octobre 2006, p. 20–21, SHA-256 `1f6a60651dc645fcad3a247c75722d3fc73bc540389dff64d5d8fa6efe9af9ea`.
Les six longueurs de ligne 230, 186, 204, 80, 54 et 0 octet fournissent des cas de test.
Le listing traduit est annoncé sans essai. Les deux essais à faire sont au [TODO](../TODO.md) : « Longueurs de ligne de
DrCoolZic par état au démarrage », et « Test haute résolution avancé de quatre cycles » pour l’avance proposée par
[Troed](https://www.atari-forum.com/viewtopic.php?p=239022#p239022).

## Débit ST-RAM du TT sous NemBench

[A] [Cyprian sur TT](https://www.atari-forum.com/viewtopic.php?p=256334#p256334)
publie 7,867 MByte/s en ST-RAM dans les deux modes 320 × 200 à 16 couleurs et 320 × 480
à 256 couleurs. Le banc du projet emploie NemBench 2.1, l’archive de Douglas Little la 2.2. La comparaison des modes est
au [TODO](../TODO.md), « Écart CoreMark du TT en ST-RAM ».

## Rejouer les contrôles

Bancs versionnés, à lancer depuis la racine d’un arbre construit. Ceux qui rejouent un programme du forum
le cherchent dans `extern/datasheets/atari-forum/`, hors Git.

| Mesure | Commande |
|---|---|
| [Tables de Dio](#résultats-de-neost-sur-les-tables-de-dio), [attente du MFP](#attente-du-mfp-sur-stfm), fronts de [GPIP3](#polarité-de-gpip3) | `./build/neost-selftest` (`tests/dio_ste_logic.cpp`, `mfp_wait_logic.cpp`, `mfp_gpip_lines_logic.cpp`) |
| [BLITTIME sur Mega STE](#blittime-sur-mega-ste) | `python3 tools/run_blittime.py` |
| [Niveaux](#niveaux-fixes-du-ym2149-tables-de-paulo-simoes) et [signaux](#signaux-du-ym2149-sur-stfm-et-ste) du YM | `python3 tools/check_st_ym_measurements.py --replay` |
| [Écriture en RAM pendant la ligne](#écriture-en-ram-pendant-la-ligne) | `python3 tools/check_ljbk_mmuupd.py` |
| [Lignes truquées de ljbk](#lignes-de-0-et-162-octets-stop-et-états-de-réveil) | `python3 tools/check_ljbk_lines.py` |
| [Polarité de GPIP3](#polarité-de-gpip3) | `python3 tools/check_blitbug.py` |

Les sondes locales (niveaux du YM, DSP, indice HWTST) demandent en plus le dossier hors Git : depuis la racine d’un arbre
construit avec le cœur statique, le headless, EmuTOS 256 français, un compilateur C++17 et les binutils `m68k-elf`
disponibles, lancer les commandes suivantes.

```sh
sh extern/datasheets/atari-forum/19-Controles/verifier.sh
(cd extern/datasheets/atari-forum/18-Bancs/terrain && shasum -a 256 -c SHA256.txt)
```

Le pilote compile uniquement la sonde locale et la cartouche de mesure. Il compare les sorties
à `niveaux.tsv`, `dsp.log` et `resultats.tsv`. Les modes 0, 2 et 3 désignent les valeurs de
`$FF8E21`, vidéo 2 et 0 celles de `$FF820A`. Deux VBL d’amorce précèdent les douze mesurées.
Le rejeu concordant partait de l’arbre `7735ed85f` avec modifications locales, donc non reconstructible à l’identique ;
SHA-256 de ses trois pièces : `libneost_core.a` `ec3fb88c7f10ed5559ac4b50e12649b7134cce378ad52a0e47ef136f91793111`,
`neost-headless` `ebeb53b96e7861293154ef6b5315df56fcb6f330053d11174f89dd4223928c85`,
`etos256fr.img` `8a4c114ec850821260ac10d36fa9f62c7937053f8ebad84bc605cde229f3c3f5`.

Pour les mesures physiques, voir le [protocole STE et Falcon](HARDWARE_SOURCES.md#dossier-de-mesure-falcon-et-ste).
Les CSV du kit sont vierges. Les archives de `16-Sondes` réunissent des extraits de dépôts
documentés par `provenance-git.tsv`, avec les objets Git, les SHA-256 et les liens par fichier.
