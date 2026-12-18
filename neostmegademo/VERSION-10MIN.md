# NeoST Megademo

Une démo pour [NeoST](https://habib256.github.io/neost/) et un hommage aux créateurs de la scène Atari ST et STE. Durée de 10 min 20 s à 50 Hz à partir du premier logo. La lecture reprend automatiquement. Espace revient au bureau GEM. La souris et les joysticks sont coupés par l’IKBD pendant la démo, puis rendus au bureau ; chaque VBL vide le tampon du clavier, de sorte qu’un paquet de souris ne passe pas pour Espace et qu’Espace n’est pas écrasé par un autre octet. La sortie rend aussi le vecteur du timer C, même au milieu d’une lecture, et la lecture coupe ce timer sous IPL 7 : coupé au moment où le 68000 le prend, il laissait le MFP sans réponse au cycle d’acquittement (vecteur 24, MC68901 § 2.2.2).

## Lecture

Monter une copie de **out/NeoST Megademo.st** et redémarrer en couleur, PAL, 1 Mo, 8 MHz. Le même disque démarre sur ST et STE. Conserver la disquette dans le lecteur A pendant la lecture. Le programme AUTO lit neuf illustrations et les textures du cube sur des pistes fixes. Copier le PRG seul ou réorganiser la disquette empêcherait leur lecture. Pour lire les salutations au-delà des 200 lignes, garder la bordure basse visible.

| Début | Séquence |
| --- | --- |
| 0:00 | Logo métallique NeoST Megademo |
| 0:15 | Portrait de la pilote sous les étoiles |
| 0:35 | Spectrum 512 · Le cube des sommets |
| 0:54 | Survol des montagnes et cube physique |
| 1:19 | Billes corail |
| 1:39 | Spectrum 512 · Vol vers le lac |
| 1:57 | Lac et reflets du couchant |
| 2:22 | Spectrum 512 · Bolide sur la jetée |
| 2:40 | Corniche et palmeraie |
| 3:41 | Spectrum 512 · La route du volcan |
| 3:59 | Caldeira, shoot ’em up vertical automatique |
| 4:22 | Spectrum 512 · La forteresse éclatée |
| 4:40 | Morphing de 320 lumières |
| 5:00 | Aigle : vol battu, plané sur l’aile |
| 5:20 | Cheval au galop, trois quarts, profil, éloignement |
| 5:40 | Papillon en spirale vers la caméra |
| 6:00 | Solides pleins : cube, sphère, étoile, torsade, moniteur |
| 6:20 | Spectrum 512 · Poussière stellaire |
| 6:38 | Plongée dans le vortex |
| 7:03 | Spectrum 512 · NeoST en orbite |
| 7:22 | Grand scrolling sur trois niveaux et ouverture de la bordure basse |
| 8:42 | Spectrum 512 · Le cube sur scène |
| 9:00 | Cube souvenir avec six faces animées |
| 9:41 | Spectrum 512 · Reflet de chrome |
| 10:00 | Logo, générique et invitation à essayer NeoST |

Le titre rejoint le portrait par une fermeture de 48 trames. Le passage des billes dorées au corail est continu. La rotation moyenne sur les 384 pas du cube passe de 3,49° à 2,29° par image calculée. Les 28 phases du paysage et le déplacement latéral sont conservés. La vitesse du centre est calculée en 1/64 avant projection. Sa différence entre deux poses donne l’accélération appliquée en sens inverse aux billes. Le décalage signé en pixels et cette correction occupent les deux octets du dixième mot de chaque matrice. Les trois pages sont effacées sur 200 lignes à la reprise du vol pour nettoyer les marges du défilement.

Les temps incluent la fermeture du tableau précédent au début de chaque transition.

## Hommages

Les remerciements occupent 80 secondes. Les groupes et leurs productions défilent à quatre pixels par trame. L’espacement tient compte des noms longs. Un troisième ruban salue les musiciens de gauche à droite. La liste de references.txt contient 31 entrées dont une pour la scène entière. Une salutation à VERHILLE Arnaud complète la liste, soit 32 passages. Le petit bandeau multicolore est réservé à NeoST et aux messages collectifs. Les productions collectives peuvent avoir d’autres participants. La mention d’un artiste ou d’un groupe est un hommage, sans implication de participation ni de soutien commercial.

Les titres ont été rapprochés du [catalogue AtariForumWiki](https://temlib.org/AtariForumWiki/index.php/Well-known_Atari_ST_Demos), des fiches Demozoo de [We Were @](https://demozoo.org/productions/151600/) et [STE Demo](https://demozoo.org/productions/64673/) et de la [VideoDB de DHS](https://dhs.nu/video.php). Le petit texte est dans scroll.txt. forge.py compose les trois rubans et showgen.py prépare le générique. VERHILLE Arnaud apparaît uniquement au passage du grand texte.

NeoST Megademo est une création originale de VERHILLE Arnaud. Les groupes et les artistes cités, dont Dbug et Defence Force pour VibeCoding, sont remerciés pour leurs propres démos, qui ont donné des idées. Ils n’ont pas participé à celle-ci. Aucun TOS fourni.

## Moteur et musique

Sequence.s compte 31 008 interruptions verticales, dont neuf interludes de 576 trames chacun (11,52 s hors préparation), et pilote le timer B pour ouvrir la bordure basse. spectacle.c dessine les scènes en fonction du temps écoulé. La cadence de calcul varie selon la complexité. Les changements de tableau prennent effet à la prochaine image prête. Le ciel et les sprites sont préparés pendant le logo. La partition longue de « Courant ascendant » utilise les trois voix du YM2149, avec un passage plus doux à 0:15 et un fondu final. Les scènes partagent trois pages de 39 936 octets. Les sections du programme décompressé totalisent 944 150 octets. Le PRG compressé occupe 242 468 octets.

worlds.py engendre le panorama et une projection polaire du vortex au moment de la compilation. Le ST dessine le cube avant de composer le reflet en décalant la lecture des lignes à chaque image. Le timer B assombrit les teintes sous l’horizon. Les particules utilisent cinq tailles de halos alignés au pixel. Les trois animaux sont décrits plus bas. Le mouvement dans le vortex combine une déformation des lignes et un cycle de douze couleurs.

L’illustration originale pilot.png a été générée avec OpenAI pour cette démo. artwork.py la convertit en seize couleurs et prépare les six textures du cube. La rotation alterne deux axes. Les quatre côtés utilisent quatorze largeurs de colonnes de huit pixels, puis le basculement vertical expose les faces du dessus et du dessous par lignes de 112 pixels. Le bolide et le 1040STf rejoignent la pilote, le lac, le vortex et le logo. Une traînée d’étoiles, les reflets du lac, six phases de tunnel, le brillant du lettrage, les feux du bolide et le balayage du moniteur animent ces vues. Les effets sont dessinés dans les coordonnées des textures pendant la projection. La zone centrale est effacée après la première utilisation des trois pages. lettering.py fournit les capitales et les chiffres inclinés. Le bandeau change de dégradé pendant la lecture. Le vortex accélère sur les temps et passe au turquoise à mi-parcours.

### Interludes Spectrum 512

Les illustrations vol.png, auto.png et cosmos.png ont été générées avec OpenAI pour ce projet. Le clavier et le moniteur de cosmos.png reprennent la disposition de la photographie [Atari 1040STf](https://commons.wikimedia.org/wiki/File:Atari_1040STf.jpg) © Bill Bertram, 2006, [CC BY 2.5](https://creativecommons.org/licenses/by/2.5/). Adaptation illustrée avec un nouvel écran, un éclairage coloré et un décor spatial. gallery.py les passe par le convertisseur Spectrum 512 de NeoST (`src/util/Spectrum512`, outil `out/spectrum512`) : 48 couleurs par ligne parmi les 512 du ST, choisies ligne par ligne, tramage par diffusion d'erreur, sans palette partagée entre lignes ni couleur interdite. Les registres 0, 16 et 32 restent noirs pour les bordures. La règle de position est celle du format .SPU : la couleur c change au pixel 10c + 1 (c pair) ou 10c − 5 (c impair), puis 160 pixels plus loin. Ligne512.s la reproduit : 24 MOVE.L de 20 cycles par ligne, dans l'ordre palette 1, palette 2, palette 0 de la ligne suivante. regle.py la mesure dans NeoST pour chaque pixel et chaque index, sur ST états de réveil 1 à 4 (TOS 1.04) et sur STE (TOS 1.62) : aucun écart [D] (NeoST, 2026-12-18), et le format décrit ce que donnent les vraies images Spectrum 512 [C] (`tools/run_spec512_truth.py`). Sur la disquette, la couleur d'un registre n'est stockée que lorsqu'elle change d'une ligne à la suivante. gallery.py règle, image par image, le seuil de continuité du convertisseur pour que les palettes tiennent dans les huit pistes. check.py compare chaque pixel affiché par NeoST au décodage des fichiers out/*.SPU.

Les illustrations supplémentaires ont été générées avec OpenAI pour ce projet, dans les deux planches depart.png et retour.png. Les neuf images occupent quatre cylindres chacune. Les sept premières sont précédées chacune d’un cylindre de textures du cube. Cette organisation évite de lire les textures au démarrage et limite les déplacements de tête pendant le spectacle. Les cylindres 33 à 75 sont réservés à GALERIE.DAT sur la disquette de 720 Kio. show.sh vérifie les emplacements et les octets après assemblage. En cas de lecture défectueuse, une photo est masquée et une erreur de texture interrompt le spectacle avant la décompression du cube.

Les volets se ferment pendant la lecture. La préparation est prévue sur 336 trames par transition illustrée. Les huit pistes d'une image commencent par les palettes compactées et la fin des bits, lues en fin de page dos. Les six suivantes vont droit dans l'écran du TOS ($44E), qui porte l'illustration. Les palettes se décompactent après la deuxième piste et les trois niveaux sombres du fondu se calculent après la troisième, pendant que le lecteur attend le secteur 1 de la piste suivante. Les deux niveaux clairs vont dans la page affichée, une fois les volets fermés. Les six jeux de 19 136 octets occupent ainsi les trois pages. Le fondu se déroule sur les deux extrémités de chaque illustration, avec les mêmes niveaux qu'avant. Le noir est maintenu jusqu'à la prise en compte de l'adresse du nouvel écran. Une lecture défectueuse laisse l'image noire. La sortie par Espace efface l'écran du TOS. Un lecteur plus lent peut décaler la musique : l'écran reste noir jusqu'à la fin de la lecture, la musique continue, l'image paraît entière et les tableaux suivants prennent le retard (essai `OPTIONS=-DLENT=80 sh show.sh`, 0,4 s de plus par piste).

Dans NeoST, sur ST TOS 1.04, une lecture de dix pistes dure de 250 à 360 trames et une de huit, de 210 à 315. Les écarts viennent des secteurs manqués. Le TOS lit secteur par secteur : quand la VBL de la démo retarde la commande suivante au-delà de l'intervalle entre deux secteurs, le secteur suivant attend un tour. La période des secteurs est proche de celle de la trame, si bien que les secteurs manqués vont par séries. À la première boucle, deux images commencent en retard sur ST TOS 1.02 et 1.04 (14 et 27 trames, tous états de réveil ; avant la refonte des illustrations : deux fois 15) et trois sur STE TOS 1.62 (2, 14 et 28 trames ; avant : 3, 25 et 25). Aucune avec EmuTOS ni sur Mega STE (TOS 2.06), ni à la deuxième boucle, qui ne relit pas les textures du cube. La préparation après la lecture dure environ deux trames.

Le compteur de la scène est suspendu, le YM continue. Le logo, les fontes et les vues du cube sont décompressés successivement dans le cache partagé sans nouvel accès au disque. Les sources PNG restent sur la machine de développement.

### Animaux

faune3d.py construit les trois maillages et seize poses par cycle. La position des sabots est imposée pendant l’appui et les articulations s’en déduisent, ce qui évite tout glissement au sol dans le modèle. Le bloc compressé occupe 14 Ko. Au lever de rideau, faune.h le développe dans le cache partagé : 32 poses interpolées, trames de seize éclairements et tables de projection. Les reflets de l’aigle et du papillon sont calculés avec leur sommet jumeau. La préparation des fontes des remerciements est reportée au vortex pour libérer ce cache.

poly.s élimine les faces cachées, trie les autres en 128 rangs de profondeur, les éclaire et les remplit en quatre plans avec un tramage par ligne. Un front vertical change les 320 lumières en surfaces à l’arrivée de l’animal, puis l’inverse à son départ. Le ciel est un dégradé de trente bandes de la couleur zéro, posé par le timer B et éteint pendant les métamorphoses. Seules les lignes occupées sont effacées. L’image suivante commence sur la page de réserve sans attendre le retour vertical.

La cadence figure dans la section Fluidité. apercu.py compile le même calcul sur la machine de développement. Les surfaces contrôlées au pixel y sont identiques à celles de la machine émulée, seuls les filets d’un pixel diffèrent. La construction échoue si un sommet sort de l’écran à une date quelconque.

### Solides pleins

Cette séquence de 1 008 trames, soit 42 noires, suit le papillon et utilise le même moteur. solide() déforme un cube de neuf cases par face : les seize poses contiennent cinq figures et leurs intermédiaires. Les deux satellites sont des gemmes de huit faces, tracées devant ou derrière selon leur orbite. Ils sortent du solide central et y rentrent. Le nom est tracé dans le plan de la dalle du moniteur. Dans Sequence.s, la scène occupe les instants 21 800 à 22 807 et revient ensuite à la transition du vortex. Les trois objets ont chacun leur rectangle d’effacement.

### Fluidité

Images par seconde sur ST TOS 1.04 dans NeoST, trois secondes par séquence, avec cadence.py :

| Séquence | Avant | Après |
| --- | --- | --- |
| Titre, corniche, remerciements | 50 | 50 |
| Portrait de la pilote | 25 | 50 |
| Vol et billes corail | 21 à 22, irrégulier | 25, régulier |
| Lac | 14 | 45 |
| Caldeira, vaisseau amiral | 20, 17 | 29, 25 |
| Morphing | 9 | 24 |
| Aigle, cheval, papillon | 16, 10, 14 | 17, 12, 16 |
| Solides pleins | 11 | 13 |
| Vortex | 25 | 50 |
| Cube souvenir | 24 à 28 | 45 à 50 |
| Générique | 25 | 50 |

Une image commence dès qu’une page est libre, sans attendre la bascule de la précédente. Chaque page garde la mémoire de son contenu dans Page, et seules les différences sont reprises : lignes du vortex et du reflet, colonnes du cube, rectangle des objets 3D. Dans le vortex, 116 lignes au plus changent par image ; les autres attendent leur tour avec un pixel de retard. Dans le reflet du lac, l’ondulation avance sur une ligne sur deux. Le vol avance d’un pas par image et reste donc réglé sur deux trames.

Les halos du morphing sont compilés en instructions 68000 au lever de rideau. Les projections additionnent des produits tabulés. Les interruptions du ciel n’ont lieu qu’aux changements de teinte. Le bandeau garde son texte en caractères et lit les colonnes dans la fonte.

Contrôle : 700 images environ, calculées aux mêmes dates par l’ancienne et la nouvelle version, sont identiques hors bandeau pour le portrait, le lac, la corniche, Caldeira, le morphing, le vortex, les remerciements, le cube et le générique. Le lac et le vortex ont été comparés avant l’ajout de leurs reports de lignes.

### Caldeira

L’intercepteur survole une fonderie au milieu de la lave. Les huit travées alternent turbines de 48 × 48 pixels et grilles de 32 × 32. Le pont utilise les tons sombres de l’acier. Les reflets blancs et cyan détachent le chasseur du sol et le cuivre dessine les deux chambres de combustion du vaisseau amiral. Dans Caldera.s, les tables Feu et Jet animent les deux encres lumineuses tous les quatre VBL, sans dupliquer les sprites.

Cette séquence de 1 152 trames est une démonstration automatique. Le sol de 512 lignes défile de deux pixels par trame. caldera.py produit 24 tuiles de décor et 32 motifs originaux. Le 68000 les assemble dans la mémoire libérée par la route et prépare les masques de huit décalages par motif. Les sept ennemis de chaque vague suivent une file sinueuse, se croisent, tournent en orbite ou plongent avant de remonter. Les projectiles conservent leur point de départ. Le tir de riposte rejoint la cible à la date de l’impact. Éclairs, boules de feu et débris précèdent la destruction en chaîne du vaisseau amiral. Les tirs et explosions suivent une chorégraphie déterminée par l’horloge de la démo.

### Corniche et fontes

Le point de départ de la corniche est la sensation de vitesse de Vroom de Lankhor. Dans [son entretien](https://www.oldies-but-goodies.fr/index.php?id=414&page=personnalite), Daniel Macré attribue la refonte de la route à Jean-Luc Langlois. Le programme et les graphismes de la corniche sont originaux. route.py projette le relief du premier plan vers l’horizon pour masquer les sections derrière les crêtes. Route.s prépare 71 largeurs de chaussée, deux marquages et seize décalages dans l’espace auparavant occupé par le relief. Le 68000 compose ensuite chaque ligne selon le profil et la courbure du virage. La route dure 3 024 trames PAL. Le relief de 336 pas revient neuf fois. Une modulation continue de 161 courbures, commune au paysage routier et aux objets, inverse progressivement les virages. La dérive du conducteur a sa propre période. Le 68000 génère les tables pendant le lac. Les crêtes occultent les objets éloignés. La tangente locale détermine le cap et la projection des points éloignés révèle les courbes suivantes. La ville reste fixe derrière le relief. Le soleil et les immeubles ne se reflètent plus sous la chaussée. Les portiques ont été retirés. Chaque page mémorise les zones à restaurer derrière les panneaux et les palmiers. Les deux plans mobiles de la route s’ajoutent aux deux plans du dégradé fixe des accotements et du bitume.

Après Caldeira, Forge.s réutilise le même espace pour les lettres en quatre plans de 32 × 36, 16 × 22 et 16 × 16 pixels dessinées par forge.py. Les deux premières lignes avancent de quatre pixels par VBL et la troisième de deux en sens inverse, de gauche à droite. Le petit texte hors remerciements garde sa vitesse d’un pixel par VBL, avec un changement de dégradé toutes les deux trames au lieu de seize. Replay.s lit la partition par blocs de six trames indexés pour laisser la place aux tables.

Les trois séries de décors reviennent pendant la course. riviera.py dessine les palmiers, panneaux ST et NeoST et chevrons à cinq tailles. Riviera.s prépare les décalages horizontaux dans les 35 424 octets libérés à la fin du cache de la piste. Le centre horizontal est calculé directement à la profondeur de chaque objet, indépendamment de la ligne visible de la chaussée. Les seize phases de chaque motif donnent un placement au pixel près. Les troncs et poteaux grandissent séparément, sans attendre le changement de taille du feuillage. Des dégagements entre les groupes évitent de border la route de paires identiques. Les zones transparentes en haut et en bas de chaque colonne sont ignorées. terrain.py mutualise le soleil et les positions initiales des étoiles des 28 phases du vol pour économiser 13 334 octets. Le décompresseur efface la table des relogements après usage avant de lire les indicateurs de machine.

La chaussée est réduite de 40 % avec une seule ligne médiane discontinue. Les immeubles restent dans le panorama lointain. Les vibreurs, la ligne de rive et le trottoir sont projetés à partir du même rayon. Le bandeau possède une routine spécialisée par couleur pour limiter le travail pendant le retour vertical.

Les planches tests/Corniche-ST.png et tests/Corniche-STE.png présentent les trois passages. Le test du cube compare le rendu de chacune des six textures aux données planaires compilées.

## Construction et vérification

Les fontes des remerciements viennent de Nunito et le titre de Rubik, deux polices libres (licence OFL 1.1) jointes dans `polices/`. forge.py en tire trois tailles bitmap puis dessine les biseaux, ombres violettes et reflets ; artwork.py dessine le titre chromé. L’étoile des remerciements est tracée par forge.py.

Utiliser Python 3, Pillow pour la conversion graphique et les captures, liblz4, mtools, m68k-elf-gcc et binutils, et vasm en syntaxe Motorola. Le test utilise les exécutables et les ROM locales de NeoST.

```sh
VASM=/chemin/vers/vasmm68k_mot ./build.sh
shasum -a 256 -c tests/SHA256SUMS
./verify.sh /chemin/vers/neost
```

La compilation refuse les appels absolus dans le bloc de code déplaçable du spectacle. Le contrôle utilise des copies temporaires, vérifie les vingt-huit moments du spectacle, compare les silhouettes des 32 passages du grand scrolling, échantillonne la bordure ouverte et le son, puis vérifie la sortie. Essais en émulation uniquement. La synchronisation des palettes et l’ouverture de bordure restent notamment à vérifier sur matériel PAL.

## Mesures de cette version

Sur NeoST, avec les captures toutes les 37 trames, le premier logo apparaît au plus tard à la trame 1 406 sur ST TOS 1.04 et 1 924 sur STE TOS 1.62, soit environ 28 et 38 secondes depuis le démarrage. La précédente version donnait environ 38 et 48 secondes. La lecture des textures est répartie sur les sept premières transitions illustrées. L’ensemble est conservé pour les boucles suivantes.

Sur ST, entre les trames 9 750 et 10 049 incluses, les 300 captures de la chaussée ont des contenus distincts sur les 80 dernières lignes du décor, bandeau exclu. Cette mesure de six secondes ne garantit pas la cadence sur le reste de la démo. Les planches Bestiaire, Corniche et Cube de tests/ montrent les vues ST et STE. Sept captures intermédiaires manquantes ont été reprises sur les mêmes copies de la disquette avec vérification des trames voisines.
