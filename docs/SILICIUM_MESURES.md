# Mesures sur le bus et diagnostics Atari

Catalogue de relevés sur machine et de sources Atari, avec leur grade et leur empreinte ; ce que
NeoST en fait est dans [IMPLEMENTED](IMPLEMENTED.md), ce qui reste à mesurer dans le [TODO](../TODO.md).
Ouvrir pour : le test d’accès simultanés du Sparrow, le port hôte du DSP et la GAL U68 du Falcon,
le diagnostic de production 1.21 (tables VIDEL, bouclage du SCC), le préchargement DMA/ACSI,
les relevés Exxos du DMA et du blitter du ST (BLITTST), les accès sans acquittement du Mega ST4,
le DTACK du GLUE du ST et les bulletins de révisions des puces.

Collecte du 27 décembre 2026. Les pièces restent en local dans `extern/datasheets/silicium/`,
hors Git, sauf celles des deux sections reprises des relevés Exxos, qui indiquent leur dossier. Ouvrir `index.html` ou consulter `inventaire.tsv` pour retrouver le fichier, son
origine, le membre du ZIP et les SHA-256 complets. Les 161 fichiers ont 150 contenus
distincts. Les deux arborescences AHDI et CHNLTST partagent dix fichiers et le
diagnostic a deux sources identiques sous des noms différents. Les empreintes abrégées ci-dessous
désignent le fichier cité ou, pour les lots de sources, son archive d’origine.
Les [pièces Atari-Forum](ATARI_FORUM_MESURES.md) restent dans leur propre collection.

## Accès simultanés sur Sparrow

**Attention, le test SCSI d’origine détruit les 254 derniers secteurs du disque.**
Seuls les textes et sources de `CHNLTST` sont conservés. Aucun lancement. Pour un essai
ultérieur, utiliser une image vierge jetable et isoler tous les autres disques.

[B] Atari, [archive des sources, entrée « Atari Source code »](https://docs.dev-docs.org/htm/search.php?find=AHDI),
SHA-256 `7d43cf5486bf…`, répertoire `02-DMA/Atari/CHNLTST/`. La notice texte
`CHNLTST.DOC`, lignes 5–56, prescrit un Sparrow à 16 MHz, tous les tests actifs au
démarrage. Le source `CHNLTST.S` remonte au 9 avril 1992. Le test combine son DMA,
SCSI, BLiTTER et remise en rotation d’un disque IDE.

| Point de contrôle | Ce que fait le programme | Source du même lot |
|---|---|---|
| Adresses SCSI | Lit la capacité de l’unité 0, calcule dernier bloc + 1 − 254, puis écrit le motif | `DEFS.H` 21, `CHNLTST.S` 19, 202–225 |
| DMA SCSI en réception | Démarre le DMA, appelle le test BLiTTER si activé, peut relancer l’IDE, puis attend l’interruption | `SPSCTST.S` 145–173. La branche qui saute le BLiTTER saute aussi la relance IDE à cet endroit |
| DMA SCSI en émission | Démarre le DMA puis teste le BLiTTER avant l’attente de l’interruption | `SPSCTST.S` 278–300 |
| BLiTTER | Deux répétitions des octets 00 à FF, incréments X de 2, HOP/OP 2/3, 256 mots sur une ligne, BUSY à $80, relances par TAS | `CHNLTST.S` 119–126, 487–508 |
| Vérification | Jusqu’à 128 comparaisons longues, soit 512 octets. Le commentaire de la ligne 512 indique à tort 128 octets | `CHNLTST.S` 510–517 |
| Audio | Deux zones de $2000 octets, boucle à deux canaux ou connecteur de bouclage à dix canaux | `CHNLTST.DOC` 8–16 et `CHNLTST.S` 409, 427 |

Le code confirme que le test lance le BLiTTER avant de consulter l’interruption.
[F] Le moment où celle-ci arrive et l’arbitrage effectif se trancheraient en relevant
l’ordre du démarrage SCSI, de BUSY, des relances et de l’IRQ sur un Falcon de série :
le Sparrow était un prototype, ses délais ne sont pas un étalon.

## Port hôte du Falcon

[A] Badwolf, 30 octobre 2025, analyseur Logic16. Le [premier message](https://www.exxosforum.co.uk/forum/viewtopic.php?p=136069#p136069)
montre le [Falcon de série](https://www.exxosforum.co.uk/forum/download/file.php?id=44009)
et la [DFB1 activée](https://www.exxosforum.co.uk/forum/download/file.php?id=44010).
La [troisième capture](https://www.exxosforum.co.uk/forum/viewtopic.php?p=136074#p136074)
emploie un firmware sans retenue de AS et substitue EDTACK à DSPCS. Les impulsions
courtes y sont visibles. Ne pas la mélanger aux deux autres.

| Vue | AS bas | AS↓ à DL1AS↓ | DL1AS↓ à DSPDS↓ | DSPDS bas | DSPCS bas |
|---|---:|---:|---:|---:|---:|
| Série, premier accès | 120 ns | 20 ns | 20 ns | 80 ns | 100 ns |
| Série, deuxième accès | 120 ns | 40 ns | 0 ns apparent | 100 ns | 100 ns |
| DFB1, accès visible | 300 ns | 60 ns | 80 ns | 160 ns | 180 ns |

Lectures graphiques arrondies. `01-Falcon/fronts-dsp.tsv` garde les abscisses dans les
PNG originaux. Les graduations de 100 ns sont espacées de 250 pixels. Les transitions
visibles se placent par pas d’environ 50 pixels, soit 20 ns. Deux fronts confondus
restent indiscernables à cette échelle. Les deux AS↓ de série sont espacés d’environ
180 ns. La largeur de AS ne donne pas la durée entière d’un accès CPU.

### Deux chemins dans U68

[C] Les cartes JEDEC U68 d’Amsdon (`F030_GALs_Amsdon.zip`, `45f563b99506…`) et de
Czuba (`F030_GALs_Czuba.zip`, `bead7487ae15…`) coïncident sur 2 194 positions. La
signature commune laisse ouverte la possibilité d’une copie. [D] Le listing
`U68.GAL` du 30 mai 1997 omet le chemin passant par DL2AS. [Pakman a signalé
l’écart](https://www.exxosforum.co.uk/forum/viewtopic.php?p=136110#p136110) et fourni
le [source WinCUPL et le JEDEC](https://www.exxosforum.co.uk/forum/viewtopic.php?p=136121#p136121)
le 1er novembre 2025. `F030_U68.zip` (`4ff681c6739a…`), `F030_U68.pld` lignes 63–73.

[B] Lattice, [GAL16V8](https://media.digikey.com/pdf/Data%20Sheets/Lattice%20PDFs/GAL16V8.pdf#page=8),
août 2006, p. 5–6 imprimées, p. PDF 7–8, `1e7a0efcd8c4…`. Les positions 2056 à 2119
forment la signature utilisateur. Les 24 différences du JEDEC de pakman sont toutes
dans cette plage. Les 2 130 autres positions coïncident, y compris les deux termes
de la broche 14 commençant à 1312 et 1344. Refaire le contrôle depuis la racine
avec `python3 extern/datasheets/silicium/01-Falcon/verifier_gal.py`.

[D] `F030_U68.pld` (même `F030_U68.zip`, `4ff681c6739a…`), équations de DSPDS
lignes 72–73 et de DL2AS ligne 68, confirmées par les deux termes de la broche 14
du JEDEC d’Amsdon. Lorsque AS et DSP sont actifs et A5 à A3 à zéro, HIGHZ à zéro sélectionne DL1AS
et HIGHZ à un sélectionne DL2AS. Le second registre échantillonne le premier.
Ce mécanisme peut décaler DSPDS d’un front d’horloge : lecture des équations, pas une mesure. [A] [Badwolf a testé une
modification de cette branche](https://www.exxosforum.co.uk/forum/viewtopic.php?p=136168#p136168).
Les captures ne montrent ni HIGHZ, ni les adresses, ni R/W, ni DSACK0.
[F] Il faut les relever ensemble pour attribuer un coût à chaque sens de transfert
dans `NeostMoira::dspHostCycles` et isoler le délai de la DFB1. Sa révision et son
firmware ne sont pas établis pour cette capture.

[C] Mêmes archives d’Amsdon et de Czuba, recomptées par `verifier_gal.py`.
Le relevé `fusibles.tsv` compte aussi les écarts bruts des autres GAL. Pour U62 et
U63, des différences de termes inutilisés, d’ordre ou de polarité interdisent de
conclure à partir du seul nombre d’écarts. U44 et U67 coïncident bit à bit.

## VIDEL et diagnostic de production

[B] Atari, [Falcon030 Production Diagnostic, 14 octobre 1992](https://docs.dev-docs.org/htm/search.php?find=diag),
`48cc7420e919…`. Le [miroir Exxos](https://www.exxosforum.co.uk/forum/viewtopic.php?p=136488#p136488)
et le catalogue livrent le même ZIP. `VERSION.S` 97–100 donne **1.21**, malgré le
1.20 du README. Sous `01-Falcon/diagnostic-121/`, les 53 fichiers assembleur se
répartissent en 14 identiques à la version 1.12 du 22 juillet, 32 modifiés et sept
absents du lot de juillet. Détail dans `diagnostic-112-121.tsv`. Les objets,
exécutables et images de cartouche sont exclus.

- `videl-121.tsv` extrait six couples de tables réellement référencées par
  `VIDEO.S` 247–491. Les 84 mots de temporisation coïncident avec ceux des mêmes
  tables de juillet. La routine `stuffSPregs`, lignes 1049–1062, charge VFT à VSS,
  puis HHT à HEE. Les adresses figurent dans `HARDWARE.S` 74–89. Les valeurs sont
  décimales et ne couvrent pas les registres de mode, de palette ou de largeur.
- Le commentaire de `VIDEO.S` 434 avertit que `vVGAm2` échoue sur les COMBEL rév. 1.
  Les deux tables VGA des lignes 401 et 440 partagent les mêmes paramètres verticaux.
  [F] Comparer les fronts DE à COMBEL et moniteur identifiés avant d’attribuer un
  écart au VIDEL.
- `DSP.S` 16 et 61–72 sélectionne DSPREV 2. Les données passent par $FFA205–$FFA207.
  Les essais SSI et RAM commencent aux lignes 279 et 377. Pour l’historique des
  corrections, voir `VERSION.S` 82–86.

La [photo du VIDEL](https://mikrosk.github.io/decap/) correspond au fichier local
`C302829-TOP-50X.jpg`. Les précisions d’ijor sur [la logique](https://www.exxosforum.co.uk/forum/viewtopic.php?p=146469#p146469)
et [la RAM de palette](https://www.exxosforum.co.uk/forum/viewtopic.php?p=146538#p146538)
ne donnent aucun câblage complet. Le [fichier SPICE déjà collecté](ATARI_FORUM_MESURES.md#videl-et-jeux-de-registres)
porte sur le COMBEL.

### Prises de bouclage du SCC du Falcon

[B] *Falcon030 Production Diagnostic* 1.21, `SCC.S`, SHA-256 `dcb6f01f5aba…`.
Les tests externes actifs sont différents selon la voie. Les lignes 86–94 et
155–168 qui étendraient les tests du port B au port A sont commentées.

| Contrôle | LAN, voie A | Série, voie B |
|---|---|---|
| Détection par BREAK, lignes 96–103, 274–285 et 804–818 | Non testée | WR5 = $78, RR0 bit 7 attendu à 1 |
| Retour de données, lignes 108–120, 139–145 et 295–325 | Octets $00 à $FF sur A | Octets $00 à $FF sur B |
| WR5 = $68, DTR et RTS inactifs | RR0 & $08 = $00 | RR0 & $38 = $00 |
| WR5 = $E8, DTR seul | RR0 & $08 = $08 | RR0 & $38 = $18 |
| WR5 = $6A, RTS seul | Non testé | RR0 & $38 = $20 |

Dans `sccmcl` (390–412), les messages d’erreur citent RTS, mais le seul bit
modifié entre $68 et $E8 est D7, **DTR**. Le masque $08 ne vérifie que DCD.
Dans `sccmc` (358–384), le port B doit aussi renvoyer DTR sur DSR et RTS sur CTS.
Le banc qui rejoue ces valeurs : [IMPLEMENTED](IMPLEMENTED.md), « Prises de bouclage
EXTERNES du kit Field Service ». [F] Les délais électriques, les broches non testées du LAN et le
câblage des prises TT et Mega STE demandent encore un schéma ou une mesure.

## DMA et ACSI

[B] Atari, même [lot AHDI](https://docs.dev-docs.org/htm/search.php?find=AHDI)
(`7d43cf5486bf…`). Dans `02-DMA/Atari/STACY/AHDI.S` 34–39, la note du 23 juillet
1985 attribue à un vieux DMA une double sélection si A1 change trop tard. Le
pilote rapproche alors les écritures à $FF8604 et $FF8606 par un MOVE.L
(lignes 1862, 2000, 2013). Même historique dans `TTDRIVER/ACSC/ACSC.S` 46–51.
La note ne précise pas le suffixe du circuit.

[B] Atari, même lot AHDI (`7d43cf5486bf…`), `02-DMA/Atari/AHDI606/`.
Dans le répertoire Atari nommé `AHDI606`, le bandeau de `DRIVER.S` 420
(`e64df4eb8934…`) annonce 6.00. `ACSI.S` 306–325 (`863ddf30e2b4…`) programme l’adresse, bascule $0090 puis $0190, écrit le
nombre de secteurs et envoie ensuite la commande. Chaque délai des lignes 525–530
effectue quatre lectures GPIP. La relecture intermédiaire du registre de mode,
évoquée pour une nouvelle MMU aux lignes 18–22, est désactivée par `DEFS.H` 6.
Les écritures longues apparaissent aux lignes 363 et 373.

[A] Christian Zietz, [STE avec Gigafile, 28 décembre 2025](https://www.chzsoft.de/site/hardware/new-atari-ste-bad-dma-investigation/).
Dans `02-DMA/Zietz/`, comparer `good-transfer.png` à `bad-transfer.png`. Après
le préchargement, le cas fautif présente six impulsions BGACK supplémentaires
pendant la commande ACSI. Le secteur de `sectordump.png` passe de $1F à $2C,
soit **32 octets préservés puis 12 omis**. Les vues rapprochées montrent RDY,
FCS et CLK8. La comparaison à l’oscilloscope est à 5 ns/div. L’auteur rattache
l’effet aux accès longs sur certains STE équipés du C025913-38.

[A] Sur `good-transfer.png`, la première prise de bus BGACK précède les six
octets du paquet et le premier HDRQ. Elle est suivie de trente remplissages.
[B] Avec deux banques de 16 octets (*ACSI/DMA Integration Guide*, 1991, p. 11),
on retrouve les 512 octets du secteur, 32 au départ puis 30 × 16.

Ce que NeoST en reproduit (le cas sain, sans les six accès parasites) : [IMPLEMENTED](IMPLEMENTED.md),
entrée « Préchargement du DMA en écriture sur STE ».

[F] L’instant précis de BGACK, l’extension au WD1772, l’abandon du préchargement
si l’adresse est réécrite avant la première consommation et le décrément du compteur
se trancheraient par des sondes sur STE puis sur ST et par la lecture de $FF8606 bit 1
pendant une écriture de deux secteurs : [TODO](../TODO.md), items « Préchargement DMA en
écriture » et « Compteur DMA en écriture ». La synthèse de
[J.-L. Guérin](https://info-coach.fr/atari/documents/_mydoc/FD-HD_Programming.pdf#page=10),
v1.2, novembre 2019, p. 10 (`a2cdc91dc821…`), décrit le préchargement à l’écriture
du compteur. La fiche interne du C025913 reste à retrouver.

[F] exxos, `02-DMA/test1.zip` (`819672d92aaa…`, commentaire « exxos 2017 »), `ok.bin`
et `test1.bin` du 9 février 2017. L’archive ne nomme ni la machine ni le disque : que
ces images sortent d’un essai sur un vrai ST n’est pas établi par la pièce locale. La
page liée, à relire, ou un message d’exxos nommant la machine le trancherait. Les
comptes qui suivent se recalculent sur l’archive. Les [deux images de secteurs d’exxos](https://www.exxosforum.co.uk/atari/last/DMAfix/)
concernent un autre essai avec NEWDESK.INF. Sur 255 blocs de 512 octets, neuf
diffèrent, soit 775 octets au total. `comparaison-exxos.tsv` donne les écarts
par bloc sans en présumer la cause. Les [diagrammes ACSI](https://atari.8bitchip.info/AcsiDmaExD.html)
sont des illustrations documentaires.

## DMA et blitter du ST : relevés Exxos

Les pièces citées ici sont sous `extern/datasheets/exxos/`, pas sous `silicium/` ; `exxos/sources.tsv` donne leurs
empreintes complètes. Deux exceptions : `extern/datasheets/Cwik_ST_DMA_FIFO_2025.pdf` et
`extern/datasheets/atari-forum/05-BLITTST-BLITBUG/p412763/BLITTST.zip`.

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

Reste à faire : [TODO](../TODO.md) § 3.3, « Première passe de BLITTST à 64 ou 63 accès ».

## Accès sans acquittement sur Mega ST4

[A] [asapreta, Exxos p121075](https://www.exxosforum.co.uk/forum/viewtopic.php?p=121075#p121075),
`extern/datasheets/exxos/Mega-ST4/p121075/INICIO-FIM.csv`, SHA-256 `1dcd2ce0940e…`, **machine en panne**.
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

Depuis le 28 décembre 2026, `kBerrTimeoutWait` (`src/core/Cpu68k.cpp`) vaut 64 horloges d’attente au lieu de 60,
ce qui porte l’accès à 68. Cette capture n’en est pas la seule raison. [A] Les
[802 erreurs de bus chronométrées par Dio](ATARI_FORUM_MESURES.md#résultats-de-neost-sur-les-tables-de-dio)
sur STE tombent alors au même décalage constant que ses 856 erreurs d’adresse, qui ne comptent aucun délai de bus.
Avec 60, les deux familles s’écartaient de quatre cycles.
Il reste à sonder BERR et CLK sur une carte saine avec un accès connu. Ne pas
généraliser cette mesure au Mega STE ou au Falcon.

Reste à faire : [TODO](../TODO.md), « Délai de BERR sur ST et Mega ST : sonder BERR et CLK ».

## GLUE, MMU et Shifter du ST

[A] [ijor, GLUE Ricoh -38A, 31 janvier 2019](https://www.exxosforum.co.uk/forum/viewtopic.php?p=17528#p17528).
`03-ST/RomDtackRicoh.jpg` superpose CLK8, AS, DTACK et ROMCS. L’auteur situe le
relâchement de DTACK dans la seconde moitié de S7 lors d’une lecture ROM. Les
curseurs de 144 ns vont de DTACK↑ au AS↓ suivant. Ils ne mesurent pas le délai
entre AS↑ et DTACK↑. Les [deux autres vues](https://www.exxosforum.co.uk/forum/viewtopic.php?p=17531#p17531)
ont des bases de temps différentes.

[A sur carte modifiée] [Icky et ijor](https://www.exxosforum.co.uk/forum/viewtopic.php?p=15078#p15078),
carte HDMI/DVI, décembre 2018. Les 625 ns séparent deux fronts montants de CPU_UDS,
soit cinq périodes de CLK8. À 16 Méch/s, la voie CLK16 paraît plate. Ne pas utiliser
ce chiffre pour la largeur de sélection du Shifter. [Smonson](https://www.exxosforum.co.uk/forum/viewtopic.php?p=15099#p15099)
montre séparément DIR et D9. Le [lien du relevé brut](https://www.exxosforum.co.uk/forum/viewtopic.php?p=15058#p15058)
demande une authentification HTTP. Seules les vues publiées ont été récupérées.

[D] Les photos H5 de `05-H5/` montrent des essais d’ijor avec
[MMU sur FPGA](https://www.exxosforum.co.uk/forum/viewtopic.php?p=120654#p120654),
[deux GLUE à 50 Hz](https://www.exxosforum.co.uk/forum/viewtopic.php?p=121158#p121158)
et [Closure en phase 2](https://www.exxosforum.co.uk/forum/viewtopic.php?p=121470#p121470).
Pour NOSTALGIC en version originale, la MMU sur FPGA donne un succès en phase 1
et un échec en phase 2. C’est une paire de cas à reproduire sur ST. Les schémas
internes d’origine manquent.

## Révisions à identifier sur la machine

[B] Les références suivantes sont dans `04-Atari/`. Les numéros de pages se rapportent aux PDF individuels.

| Document | Usage pour les essais |
|---|---|
| [Atari Benelux 59](https://archive.org/details/atari-benelux-techinfo-059-fre), p. 1, `ab7dc86cd9bf…` | DMA C025913 → C100110, MMU C025912 → C100109, GLUE C025915 → C070714. Pour le Shifter C025914, la feuille imprime « C07013 ». [ijor cite C070713](https://www.exxosforum.co.uk/forum/viewtopic.php?p=147754#p147754). Vérifier le marquage sur la puce |
| [65b](https://archive.org/details/atari-benelux-techinfo-65b-fre), 6 juillet 1990, p. 1–2, `52546ee927fd…` | Remplace la 65. Distingue les premières combinaisons IMP des cartes Mega ST 2/4 C100167 rév. B prévues pour quatre IMP |
| [67](https://archive.org/details/atari-benelux-techinfo-067-dut), 21 juin 1989, p. 1, `9aa23b5c7990…` | Second RESET dans les 25 µs et blocage de certains SH205 et Megafile 20 |
| [75](https://archive.org/details/atari-benelux-techinfo-075-fre), 10 juillet 1989, p. 1, `d58f52a6d34c…` | Sensibilité au dépassement de tension sur BGACK selon le fabricant et la date du BLiTTER |
| [Atari Technical Bulletins](https://docs.dev-docs.org/htm/search.php?find=diag), ZIP `4850f0256fb7…`, STE-0001 et MSTE-0002 du 13 septembre 1991, p. 1 | Les distorsions du son DMA dépendent du Shifter B ou D et des bascules U500/U501 sur STE, de U699 sur Mega STE |
| Même série, TT30-0003 du 24 mars 1992, p. 1 et DIAG-0002 du 30 juillet 1992, p. 1 | Vérifier [W101](TT_BRINGUP.md#coprocesseur) avant de comparer les vitesses FPU à 16 ou 32 MHz. Apparier TOS et diagnostic avant de conclure à une erreur ROM |
| [Logic Devices L5380/L53C80](https://archive.org/details/rearc_atari-tt-l53c80-cmos-scsi-bus-controllers-data-manual-rev.-1-1987-12), rév. 1, décembre 1987, p. 10–11, `7646c0d75ff6…` | En émission, distinguer la fin du DMA (R5 bit 7) du dernier octet transmis (R3 bit 7). Vérifier la variante montée, ce dernier indicateur est absent du NCR5380 selon la fiche. L’édition Logic de septembre 1988 citée par Atari reste à retrouver |
