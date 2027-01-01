# Mesures du module libretro retirées de LIBRETRO.md (2026-12, dossier clos)

Ce que couvre cette archive : les relevés de performance du module libretro de décembre 2026 — tableaux face à hatariB dont
le détecteur de bureau était fautif, et comptes rendus de profilage du cœur sous Vector Rally et Obsession.
Texte d'origine des lignes 986 à 1070 et 1106 à 1229 de [`docs/LIBRETRO.md`](../LIBRETRO.md), sorti de ce document lors du
nettoyage du 2027-01-01.
Le document vivant [`docs/LIBRETRO.md` § Mesures](../LIBRETRO.md#mesures--coût-dun-état-face-à-une-trame) y renvoie ; les
relevés en vigueur sont là et dans [`docs/PERFORMANCE.md`](../PERFORMANCE.md).

## Relevés face à hatariB désavoués ou remplacés (2026-12-03 et 2026-12-07)

Le tableau du 2026-12-03 et celui du 2026-12-07 décrivent, pour hatariB au bureau, la fenêtre repérée par l'ancien
détecteur (barre d'état, fond de démarrage uni). Le relevé valide est « Nouveau relevé au bureau GEM », resté dans
[`docs/LIBRETRO.md`](../LIBRETRO.md) sous le titre « Trame et états au bureau ST : NeoST face à hatariB 1.1 ». Ce que le
document vivant a gardé mot pour mot n'est pas répété ici : un renvoi le remplace.

### Face à hatariB (2026-12-03)

Conditions du banc et lignes toujours valides (trame sous ChuChu Rocket, anticipation sous programme, mémoire
résidente, taille du module, rappels par trame) : [LIBRETRO § Face à hatariB (2026-12-03)](../LIBRETRO.md#face-à-hatarib-2026-12-03). Lignes retirées du
document vivant, prises au bureau :

| Grandeur | NeoST | hatariB 1.1 |
|---|---|---|
| Trame émulée, bureau au repos | 1,00 ms | **0,76 ms** |
| `retro_serialize`, bureau | **0,26 ms** | 0,30 ms |
| `retro_unserialize`, bureau | **0,26 ms** | 5,85 ms |
| `retro_unserialize`, disquette montée | **0,40 ms** | 6,00 ms |
| Trame affichée, 1 trame d'anticipation, bureau | **2,56 ms** | 7,99 ms |
| Trame affichée, 2 trames d'anticipation, bureau | **3,50 ms** | 8,74 ms |
| État, borne annoncée (bureau) | **2,9 Mo** | 8,0 Mo |
| Trames jusqu'au bureau, lecteur vide | 875 | **280** |

Les lignes hatariB au bureau sont historiques. Le détecteur incluait la barre
d'état et s'arrêtait sur un fond de démarrage uni. Le chargement direct de
`CHUCHU.TOS` depuis C: est propre à NeoST dans ce banc. Le relevé hatariB
a enregistré des temps malgré l'expiration de l'attente de l'écran du jeu.

#### Mesure avec réglages rapprochés (2026-12-07)

Sur le même Mac M1, trois passes de 200 trames mesurées et 25 opérations
d'état par passe. Les deux cœurs utilisent le ST avec 1 Mio, le même
EmuTOS 192 Kio FR et 48 kHz. Pour hatariB 1.1, le banc choisit
`hatarib_tos=<tos.img>`, `hatarib_machine=0`, `hatarib_memory=1024`,
`hatarib_borders=0`, `hatarib_samplerate=48000` et active le préchargement
et le cache cycle-exact avec `hatarib_prefetch=1` et `hatarib_cycle_exact=1`.
Le patch TOS de hatariB est désactivé (`hatarib_patchtos=0`). Les choix de
démarrage des deux cœurs restent propres à chaque implémentation.

| Médiane | NeoST avant les compteurs | NeoST avec les compteurs désactivés | hatariB 1.1 |
|---|---:|---:|---:|
| Trame au bureau | 0,813 ms | 0,810 ms | 0,624 ms |
| Trame après le lancement de ChuChu Rocket sur C: | 1,701 ms | 1,720 ms | — |
| Restauration du dernier état au bureau | 0,185 ms | 0,181 ms | 4,131 ms |
| Trame affichée avec anticipation d'une trame, au bureau | 1,936 ms | 1,934 ms | 5,681 ms |
| Appels jusqu'au bureau, lecteur vide | 875 | 875 | 280 |

Les valeurs hatariB au bureau de ce tableau décrivent la fenêtre repérée par
l'ancien détecteur. Le gain sous anticipation indiqué pour cette fenêtre
est à remesurer au bureau stabilisé.

Le relevé situe le coût des compteurs désactivés. L'écart entre les deux
binaires NeoST varie de −0,4 % au bureau à +1,1 % sous ChuChu Rocket.
Les mesures incluent les callbacks du frontend de test.
La charge moyenne sur une minute variait de 2,2 à 4,5.

La comparaison des deux compilations du même jour (Release standard 0,8460 ms, PGO+LTO 0,6840 ms au bureau) est gardée
dans [LIBRETRO § Face à hatariB (2026-12-03)](../LIBRETRO.md#face-à-hatarib-2026-12-03).

#### Nouveau relevé au bureau GEM

Relevé valide (sept passes de 800 trames, barre d'état de hatariB coupée, 0,6722 ms contre 1,0480 ms), gardé dans
[LIBRETRO § Trame et états au bureau ST : NeoST face à hatariB 1.1](../LIBRETRO.md#trame-et-états-au-bureau-st--neost-face-à-hatarib-11).

## Profilage du cœur sous Vector Rally et Obsession (Shifter::finishFrame, NeostMoira::sync, Blitter::onSlice)

Récit de profilage, variantes essayées et écartées. Le résultat retenu de chaque optimisation est consigné dans
[`docs/PERFORMANCE.md`](../PERFORMANCE.md).

### Fin de trame du Shifter dans Vector Rally

Sur M1, à la révision `45805eb5`, le même parcours donne **1,063 ms par
`retro_run`** (médiane de 7 reprises de 120 trames, PGO+LTO avec réemploi du
profil du banc précédent). Un échantillonnage
macOS de 14 s à 1 ms dans le module sans sondes attribue à
`Shifter::finishFrame` 1 718 des 11 730 échantillons sous `retro_run` (14,6 %).
La boucle par pixel de `renderGlueFrame`, intégrée à `finishFrame` par le
compilateur, en concentre 1 510.

Les chronomètres ajoutés dans une compilation temporaire distinguent deux cas.
Dans chacune des sept reprises, **55 trames sur 120** portent neuf écritures
de palette. Elles déclenchent toutes le re-rendu de 114 816 pixels, alors
qu'aucune des neuf écritures ne tombe à l'intérieur de la fenêtre active
d'une ligne. Les 65 autres trames n'ont aucune écriture de palette et
`finishFrame` prend 1,6 µs en médiane.

| Étape | Médiane sur les trames re-rendues |
|---|---:|
| `finishFrame` | 417 µs |
| Rejeu des événements GLUE | 1,1 µs |
| `renderGlueFrame` | 416 µs |
| └ Décodage planaire | 29 µs |
| └ Boucle de production des pixels ARGB | 370 µs |

Les chronomètres par ligne ajoutent un coût aux deux dernières mesures.
Sur 150 trames, les deux modules produisent les mêmes pixels et la même
empreinte PCM, avec les mêmes états avant et après.

La palette du re-rendu est désormais convertie en ARGB à l'initialisation et
mise à jour à chaque écriture datée. Sur neuf passes alternées sans sondes,
la médiane des appels avec re-rendu passe de **1,3664 à 1,2655 ms** (−7,4 %).
La moyenne sur les 120 trames de chaque passe, puis la médiane des neuf
passes, passe de **1,1728 à 1,1257 ms** (−4,0 %). La position des 55 trames
avec re-rendu vient du relevé instrumenté des mêmes reprises. Les pixels
des 150 trames, l'empreinte PCM et les états avant et après concordent
également entre les modules avant et après cette optimisation. Sept captures
headless avant/après sont identiques à l'octet (Spectrum 512, overscan haut,
scroll STE et trois variantes de Closure).

### Synchronisation CPU dans Vector Rally et Obsession

Module macOS ARM64 PGO+LTO de `84a9a60a`, sur M1. Deux échantillonnages
de 12 s par titre, à 1 ms et dans l'ordre *Vector Rally*, *Obsession*,
*Obsession*, *Vector Rally*. Le frontend libretro de banc accélère dans
la même course de *Vector Rally* et vérifie que le score progresse.
*Obsession* (démo v1.1, TOS 1.62 UK, STE 1 Mio) rejoue 640 trames sur la
table Aquatic Adventure depuis la même sauvegarde. Flèche bas arme le
lance-bille aux trames 0 à 59, puis les touches Maj actionnent les batteurs.
L'image après le tir diffère d'une reprise sans touches au même instant.

| Part des échantillons sous `retro_run` | Vector Rally | Obsession |
|---|---:|---:|
| `NeostMoira::sync`, temps propre | 11,82–12,35 % | 8,97–9,24 % |
| `NeostMoira::sync`, appels descendants inclus | 21,61–21,76 % | 18,47–19,04 % |
| `Blitter::onSlice` sous `sync`, appels descendants inclus | 8,97–9,38 % | 9,06–9,36 % |
| `Shifter::finishFrame`, appels descendants inclus | 10,17–11,46 % | 22,68–22,85 % |

Chaque passe a produit environ 10 000 échantillons sous `retro_run`.
Le coût propre de `sync` se retrouve dans les deux jeux. Le temps inclus
du blitter fait déjà partie de celui de `sync`. L'échantillonnage distingue
ces fonctions mais agrège trop d'adresses pour chiffrer isolément le coût
de la conversion d'échéance HBL/VBL.

### Coût du chemin courant de synchronisation

Sur M1, trois variantes ont été comparées au module de `84a9a60a`. Deux
séries alternées de douze reprises mesurent le temps CPU du thread hôte
pendant `retro_run`, sur les mêmes séquences de 120 trames de *Vector Rally*
et de 640 trames d'*Obsession*. Le tableau donne la médiane des écarts
appariés sur la moyenne d'une reprise. Les modules PGO+LTO réemploient le
profil existant. Clang a écarté les compteurs dont la structure avait changé.

| Variante | Vector Rally | Obsession |
|---|---:|---:|
| Échéance HBL/VBL calculée à l'avance en cycles CPU | −0,77 % | −1,32 % |
| Décalage de conversion exprimé directement à partir du multiplicateur | −0,42 % | +0,15 % |
| Boucle d'arbitrage blitter sortie de `sync` | −2,95 à −1,64 % | −1,84 à −1,27 % |

La troisième variante est retenue. Sur ARM64, le prologue de `sync`
empile deux paires de registres au lieu de six. La boucle déplacée
conserve ses pas et ses appels, et le traitement HBL/VBL reste après
l'avance de l'horloge. Les deux modules concordent sur les pixels, le PCM
et les états avant et après les séquences jouées (150 trames avec l'amorce
de *Vector Rally*, 640 pour *Obsession*). Les traces datées concordent
aussi sur STE, TT et Falcon, ainsi que sur une cartouche Mega STE qui
bascule de 8 à 16 MHz, puis revient à 8 MHz deux fois.

### Coût des accès du blitter après entraînement PGO

Sur M1, le module comprenant la séparation de l'arbitrage dans `sync` a été
recompilé avec PGO+LTO. L'entraînement de ce banc combine les 16 premiers
cas libretro validés avant interruption du lot, le banc standard ST/STE et
9 600 trames jouées par titre. Deux échantillonnages de 12 s à 1 ms par jeu
reprennent les séquences précédentes.

| Échantillons sous `retro_run` | Vector Rally | Obsession |
|---|---:|---:|
| `Blitter::onSlice`, appels descendants inclus | 8,25–8,72 % | 8,49–8,63 % |
| Facturation des cycles ou événement d'ordonnanceur identifiable sous `onSlice` | 2,22–2,42 % | 2,63–2,76 % |
| Accès mémoire identifiable sous `onSlice` | 1,06–1,07 % | 0,78–0,83 % |
| Reste de `onSlice` et de ses appels descendants | 4,95–5,24 % | 4,95–5,17 % |

Clang intègre les lectures et une partie de la facturation dans
`onSlice`. Les deux postes identifiables donnent des bornes basses.
Deux séries A/B de douze reprises alternées mesurent le temps CPU moyen
par trame, avec la même convention d'écart apparié que ci-dessus. La
seconde inverse l'ordre des variantes et passe de 120 à 480 trames
mesurées par reprise de *Vector Rally*. *Obsession* garde 640 trames.

| Variante | Vector Rally (séries 1 et 2) | Obsession (séries 1 et 2) |
|---|---:|---:|
| Lectures de mots par le raccourci ST-RAM existant | +0,20 %, +0,21 % | +0,61 %, −0,84 % |
| Test de faute évité sous 4 Mio sur ST/STE | −0,75 %, +0,03 % | +1,09 %, −0,10 % |

Les signes changent entre les séries pour *Obsession*, et les écarts de
la seconde série pour *Vector Rally* sont inférieurs aux variations entre
passes. Les deux variantes restent des essais locaux. En modes HOG,
partagé et HOG déclenché par TAS, les empreintes et les traces datées
CPU/IRQ concordent avec le module de référence sur STE et Mega STE.
Les pixels, le PCM et les sauvegardes avant/après concordent sur
150 trames de *Vector Rally* et 640 trames d'*Obsession*.
Les 78 sondes directes reproduisent aussi à l'octet les données et le
cycle des 147 218 accès du blitter.
