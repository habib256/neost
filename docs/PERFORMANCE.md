# Performance du cœur NeoST — profil, optimisations, recette de build

Ce document porte sur la **vitesse de NeoST sur l'hôte** : la recette pour refaire un profil (§ 1), les optimisations
acquises avec l'invariant qui rend chacune exacte (§§ 3, 7, 8 et 10), la recette PGO + LTO et ses pièges (§ 5 : Pi,
paquets de bureau, module libretro), les pistes essayées puis éliminées, les bancs de débit (§§ 7 et 9), les temps du
démarrage accéléré de la Workstation (§ 10) et les coûts de la carte de chaleur (§ 11). L'ouvrir avant d'optimiser un
chemin chaud, de défaire une optimisation ou de toucher aux scripts PGO. Il garde aussi des mesures de **temps invité** :
BadMooD sur DFB1, le recouvrement des instructions du 68030, CoreMark du TT, et au § 9 un tableau de relevés du port hôte
du DSP avant sa correction. Le modèle du port hôte du DSP est dans
[FALCON_BRINGUP § Port hôte vu du 68030](FALCON_BRINGUP.md#port-hôte-vu-du-68030), l'écart de bande passante avec Hatari
dans [HATARI_DIVERGENCES](HATARI_DIVERGENCES.md), les campagnes closes dans `docs/archive/PERFORMANCE_*.md`.

**Contrainte non négociable de tout ce qui suit** : NeoST est un émulateur
*cycle-exact*. Aucune de ces optimisations ne change une seule valeur produite.
Chacune a été validée par la suite d'étalons pixel-exacts
(`python3 tools/run_etalons.py`, tolérance **0 pixel**), et les
variantes de compilation ont été vérifiées **octet-identiques** sur des captures
de 6801 et 29500 trames.

---

### Vérifier le banc de débit

`python3 tools/check_perfbench.py` rejoue notamment 100 cas limites avec mesures simulées.
`python3 tools/run_perfbench.py` chronomètre les trois charges ST et STE. Les bornes de
±25 % sont incluses. Une dérive doit se reproduire sur la même charge et dans le même
sens au second passage. L’étalon `boot/boot` vaut 1. Les ratios doivent être positifs,
finis et déclarés une seule fois. Avec `--update-ratios`, seule une passe validée
remplace le fichier de référence, après fermeture du fichier temporaire.
Le [budget absolu](HW_VALIDATION.md#relecture-du-budget) se mesure séparément.

## 1. Refaire le profil

```sh
# Binaire de profilage : mêmes optimisations que la release, plus les symboles.
cmake -B build-prof -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_CXX_FLAGS="-g -fno-omit-frame-pointer" \
      -DCMAKE_C_FLAGS="-g -fno-omit-frame-pointer"
cmake --build build-prof -j

# Charge représentative : un boot TOS (chemin universel) ET un jeu (rendu + son
# + disquette). Les deux profils ont la MÊME forme — les points chauds du cœur ne
# dépendent pas du logiciel émulé.
valgrind --tool=callgrind --callgrind-out-file=boot.out \
    ./build-prof/neost-headless roms/tos162uk.img --frames 300

callgrind_annotate --threshold=70 boot.out            # par fonction
callgrind_annotate --auto=yes --include=$PWD/src boot.out   # par LIGNE (le plus utile)
```

`neost-headless` est **déterministe** : deux exécutions donnent exactement le même
décompte d'instructions, ce qui rend les comparaisons avant/après fiables au
pour-cent près — bien plus que le temps mural.

> **Ir (instructions retirées) plutôt que le temps** pour comparer deux versions,
> mais **le temps mural** pour juger un changement qui échange des instructions
> contre des accès mémoire ou des branchements (table de conversion, code sans
> branche). Les deux ne disent pas la même chose : cf. § 3.1, où une version à
> *moins* de branchements coûtait *plus* d'instructions.

---

## 2. Le profil de départ (boot TOS 1.62, 300 trames)

Campagne close, menée avant la 0.7.0 sur le cœur 68000 d'alors : **6 665 M** instructions au départ, dont les parts
figurent au tableau du § 3. Profil complet, fausses pistes et profil final :
[campagne callgrind, archive](archive/PERFORMANCE_CAMPAGNE_CALLGRIND.md).

---

## 3. Les optimisations, et ce qu'elles paient

| § | Poste | Part du profil de départ | Ce qui a changé | Gain mesuré | Piste éliminée |
|---|---|---|---|---|---|
| 3.1 | `Scheduler::runTo` + `scanNextDue` (`core/Scheduler`) | 17,7 % | minimum tenu à jour, `nextDue()` en O(1) | masque `armed_` seul : −9,7 % | minimum sans branche : +1,4 % d'instructions |
| 3.2 | `Bus::read16` / `read8` + `mmuTranslate` (`core/Bus`) | 20 % | cache du décodage MMU, RAM et ROM en ligne | −20 % | RAM seule, sans la ROM : −4,4 % |
| 3.3 | `Bus::busFaultN` | 5,5 % | sortie anticipée pour la RAM ordinaire et la ROM | | |
| 3.4 | `Shifter::decodeLineIndices`, `renderLine` (`core/Shifter`) | 6,6 % et 4,8 % | table `kSpread`, palette convertie une fois par ligne | | |
| 3.5 | `busDiag` | | drapeau de namespace, test au site d'appel | | |
| 3.6 | `renderGlueFrame` (2026-12-31) | | ligne ordinaire en trois segments | −6,4 % par trame de *Vector Rally* | |

`NeostMoira::sync` (7,4 % au départ) n'a pas été touché. Gain cumulé des §§ 3.1 à 3.5 : § 4.

### 3.1 Ordonnanceur — du balayage linéaire au minimum tenu à jour

`Scheduler` garde une échéance par source (19 sources à l'époque ; voir `Scheduler::SRC_COUNT`). Deux endroits balayaient
tout le tableau : la sélection du prochain événement dans `runTo`, et `scanNextDue()` qui rafraîchit le cache `nextDue_`.
Le balayage chaud était `sched.nextDue()` **dans la boucle de trame**, une fois par bloc CPU (le profil l'attribuait à
`Machine::runFrame`) : la correction est de **ne plus le faire**.

- Masque `armed_` : un bit par source armée, parcouru par `__builtin_ctz`. En régime établi ~14 des 19 sources sont
  armées, le masque ne retire qu'un quart des tours.
- `runTo` calcule le minimum des échéances **pendant** sa passe de dispatch,
  qui parcourt déjà les mêmes sources — la dernière passe (celle qui ne trouve
  plus rien à déclencher, donc après que tous les callbacks ont replanifié)
  donne exactement la valeur cherchée ;
- `schedule()` maintient `nextDue_` **exact** et non plus seulement minorant :
  une échéance repoussée alors qu'elle portait le minimum déclenche un
  rebalayage — cas rare, car une source périodique qui se replanifie depuis son
  propre callback a déjà été désarmée par `runTo` ;
- `nextDue()` répond alors en **O(1)**.

Un `assert` compare en debug le cache au balayage complet : la
désynchronisation est la seule faute possible de ce montage.

**Écarté** : un miroir du tableau où « inactif » vaut `INT64_MAX`, balayé sans aucun test (vectorisable, zéro mauvaise
prédiction) : **+1,4 % d'instructions**, car parcourir systématiquement 19 entrées coûte plus que d'en sauter 5.

### 3.2 Bus — cache du décodage MMU et chemin rapide en ligne

`mmuTranslate()` refaisait, **à chaque octet lu ou écrit**, la totalité du
décodage de `$FF8001` : lecture de la config, deux `switch` de taille de banque,
une division pour la taille de RAM posée, puis le remappage RAS/CAS. 12,8 millions
d'appels pour 300 trames de boot, ~39 instructions chacun.

Or ce décodage ne dépend que de **deux entrées** : l'octet de config et la taille
de `ram[]`. On le mémorise, et on le **revalide par comparaison de ces deux
entrées** plutôt que par une invalidation posée aux sites d'écriture — impossible
d'en oublier un (écriture `$FF8001`, changement de taille RAM, reset, chargement
de save-state), au prix de deux comparaisons.

Le cache retient une seule chose : **la longueur du préfixe où la traduction est
l'identité**. C'est le cas dès qu'une banque est annoncée à sa taille réelle, ce
que fait tout TOS après son sizing mémoire — la démonstration est en commentaire
dans `Bus::rebuildMmuCache`, avec un contrôle en debug qui compare le raccourci au
décodage complet aux bornes.

`read8`/`read16`/`write8` passent alors **dans l'en-tête**, réduits à une
comparaison et un accès tableau, et s'inlinent chez l'appelant (Moira, blitter,
DMA). Le décodage complet reste dans `Bus.cpp`, sous le nom `*Slow`.

La fenêtre ROM fait partie du chemin rapide : **le code du TOS s'exécute depuis la ROM**, chaque mot d'opcode passait
sinon par `read8Slow`. RAM seule, le gain n'était que de −4,4 % ; avec la ROM, −20 %.

### 3.3 `busFaultN` — sortie anticipée pour la RAM ordinaire

Appelé à chaque accès CPU. La plage `[$800, $400000)` — la RAM ordinaire — ne
faute **jamais**, ni en lecture ni en écriture, ni en mode utilisateur : aucun des
trois étages du modèle ne la concerne. Un test en ligne dans l'en-tête suffit, la
lecture en ROM (jamais fautive) est traitée de même. L'appel hors ligne disparaît
du chemin chaud.

### 3.4 Shifter — deux tables au lieu de deux boucles

- **Dé-entrelacement des bitplanes** (`decodeLineIndices`) : la boucle bit à bit
  produisait un pixel par tour, 4 décalages et 4 masques chacun. Remplacée par une
  table de 256 entrées (`kSpread`) qui éclate un octet de bitplane en 8 octets
  « 0 ou 1 » ; les quatre plans se composent alors en **une seule opération 64
  bits**, 8 pixels d'un coup. Comme chaque octet de la table vaut 0 ou 1, les
  décalages de 1, 2 et 3 restent confinés à leur octet : la composition est
  correcte quel que soit le boutisme de l'hôte, et la table est construite par
  `memcpy` pour que sa disposition mémoire le soit aussi.
- **Palette** (`renderLine`) : `stColorToArgb` était appelée pour **chacun des 320
  à 640 pixels** de chaque ligne. Or `palette` ne peut pas changer pendant
  l'émission (aucune émulation ne tourne à ce moment ; les changements en cours de
  ligne passent par le re-rendu Spectrum 512, qui rappelle `renderLine`).
  16 conversions par ligne au lieu de W.

### 3.5 `busDiag` — un diagnostic éteint qui coûtait à chaque accès bus

Le drapeau était une **variable statique locale** initialisée par un `getenv` : à
chaque accès bus du CPU on franchissait la garde d'initialisation du singleton
**et** on évaluait `getClock()` pour l'argument, alors que le diagnostic est
désactivé en exploitation. Passé en drapeau de namespace, avec le test remonté au
site d'appel.

### 3.6 Shifter — la ligne ordinaire, par segments

Pour chaque pixel, `renderGlueFrame` testait la date des écritures de palette, le bord, la fenêtre et cinq
cas rares. Sur une ligne ordinaire (une seule résolution, ni modèle de pixels, ni défilement coupé, ni Shifter
arrêté), rien ne change entre deux écritures de palette. La ligne se remplit alors en trois segments (bord,
fenêtre, bord), coupés à ces écritures. Les autres lignes gardent la boucle générale.

*Vector Rally* en course, STE, Mac M1, machine au repos, 2026-12-31 (`tools/libretro_game_bench.py`, trois passages) :
1,420 ms par trame émulée avant, 1,330 ms après (−6,4 %). Avec l'édition de liens du module :
[PGO et LTO du module libretro](#pgo-et-lto-du-module-libretro).

Mêmes pixels, avant et après les segments : 109 contenus sur 109 de la collection locale, et 141 comparaisons des logiciels étalons sur ST et
STE. Deux archives n'affichent rien ; un écart venait des dates d'extraction, corrigées le même jour.

### 3.7 Module libretro : optimisations mesurées sous Vector Rally et Obsession

Optimisations du cœur mesurées par le module libretro (Mac M1, PGO+LTO, *Vector Rally* v1.0 en course sur STE 1 Mio sous
EmuTOS 256 Kio FR, *Obsession* démo v1.1 sur STE 1 Mio sous TOS 1.62 UK). Récit de profilage et variantes écartées :
[archive](archive/LIBRETRO_MESURES_2026-12.md). Comparaison avec hatariB :
[LIBRETRO.md](LIBRETRO.md#vector-rally-en-course-ste--trame-face-à-hatarib).

- **Raccourci des lectures de mots en ST-RAM** : il traite les mots lus en ST-RAM ordinaire, dont les deux octets sont déjà
  validés par le décodage rapide du bus ; le 68000 met toujours à jour le bus de données et termine le cycle /UDS.
  *Vector Rally*, sept passes alternées de 120 trames : 1,0944 → 1,0441 ms par trame (−4,6 %) ; bureau GEM du ST, sept
  passes de 600 trames : 0,6724 → 0,6670 ms. Même vidéo, même PCM sur 150 trames, états identiques avant et après.
- **Palette du re-rendu convertie en ARGB à l'initialisation et à chaque écriture datée** (`Shifter::finishFrame`,
  `renderGlueFrame`) : à la révision `45805eb5`, `finishFrame` pesait 1 718 des 11 730 échantillons sous `retro_run`
  (14,6 %) ; 55 trames sur 120 portent neuf écritures de palette et re-rendent 114 816 pixels (417 µs en médiane, dont
  370 µs pour la boucle de production des pixels ARGB). Neuf passes alternées : appels avec re-rendu 1,3664 → 1,2655 ms
  (−7,4 %), moyenne sur 120 trames 1,1728 → 1,1257 ms (−4,0 %). Pixels de 150 trames, empreinte PCM et états identiques ;
  sept captures headless identiques à l'octet (Spectrum 512, overscan haut, scroll STE, trois variantes de Closure).
- **Boucle d'arbitrage du blitter sortie de `NeostMoira::sync`** (module de `84a9a60a`) : `sync` pesait 11,82–12,35 % en
  temps propre sous *Vector Rally* et 8,97–9,24 % sous *Obsession* (21,61–21,76 % et 18,47–19,04 % appels descendants
  inclus). Deux séries alternées de douze reprises, temps CPU du thread hôte : −2,95 à −1,64 % (*Vector Rally*), −1,84 à
  −1,27 % (*Obsession*). Retenue. Sur ARM64, le prologue de `sync` empile deux paires de registres au lieu de six. Pixels,
  PCM et états concordent ; traces datées concordantes sur STE, TT, Falcon et une cartouche Mega STE qui bascule de 8 à
  16 MHz.
- **Écartées** : échéance HBL/VBL calculée à l'avance en cycles CPU (−0,77 % et −1,32 %), décalage de conversion exprimé à
  partir du multiplicateur (−0,42 % et +0,15 %), lectures de mots du blitter par le raccourci ST-RAM (+0,20 %, +0,21 % ;
  +0,61 %, −0,84 %), test de faute évité sous 4 Mio sur ST/STE (−0,75 %, +0,03 % ; +1,09 %, −0,10 %) : écarts inférieurs
  aux variations entre passes.

Recette du banc (`tools/libretro_game_bench.py`, disque du dépôt) :
[LIBRETRO § Vector Rally en course (STE)](LIBRETRO.md#vector-rally-en-course-ste--trame-face-à-hatarib).

---

## 4. Gain cumulé du § 3 (ST, avant la 0.7.0)

Mesures à drapeaux de compilation **identiques** (`-O3 -g`), même machine :

| Charge | Avant | Après | Gain |
|--------|-------|-------|------|
| Boot TOS 1.62, 500 trames | 0,79 s | **0,49 s** | −38 % |
| Enchanted Land, 900 trames | 1,61 s | **1,04 s** | −35 % |
| Instructions (boot 300 trames) | 6 665 M | **3 987 M** | −40 % |

---

## 5. La recette de build : PGO + LTO

C'est le **plus gros gain unitaire de toute la campagne**, et il ne touche pas une
ligne de code d'émulation.

La boucle chaude de NeoST est l'interpréteur Moira : un branchement indirect sur
l'opcode, puis un très grand nombre de branches conditionnelles rarement prises.
Sans profil, GCC suppose les deux issues équiprobables. Avec, il range les blocs
pour que le cas fréquent tombe en séquence — moins de sauts pris, et surtout un
**cache d'instructions bien mieux utilisé**. Ce qui compte double sur un
Cortex-A72 (32 Ko de L1i, prédicteur modeste face à un cœur x86 de bureau).

| Variante | Boot 500 tr. | Enchanted Land 900 tr. |
|----------|--------------|------------------------|
| `-O3` seul | 0,495 s | 1,065 s |
| `-O3` + PGO | 0,40 s (**−20 %**) | 0,84 s (**−21 %**) |
| `-O3` + PGO + LTO | **0,325 s (−34 %)** | **0,715 s (−33 %)** |

Sur le Pi, tout passe par les scripts (les paquets de bureau, par `packaging/pgo_build.sh` :
[PGO et LTO des paquets de bureau](#pgo-et-lto-des-paquets-de-bureau)) :

```sh
packaging/raspberry/build_native_pi.sh --pgo            # sur le Pi (2 passes + LTO)
packaging/raspberry/build_native_pi.sh --pgo --install  # + /opt/neost
```

et la CI (`.github/workflows/pi-borne.yml`) le fait déjà pour l'artefact
`cortex-a72` : l'entraînement tourne sur le runner ARM64, pas sur le Pi.

Le parcours d'entraînement est `packaging/raspberry/pgo_train.sh`. Il couvre
volontairement plusieurs familles de charge (boot ST et STE, 50 et 60 Hz, haute
résolution monochrome, démos à retraits de bordure et musique YM, Spectrum 512,
blitter, son DMA, les auto-tests, bureaux TT et Falcon, démos Falcon à DSP, mixage du son) : **un profil trop étroit
est pire que pas de profil**, il fait déclarer « froid » du code qui ne l'est pas.

Chaque famille a une charge **publique** — EmuTOS (`etos192fr/us`, `etos256fr/us`, `etos512us`) et
disquettes et archives suivies par git (`disks/diskA.st`, `disks/etalons/` : No Cooper, Cuddly
Demos, `spec512_view`, `blitter_hog`, `dmasnd_poll`, démos Falcon) — que le script **exige** : moins
de `PGO_MIN_PUBLIC` réussites (défaut : toutes, voir `PUB_TOTAL` dans `pgo_train.sh`) et le build échoue. Les TOS Atari
et les jeux privés ne sont que des charges optionnelles, sautées en leur absence.

### Piège du PGO : profil GCC introuvable hors du dossier de build

GCC nomme chaque fichier `.gcda` d'après le **chemin absolu de l'objet compilé**.
Instrumenter dans `build-A` puis relire depuis `build-B` ne trouve **aucun
profil** — et `-Wno-missing-profile` (indispensable par ailleurs, pour les objets
du frontend GUI qui ne sont pas entraînés) rend l'échec **totalement silencieux** :
le binaire sort sans le moindre gain et sans le moindre message.

C'est arrivé pendant cette campagne : une première mesure annonçait « PGO = −4 % »,
qui n'était que du bruit. Les deux passes partagent donc désormais **le même
répertoire de build**, et les scripts **échouent** si aucun profil n'a été collecté
pour `Cpu68k`, `Bus`, `Shifter`, `Moira` et `Dsp56001`.

### PGO et LTO des paquets de bureau

macOS, AppImage x86_64 et aarch64 et Windows passent, depuis le 2026-12-10,
par `packaging/pgo_build.sh` (deux passes dans le même dossier, `pgo_train.sh` entre les
deux, échec si `Cpu68k`, `Bus`, `Shifter`, `Moira` ou `Dsp56001` n'ont pas de profil ;
`NEOST_PGO=0` pour un build simple). GCC range ses `.gcda` à côté des objets, clang dans
`<dossier>-profile/` ; la tranche x86_64 du binaire universel macOS s'entraîne sous Rosetta
quand il est là. Restent en `-O3` simple : la
page web (Emscripten) et l'APK (NDK clang), dont l'entraînement demanderait un navigateur ou un appareil. Le LTO seul se
passe d'entraînement et vaut −6 % sur ce Mac (clang). Web, essayé le 2026-12-19 (Emscripten 6.0.8, `-flto` sur tout,
démarrage de la Workstation dans Chrome) : 8,2 ms de wasm par trame contre 8,1, `.wasm` de 7,7 à 10,3 Mo, écarté
(résumé au CHANGELOG 0.7.9, « Démarrage accéléré de la Workstation : mesuré, et sans JSPI aussi », [archive](archive/CHANGELOG_0.7.md)). Restent l'APK,
et pour le web `-msimd128` (non essayé ; Safari ≥ 16.4 requis) : [TODO](../TODO.md), « PGO ou LTO pour la page web et l'APK ».

**Compilation guidée par profil + LTO, clang de macOS** (Apple clang 17, `-fprofile-generate`,
`llvm-profdata merge`, `-fprofile-use`, `CMAKE_INTERPROCEDURAL_OPTIMIZATION=ON`) :

| Charge (cycles) | Release | LTO seul | PGO + LTO, ancien parcours | PGO + LTO, parcours complété |
|---|---|---|---|---|
| Sonolumineszenz, banc | 32,01 G | −6,1 % | −6,6 % | **−26,4 %** |
| Beams, 4 500 trames (hors entraînement) | 65,85 G | — | −1,7 % | **−25,4 %** |
| TT, TOS 3.06, 900 trames | 10,71 G | — | −5,8 % | −22,1 % |
| Falcon, TOS 4.04, 900 trames | 7,58 G | — | −9,5 % | −27,9 % |
| STE, TOS 1.62, 900 trames | 3,66 G | — | — | −24,7 % |
| ST, TOS 1.04, 900 trames | 3,46 G | — | — | −22,9 % |

Empreintes d'état identiques à l'octet sur toutes les charges. L'« ancien parcours » est
`pgo_train.sh` avant le 2026-12-10, sans aucune charge TT ni Falcon : le profil des paquets Pi
déclarait froids le 68030 et l'interpréteur du DSP, et n'apportait au Falcon guère plus
que le LTO. Le parcours compte depuis ce jour-là le bureau TT, le bureau Falcon et trois démos
Falcon versionnées (Sonolumineszenz jusqu'à la trame 3 500, Lockup, Electric Night),
en 50 s sur ce Mac ; `Dsp56001` rejoint les profils exigés. Il a ensuite gagné deux charges de mixage du son
(`--sound-dump`), chemin que le GUI parcourt à chaque trame.
Mesures sur Apple Silicon avec clang : le gain sur Pi (GCC, Cortex-A72) n'est pas mesuré.
Essai local de `pgo_build.sh` (clang, M1) : Falcon TOS 4.04, 900 trames, 7,58 G → 5,51 G
cycles (−27 %), empreintes identiques. Les cycles sont ceux du processus (`/usr/bin/time -l`), banc du § 8.

### PGO et LTO du module libretro

L'optimisation à l'édition de liens du module libretro (`NEOST_LIBRETRO_LTO`, active avec Clang) s'ajoute à la ligne par segments du § 3.6 : le
buildbot de libretro compile sans profil.

*Vector Rally* en course, STE, Mac M1, machine au repos, 2026-12-31 (`tools/libretro_game_bench.py`, trois passages) :

| Module | Trame émulée | Écart |
|---|---|---|
| Avant | 1,420 ms | |
| Ligne par segments | 1,330 ms | −6,4 % |
| Et édition de liens | **1,256 ms** | **−11,5 %** |

Avec profil, `tools/build_libretro_pgo.sh` s'entraîne aussi, depuis ce jour, sur des démos ST, STE, TT et Falcon
(`tools/libretro_pgo_train.py`). Durée médiane d'un `retro_run`, trois passages, même code :

| Charge | Sans profil | Ancien entraînement | Nouveau |
|---|---|---|---|
| *Vector Rally*, STE (hors entraînement) | 1,253 ms | 1,044 ms | **1,025 ms** |
| *Beams*, Falcon (hors entraînement) | 2,621 ms | 2,470 ms | **2,280 ms** |
| *Sonolumineszenz*, Falcon | 3,689 ms | 3,455 ms | **3,108 ms** |
| *Lockup*, Falcon | 7,709 ms | 7,289 ms | **6,661 ms** |
| *Electric Night*, Falcon | 4,581 ms | 4,392 ms | **4,104 ms** |
| Bureau TT | 4,219 ms | 3,573 ms | 3,514 ms |
| Bureau Falcon | 1,740 ms | 1,421 ms | 1,426 ms |

Le module avec profil passe les 192 cas de `tools/run_libretro.py`.

Le paquet macOS du module sort de `tools/build_libretro_pgo.sh` depuis le 2026-12-03 (14 à 24 % par trame émulée, états
identiques au module -O3 ; le job n'a pas encore tourné en CI). Linux (GCC : `-fprofile-generate`/`-use`, ou passer le job
à clang) et Windows (MinGW) restent en -O3. Depuis le 2026-12-10, `packaging/pgo_build.sh` fait ce travail pour les paquets
de bureau (GCC et clang, contrôle des profils) : le réutiliser pour le module
([TODO](../TODO.md), « Module PGO+LTO : Linux et Windows »).

---

## 6. Ce qui reste sur la table

Le reste-à-faire est au [TODO](../TODO.md) § 9, « Points chauds du cœur ». Le profil final de la campagne du § 3 a été
mesuré avant la 0.7.0, et trois de ses quatre postes étaient dans Moira ou dans son enveloppe, que le cœur officiel a
remplacés : refaire le profil (§ 1) avant d'optimiser. [Tableau d'alors](archive/PERFORMANCE_CAMPAGNE_CALLGRIND.md)

---

## 7. Le 68030 du TT et du Falcon (2026-12-04)

**Mesure.** Sous charge variable (4 à 16 pendant la session), le temps mural ne vaut rien :
les A/B se font en **instructions retirées** de l'hôte (`/usr/bin/time -l`, Apple Silicon),
binaire de référence contre binaire modifié, sur les mêmes charges. Débit absolu au départ,
temps CPU utilisateur, charge ~4 : ST EmuTOS 192 600 trames 0,53 s (1 132 tr/s) ; TT
TOS 3.06 600 trames 4,62 s (130 tr/s) ; Falcon TOS 4.04 600 trames 2,93 s (205 tr/s) ; EPlay
(MP3 décodé par le DSP, 2 400 trames) 22,9 s (105 tr/s). Le 68030 coûte donc 5 à 9 fois un ST
au headless, et non ~3,5 comme estimé avant ce profil.

**Profil** (`sample` de macOS, 6 s de démarrage TT) : la boucle de trame et `Scheduler::runTo`
≈ 29 % (dont `Shifter::renderTtLine` 6 %, `neostUpdateIpl`), le cœur 64 % — PMMU
(`MMU030::translate`, `atcFind`, `atcTouch`) ≈ 7 %, caches (`ICache::fetch/fill`, `DCache`)
≈ 9 %, et **`Bus::busFault`/`busFaultNSlow`/`protectedBusCycle`/`cpuFastLimit` ≈ 9 %**. Le TT
tire ~18 000 événements par trame : Timer D des deux MFP (horloge des USART, ~4 650 chacun)
et générateurs de débit du SCC (~5 000 par canal). Les rendre paresseux changerait les
échéances sérialisées, donc l'état : écarté. Lecture d'EPlay : l'interpréteur du DSP
(`dsp56k_execute_instruction`, `dsp_calc_ea`, `dsp_ccr_update_e_u_n_z`, `postexecute_*`)
fait environ un tiers du temps ; non touché.

**Changements** (aucun octet d'état ni pixel : `--state-hash-every` sur ST, TT couleur et
mono, Falcon et EPlay, captures et WAV identiques avant/après ; `run_falcon_state.py --quick`,
`run_falcon_video.py --quick`) :

- `Bus::busFaultN` : sur 68030 il passait TOUJOURS par `busFaultNSlow`. Le raccourci du ST,
  étendu : ST-RAM peuplée au-dessus de `$800`, TT-RAM, lecture de la fenêtre ROM — premier
  et dernier octet compris, adresses brutes sous `$01000000` (normalisation identité).
- `Bus::cpuFastLimit` forcé en ligne (le profil le montrait appelé hors ligne).
- `Shifter::renderTtLine` : curseur, couleur tenue et profondeur en variables locales,
  boucle sans « hold » à part ; mêmes valeurs finales des membres sérialisés.

| Charge (instructions retirées) | Référence | Après | Écart |
|---|---|---|---|
| ST EmuTOS 192, 300 trames | 3,90 G | 3,91 G | +0,3 % |
| TT TOS 3.06, 300 trames | 27,54 G | 26,13 G | −5,1 % |
| Falcon TOS 4.04, 300 trames | 16,62 G | 16,03 G | −3,5 % |
| Falcon EPlay MP3, 2 400 trames | 214,08 G | 206,01 G | −3,8 % |

**En trames par seconde** (`run_perfbench.py --budget`, qui mesure aussi le TT et le Falcon
sous EmuTOS 512 Ko depuis ce jour ; 600 trames, meilleur de 3 ; Mac M-série, charge 8 à 11
pendant les quatre passes alternées) : TT 65 et 68 tr/s avant, 64 et 67 après (×1,07 à
×1,13 du temps réel à 60 Hz) ; Falcon 93 et 94 avant, 87 et 110 après (×1,45 à ×1,84) ; ST
270 à 316. Sous cette charge l'écart de 4 à 5 % ne sort pas du bruit : seul le compte
d'instructions le montre. La marge du TT sur ce Mac chargé est sous ×2 (« tenu sans marge »).

**Essayé et retiré** : sortie anticipée de `Scheduler::runTo` (une passe de moins quand une
seule source tire et que son rappel n'arme que des échéances futures). Exacte — contrôle
`nextDue_ == scanNextDue()` en dur pendant trois bancs, empreintes identiques — mais −0,8
point d'Ir sur le TT et +0,3 sur le ST : le suivi des modifications coûte presque ce qu'il
économise.

**Reste** : [TODO](../TODO.md) § 9 (interpréteur du DSP, points chauds du cœur, ordonnanceur et SCC).

## 8. DSP56001 : coût hôte du rattrapage et de l'interpréteur (Sonolumineszenz, 2026-12-10)

Charge : Sonolumineszenz 1.2 (Avena) sur Falcon030 RGB, EmuTOS 512 Kio, 4 Mio. Profil `sample` du GUI, 6 s vers la
trame 12 300 : émulation 66 % du fil principal, dont près de
la moitié revient au DSP56001, rattrapé par deux voies : le 68030 qui lit le port hôte
(`btst #7,$ffffa201` → `Bus::rdDsp` → `Machine::syncDsp`) et la lecture DMA de la matrice
(`Crossbar::slotDmaPlay` → `Dsp56001::runUntil`). La démo seule tient le temps réel avec une marge d'environ ×2 au pire
passage, build parallèle compris. Signalement d'origine (ralentissements rares dans le GUI, non reproduits) et passes
chronométrées sous charge : [archive](archive/PERFORMANCE_SONOLUMINESZENZ_2026-12.md).

**Recette.** Démo : `disks/etalons/falcon/sono1_2.zip` (empreinte dans
`tools/run_falcon_demos.py`), décompressée dans un dossier temporaire.

```sh
# Émulation seule : une ligne de sonde par trame, vidée à chaque ligne (Observe.hpp),
# horodatée à l'arrivée par un lecteur de stdout (perf_counter_ns).
./build/neost-headless roms/etos512us.img --machine falcon --mem 4m --monitor rgb \
    --no-disk --gemdos DIR/SONO1_2 --gemdos-ro --auto 'C:\SL1_2.PRG' \
    --keys-at 2000 " " --key-hold 10 --frames 18000 --probe-every 1
# GUI : neost.cfg isolé par XDG_CONFIG_HOME (machine=falcon, mem=4m, falcon_monitor=rgb,
# gemdos=DIR/SONO1_2, rewind=0), chaque trou du son signalé en --verbose.
XDG_CONFIG_HOME=CFG /usr/bin/time -l ./build/neost --verbose --auto 'C:\SL1_2.PRG' \
    --scancode-at 2000 39 --run-frames 15000
```

### Rattrapage du DSP : ce qui coûtait, ce qui a été allégé (2026-12-10)

**Banc.** État sauvé à la trame 11 000 de Sonolumineszenz (recette ci-dessus,
`--save-state`), puis `--load-state … --frames 1500 --state-hash-every 100` : 1 500 trames
de la partie la plus lourde, A/B en instructions retirées (bruit 0,03 %), empreintes et
capture finale comparées à l'octet.

**Compte** (compteurs provisoires dans `Dsp56001::runUntil`, retirés) : 32,1 millions
d'appels pour 248 millions d'instructions DSP, soit **7,7 instructions par appel** ; un
million d'instantanés de boucle d'attente, 52 000 sauts. Le DSP calcule vraiment ; le
68030 l'interroge en boucle par le port hôte, et chaque lecture le rattrape de quelques
instructions. Le coût fixe d'un appel compte donc autant que l'interpréteur.

**Changements**, aucun octet d'état ni pixel modifié :

- `Bus::mmioSlotFor` : index de rang par adresse sur `$FF8000-$FFFFFF` (32 Kio, rebâti au
  changement de modèle) au lieu du parcours des 21 lignes de la table ; le port hôte du DSP
  en était la dernière. Équivalent parce que les plages sont disjointes par profil
  (`mmioTableDisjoint`, qui vérifie aussi que le rang tient sur un octet).
- `Machine::dspCycleAt` : quotient et reste par incrément depuis la date précédente, et
  ⌊r × 32 MHz / hz⌋ par l'inverse de la fréquence avec une correction ; division gardée sans
  `__int128`. Équivalence vérifiée hors banc sur 84 millions de cas (tous les restes, pas,
  sauts, retours, grandes valeurs, trois quartz).
- `Dsp56001::runUntil` : les deux instantanés de boucle d'attente (~1,8 Kio) passent de la
  pile au cœur (plus de cadre de pile ni de garde à chaque appel) ; exécution normale sans
  passer par `stepOne`.
- `dsp56k_execute_instruction` : hors REP, l'avance du PC et le test de fin de boucle DO
  sont en ligne (`dsp_postexecute_do_end` seul hors ligne) ; `dsp_postexecute_interrupts`
  n'est appelé que dans le pipeline d'interruption ou avec une interruption levée,
  autorisée et démasquée.

| Charge (instructions retirées) | Avant | Après | Écart |
|---|---|---|---|
| Sonolumineszenz, 1 500 trames depuis la trame 11 000 | 171,2 G | 158,4 G | −7,5 % |
| Lockup (TOS 4.04, 4 200 trames) | 383,8 G | 362,6 G | −5,5 % |
| Beams (TOS 4.04, 4 500 trames) | 346,9 G | 333,3 G | −3,9 % |
| Electric Night (TOS 4.04, 4 800 trames) | 248,3 G | 246,3 G | −0,8 % (−0,4 % de cycles), remesuré le 2026-12-10 : la première mesure (242,8 → 242,5 G, −0,1 %) portait sur l'écran d'alerte, la démo ne démarrant pas (archive Atari extraite par `unzip` en mode 000) ; refaite avec `cmake -E tar`, binaires de `79bef1a7` et `56333c1a`, tunnel 3D visible à la trame 4 800 |
| Bureaux Falcon, TT, STE, ST (1 200 trames) | — | — | 0 à −0,3 % |

Empreintes d'état identiques sur les huit charges (Electric Night remesuré démo démarrée : 16 empreintes identiques). Temps processeur du banc Sonolumineszenz :
15,5 s avant, 12,7 s après (Mac chargé, indicatif).

**Reste** : [TODO](../TODO.md) § 9 (interpréteur du DSP, ordonnanceur et SCC).

### Interpréteur du DSP : où part le temps, pistes éliminées (2026-12-10)

**Mesure.** Les cycles du processus (`/usr/bin/time -l`, « cycles elapsed ») et non plus les
instructions retirées : le rapport instructions / cycles du banc est d'environ 5, et un
changement peut baisser l'un et monter l'autre. Bruit à charge 2 : 0,06 % sur trois passes.
Référence du banc Sonolumineszenz (1 500 trames depuis la trame 11 000) : 32,01 G cycles.

**Où part le temps** (profil `sample`, temps inclusif par trame) : `Dsp56001::runUntil`
44 %, dont 38,6 % appelés par les lectures du 68030 sur le port hôte ; le 68030 lui-même
environ 30 %. Dans le DSP, la boucle de `runUntil` et `dsp56k_execute_instruction` font
près de la moitié, les gestionnaires (`dsp_calc_ea`, `dsp_pm_*`, `read_memory`,
`dsp_write_reg`, CCR) l'autre. Environ 57 cycles par instruction DSP, sans calage
notable : le coût est le nombre d'instructions de l'interpréteur.

**Histogramme des instructions DSP** (compteurs provisoires, retirés) : `jclr #n,x:$FFE9,*`
(attente sur HSR, boucle sur elle-même) 18,6 % ; `move` en mouvement parallèle 12,7 % et
7,6 % ; une boucle `cmp`/`tcc` 6,9 % chacune. Le 68030 lit RXL 10 millions de fois et
écrit 2 millions de fois sur 1 500 trames : un échange mot à mot, des attentes de
quelques tours seulement.

**Pistes éliminées** (état identique à chaque fois, gain nul ou négatif) :

| Essai | Résultat |
|---|---|
| Détection des boucles d'attente conservée d'un appel à l'autre (compteur d'entrées extérieures du DSP) | +5,4 % d'instructions : 21 millions d'instantanés pour 3 millions de boucles confirmées, chacune servie une fois |
| Saut ciblé de `jclr/jset #n,x:pp,*` sans instantané | 15,9 millions d'itérations évitées, −0,9 % de cycles seulement : une itération coûte peu, la comptabilité ajoutée à chaque instruction presque autant |
| Prise d'instantané hors ligne (prologue de `runUntil` allégé) | −0,4 % d'instructions mais +0,3 à +0,6 % de cycles (agencement du code) |

**Gardé** : cache de `Crossbar::nextEvent()` (le minimum des dates des trois domaines,
invalidé par `reconfigure`, un créneau servi, une remise à zéro ou un chargement d'état) ;
`runTo` ne cherche plus le domaine que si un créneau est échu. −0,8 % de cycles.

Avec profil et édition de liens, ce banc passe de 32,01 G à −26,4 % de cycles :
[PGO et LTO des paquets de bureau](#pgo-et-lto-des-paquets-de-bureau).

### Émulation du DSP du Falcon : coût hôte avec saut des attentes, pas à pas et DSP occupé

Mesure retirée de [FALCON_BRINGUP § Port hôte vu du 68030](FALCON_BRINGUP.md#port-hôte-vu-du-68030). Coût mesuré sur
3000 trames (50 s émulées) avec TOS 4.04, 4 Mio et sans disque, en headless, sur un Mac 8 Go chargé par d’autres agents :

| Configuration | Durée |
| --- | ---: |
| Sans DSP | 9,7 à 10,8 s |
| DSP avec saut des attentes | 9,7 à 9,9 s |
| DSP pas à pas | 14,6 à 16,4 s |
| Programme DSP occupé en continu | 13,3 s (au lieu de 10,4 s) |

## 9. BadMooD 2.01 dans Hangar, NeoST face à Hatari (2026-12-10)

Le banc POSIX démarre le même exécutable Falcon030 dans E1M1, sur TOS 4.04,
14 Mio de ST-RAM, en VGA 16 bits. Le départ est la salle du bassin, face au pilier.
Le scancode droit reste enfoncé pour faire tourner la caméra sur place. L'installation
utilisée avait la vue 9, les deux niveaux de détail à 0, les ajustements VGA à 0
et la musique logicielle active. Le DSP est émulé dans les deux cas. BadMooD active
la PMMU dans NeoST (TC = 80F04445). Dans Hatari, la MMU est coupée pour obtenir
la scène, le rendu étant resté noir avec elle. Le cas documenté par Hatari pour
les versions antérieures figure dans son catalogue de compatibilité, entrée Bad Mood.

Depuis la racine, fournir l'installation privée complète du jeu, le WAD du joueur
et le cache BMC de la distribution. Le dossier de sortie doit être neuf.

```sh
python3 tools/run_perfbench.py --badmood disks/st/BADMOOD build/mesure-hangar
python3 tools/inspect_badmood.py build/mesure-hangar --cpu
```

La première commande prépare des copies locales et deux états en jeu. Vérifier la
salle de départ dans les deux captures. Chaque exécution chronométrée comprend le
lancement du processus, la restauration de son état, 3 600 VBL et sa sortie. Le boot
du TOS et le chargement du niveau ont lieu avant les mesures. NeoST mélange le son à
48 kHz vers le périphérique nul. Hatari utilise les pilotes SDL vidéo et audio factices,
sans saut de trame. Les chemins de sortie des deux moteurs diffèrent. `times.json`
conserve les commandes, les versions, les empreintes des fichiers, le temps monotone,
le temps CPU utilisateur + système et la charge moyenne à une minute avant chaque passe.
La seconde commande nécessite Pillow et FFmpeg. Elle conserve les CSV par trame et les
compteurs dans `observations/`, puis libère les captures et traces temporaires.

### BadMooD Hangar : débit hôte de NeoST et de Hatari sur Mac M1

Apple M1, macOS 15 (Darwin 24), binaires Release locaux. NeoST 0.7.5,
identité de build `30fdd1affe4e+1c3f0c53`, SHA-256 commençant par `89a3750a149a29`.
Hatari 2.6.1-devel, révision `36a8acf0`, SHA-256 commençant par `7e58cbd48c629a`.
Exécutable du jeu `a6b25c562ddf1b`, configuration `a284e30c7d5d5f` (préfixes SHA-256).
Les autres travaux du Mac sont restés actifs. L'ordre des deux processus s'inverse
à chaque paire.

| Paire | NeoST, s écoulées | Hatari, s écoulées | NeoST, s CPU | Hatari, s CPU |
|---|---:|---:|---:|---:|
| 1 | 17,66 | 20,36 | 17,43 | 20,32 |
| 2 | 17,62 | 20,31 | 17,38 | 20,25 |
| 3 | 17,43 | 20,13 | 17,40 | 20,07 |
| 4 | 44,63 | 33,78 | 30,15 | 26,42 |
| 5 | 27,41 | 23,70 | 23,75 | 23,64 |
| **Médiane** | **17,66** | **20,36** | **17,43** | **20,32** |

Rapport des débits médians pour 3 600 VBL, **1,153 en faveur de NeoST**.
Le classement s'inverse sur les deux dernières paires. La charge moyenne au
départ des processus allait de 2,1 à 10,9. La cible de 1,20 reste ouverte.
Ce résultat concerne les binaires cités et le temps Falcon simulé sur ce parcours.

En lecture cadencée, une passe GUI NeoST antérieure a présenté 720 rafraîchissements
environ en 11,97 s entre deux captures. Le journal signale un manque de données audio
sur l'ensemble du lancement. Une passe cadencée Hatari de 720 VBL a pris 12,13 s,
démarrage du processus inclus, avec un avertissement audio. Ces fenêtres de mesure
différentes ne classent pas la régularité des deux interfaces.

### BadMooD Hangar et port hôte du DSP : temps invité

Sur ce parcours, NeoST présente moins d'images par seconde invitée que Hatari (30 changements de tampon VIDEL contre 45
sur 240 intervalles VGA le 2026-12-10 ; 407 sur 3 600 depuis, tableau de [BadMooD 2.01 sur DFB1 à 50 MHz](#badmood-201-sur-dfb1-à-50-mhz)). Ces mesures ne sont pas un
débit hôte et ont quitté ce document :

- état livré du port hôte (coût par octet, largeurs du `MOVE`, recouvrement du flux, variantes écartées, incertitude
  restante et ce qui la trancherait) : [FALCON_BRINGUP § Port hôte vu du 68030](FALCON_BRINGUP.md#port-hôte-vu-du-68030) ;
- bande passante de la ST-RAM en True Color, que Hatari ne réduit pas : [HATARI_DIVERGENCES § 17](HATARI_DIVERGENCES.md#bande-passante-de-la-st-ram-en-true-color--nembench-21-écart-voulu-ne-pas-réaligner) ;
- relevés datés (cadence de Hangar, contre-épreuve sans MMU, DSPBench, Warum mot par mot, BUS030, Nimbench) :
  [archive](archive/PERFORMANCE_PORT_DSP_2026-12.md).

### Correction des écritures vers le DSP du Falcon de série : relevés du modèle précédent à cinq horloges par octet

Relevés du modèle précédent du port hôte (cinq horloges par octet), retirés de
[FALCON_BRINGUP § Port hôte vu du 68030](FALCON_BRINGUP.md#port-hôte-vu-du-68030), qui tient le modèle livré. Relevés
historiques, en Tc du DSP (32 MHz) par mot :

| Rafale | 68030 avant | 68030 après | DSP | Hatari a03cd7c3 |
| --- | ---: | ---: | ---: | ---: |
| `move.l (a0)+,$ffffa204.w` + `dbra` (Warum, Autowaschen) | 28 | 56 | 30 (ROM de bootstrap) | 120 |
| `move.w (a2)+,(a3)` en cache (Warum, Autowaschen) | 24 | 28 | 26 (P:$25A8) | — |
| `move.w (a1)+,(a3)` (Hmmm) | 16 / 28 | 28 / 40 | 20 | 23 / 40 |

Hatari : profileur, horloges du 68030 relevées sur Hmmm, Warum et UNGTO.PRG ; il simule le chargement par la ROM de
bootstrap au lieu de l'exécuter.

## BadMooD 2.01 sur DFB1 à 50 MHz

Trois démarrages indépendants sous EmuTOS 512 Kio, 14 Mio de ST-RAM, DSP
à 32 MHz, MMU et caches actifs. Le banc lance Hangar avec Ultimate Doom,
maintient la rotation à droite et relève l'adresse du tampon VIDEL à chaque
VBL. Les 3 600 observations couvrent 60,043 secondes émulées. Les réglages
sont communs aux trois exécutables officiels (screenblocks 9, détails X/Y 0,
vga_refresh_tweaks 0, music_replay_mode 1). Chaque changement de tampon
compte pour une image présentée par le jeu.

| Profil NeoST et exécutable BadMooD | Changements | Images/s | Rapport au Falcon de base |
|---|---:|---:|---:|
| Falcon030 16 MHz, version de base | 407 | 6,78 | 1,00 |
| DFB1 50 MHz, 64 Mio locaux, ombrage CPU | 791 | 13,17 | 1,94 |
| DFB1 50 MHz, 64 Mio locaux, variante DSP | 731 | 12,17 | 1,80 |

Reproduction depuis la racine du dépôt, avec le lecteur de test préparé et
le complément accélérateur de BadMooD 2.01 :

```sh
python3 tools/bench_badmood_dfb1.py build/badmood-bench/mesure/C build/badmood-bench/BM201_accel.zip build/dfb1/validation --frames 3600
```

Le fichier results.json conserve les empreintes des trois exécutables, de la
ROM et de la configuration. Les vitesses mesurées décrivent le temps invité
dans Hangar. Une comparaison directe sur une carte DFB1 physique reste à faire.
Dans un essai indépendant sous DSPBench 3.0b, MMU désactivée sur le profil
DFB1, les transferts 16 bits donnent 1,826 Mo/s du DSP vers la ST-RAM et
1,806 Mo/s en sens inverse. Le test de rafale reçoit les 200 mots dans l'ordre.

## Recouvrement des instructions du 68030

Juges : [GEMBench 6](FALCON_BRINGUP.md#gembench-6), [NemBench et CoreMark sur le fer](HARDWARE_SOURCES.md), CoreMark du TT
à la section suivante. Écarts restants : [TODO](../TODO.md) § 10.

Colonne « Fer » des deux tableaux. GEMBench 6, [A] rapporté : exxos, `SETS/TT16MED.GB6` (TT, « Ran from ALT-RAM ») et
`SETS/FALCON30.GB6` (Falcon) de `GB608B31.zip`, SHA-256 `a1c75dd2…`. NemBench 2.1, [A] tiers : Xerus, Falcon sur RGB en
68030 à 16 MHz ([atari-forum p=212022](https://www.atari-forum.com/viewtopic.php?p=212022)) ; il dit sa machine modifiée
(p=212101, même fil) et la même série contient des essais en 68060.
CoreMark : Arthur (6,49 et 5,12, message n° 50) et Christian Zietz (6,35, 3,17 et 5,38, message n° 79) ; 8,70 est la ligne
« TT, ran from ST-RAM » du tableau de Christian Zietz ([messages cités](HARDWARE_SOURCES.md#coremark--scores-de-machines-de-série)).
DSPBench 3.0b : dml, Falcon de série
([exxosforum t=8042](https://www.exxosforum.co.uk/forum/viewtopic.php?f=112&start=90&t=8042)).
Pour CoreMark et DSPBench, auteurs et valeurs sont recopiés de l'en-tête de `tools/run_coremark.py` (messages lus le
2026-12-28) et de l'[archive du port du DSP](archive/PERFORMANCE_PORT_DSP_2026-12.md) : le dépôt n'a pas de copie des messages,
et cette attribution reste [E] tant qu'ils n'ont pas été rouverts.

[B] MC68030 User's Manual, 3e éd., § 11.3.4 : le début d'une instruction s'exécute pendant que la précédente finit son écriture.
Le gain vaut le plus petit de la tête de l'une et de la queue de l'autre, attentes d'écriture comprises (§ 11.5, règle 3a).
Depuis le 2026-12-28, NeoST le retire après chaque instruction servie par le cache d'instructions (`src/core/Overlap030.hpp`).

| Juge ([A] rapporté) | Fer | Avant | Après |
|---|---:|---:|---:|
| CoreMark, Falcon 16 MHz, ST haute, VGA (it/s) | 6,49 | −8,0 % | −5,5 % |
| CoreMark, Falcon 16 MHz, 256 couleurs, VGA | 5,12 | −6,2 % | −4,3 % |
| CoreMark, Falcon 16 MHz, 16 couleurs, RGB 640 × 200 | 6,35 | — | −4,9 % |
| CoreMark, Falcon 8 MHz, 16 couleurs, RGB 640 × 200 | 3,17 | — | −5,1 % |
| CoreMark, Falcon 16 MHz, True Color, RGB 640 × 200 | 5,38 | — | −2,0 % |
| CoreMark, TT, TOS 3.06, ST-RAM | 8,70 | −3,9 % | −2,9 % |
| GEMBench 6, TT avec caches, essais à 2 % près | 15 | 3 | 8 |
| GEMBench 6, TT avec caches, fenêtres GEM | 5,90 s | +20,7 % | +0,3 % |
| GEMBench 6, TT avec caches, Blitting | 3,64 s | −3,7 % | −13,5 % |
| GEMBench 6, Falcon, VDI Graphics | 10,72 s | +2,9 % | +0,4 % |

Le score CoreMark publié à 8 MHz (3,17 en 16 couleurs, [A] rapporté) est à −5 % en RGB 640 × 200, comme les quatre
modes à plans à 16 MHz. Le relevé ne nomme pas le moniteur. RGB est déduit de cet accord [F] : en VGA 640 × 480,
l’écart serait de −13 %. Tranché par le même essai avec le mode vidéo noté.

Depuis le 2026-12-31, une copie de mémoire à mémoire recouvre l'instruction suivante si celle-ci ne commence pas par lire la
mémoire, car le bus est pris. Une écriture qui recouvre toute une instruction entame aussi la suivante ([B] même manuel, p. 11-15).

| Juge ([A] rapporté) | Fer | Avant | Après |
|---|---:|---:|---:|
| NemBench, Falcon mono, copie | 3,336 Mo/s | 3,159 | 3,336 |
| NemBench, Falcon True Color, copie | 2,501 Mo/s | 2,402 | 2,526 |
| DSPBench 3.0b, mots vers le DSP | 2,343 Mo/s | −2,8 % | −2,0 % |
| DSPBench 3.0b, mots du DSP | 2,758 Mo/s | −0,4 % | −0,8 % |
| CoreMark, Falcon 16 MHz, ST haute | 6,49 | −5,4 % | −4,9 % |
| CoreMark, Falcon 16 MHz, True Color | 5,38 | −2,0 % | −0,9 % |
| GEMBench 6, Falcon, GEM Dialog Box | 9,365 s | −2,0 % | −2,2 % |
| GEMBench 6, TT avec caches, VDI Enquire | 8,800 s | −3,2 % | −4,8 % |
| GEMBench 6, TT avec caches, Blitting | 3,640 s | −13,5 % | −15,0 % |

La copie de NemBench a choisi le recouvrement de `MOVE.L (An)+,(An)+` : une horloge, celle du manuel sans attente
([B] MC68030 UM § 11.3.4), entre 0 (−5,3 %) et 2 (+5,4 %). La même horloge vaut pour les deux modes, et le TT ne bouge pas.
En lecture et en écriture, NemBench reste un juge indépendant : aucun de ces temps n’a servi au réglage.

Une copie qui lit le port du DSP n'en ouvre pas [F] (tranché par un relevé d'AS et de DSACK d'un Falcon pendant cette boucle). Sonolumineszenz lit ses pixels sans poignée de main, par `MOVE.W (A1),(A3)+` et
`DBRA`, d'une boucle DSP de 32 Tc par mot : ces deux instructions durent donc au moins 16 horloges sur le fer. Recouvertes, elles en
prenaient 14 et la démo se figeait. Compter la queue sans ses attentes pour toutes les copies la sauve aussi, mais Enraged redevient blanc.

Les écarts du TT se creusent : la queue de ses écritures reste à revoir. `MOVEM` vers la mémoire n'ouvre pas de recouvrement [F] :
l'essai RAM de GEMBench passerait de −1,5 à −4,1 %. Tranché par la durée d'une boucle de `MOVEM` vers la ST-RAM chronométrée sur un Falcon ou un TT. Écart restant sur CoreMark dans les modes à plans : [TODO](../TODO.md) § 10, « CoreMark du Falcon ».

## CoreMark du TT030 en ST-RAM

Avant la correction des immédiats du 11 décembre, sous EmuTOS 512 US, TT 4 Mio, le cas `tt-stram` donne 9,932 it/s. Avec
la même ROM et un lecteur C: GEMDOS, lancer le `!RUNME.TOS` de
l’archive avec son `AUTOEXEC.BAT` donne 9,914 it/s (110 itérations,
2 219 ticks, CRC validés). Le lanceur officiel explique moins de 0,02 it/s
sur les 1,23 it/s qui séparent le banc du relevé de 8,70 sur TT sans Storm,
cache activé. [Configuration publiée](HARDWARE_SOURCES.md#coremark--scores-de-machines-de-série)

Avec le lanceur du banc, ajouter `--trace-from 600 --trace trace.txt
--regs030` et ramener `--frames` à 601. Sur les 73 023 instructions de
cette trame, 23 490 appartiennent à la boucle $14692–$1469C qui inverse
les liens de la liste. Chaque tour lit puis réécrit le mot long en (A2)
et branche sur le lien suivant. CACR vaut $3111 dans la boucle. Cette
fenêtre localise des accès dépendants que le débit linéaire de NemBench
ne mesure pas. Leur fréquence dans la trace ne donne pas leur coût sur
le matériel. Le contrôle `python3 tools/run_nembench.py --only tt --strict`
donne 7,876 Mio/s en lecture et en écriture et 3,947 Mio/s en copie.


Sur la même ROM TOS 3.06 UK, avant correction, le lancement depuis le bureau
(`--auto COREMARK.TOS`) donne 9,852 it/s contre 8,065 avec `--auto !RUNME.TOS`.
Dans la boucle de multiplication de matrice, le premier MOVE est à $17CFC
dans le premier cas et à $1EF56 dans le second. Le code commence donc sur
deux alignements différents et CACR vaut $3111 dans les deux traces.
Le lancement officiel depuis une disquette FAT12 native donne 8,073 it/s.
Changer de lanceur change aussi le placement des données.

Le chronométrage des immédiats vers Dn du MC68030 ([B] MC68030 User's Manual, 3e éd., § 11.6.2 et 11.6.9,
p. 11-28 et 11-42, `extern/datasheets/MC68030_UM_3ed_1990.pdf`, SHA-256 `ec2a2e6c926e4337…`)
donne désormais 9,830 it/s sous EmuTOS et 7,997 sous TOS 3.06 UK avec
le lanceur officiel. Le score publié de 8,70 se trouve entre les deux.
La ROM et les adresses du programme et de ses données sur le TT mesuré
restent inconnues. Rejeu des deux parcours et contrôle du débit linéaire :

```sh
python3 tools/run_coremark.py --only tt-stram,tt-stram-tos306
python3 tools/run_nembench.py --only tt --strict
```

Sur TT, les transferts successifs d’une même instruction se placent désormais
sur la grille ST-RAM en incluant les horloges que le cœur facture en fin
d’instruction. Dans la trace, le second accès prend 16 horloges contre 18
auparavant. La phase de la grille reste une hypothèse [F]. Les deux parcours
ci-dessus donnaient alors 9,923 et 8,097 it/s. NemBench conserve 7,876 Mio/s
en lecture et en écriture et 3,947 Mio/s en copie.

Pour isoler le placement, deux lancements directs depuis C: sous TOS 3.06 UK,
avant cette correction, ne différaient que par la taille conservée par
`Mshrink` dans le parent. Avec 1 024 puis 1 026 octets, les scores étaient
7,997 et 9,760 it/s. Dans la boucle de liste, A2 passait de 2 à 0 modulo 4,
avec le même CACR ($3111) et les mêmes CRC. Cela établit la sensibilité de
NeoST au placement. Son amplitude sur un TT réel reste à mesurer.

Pour reproduire la comparaison sur matériel, créer les deux disquettes avec
`python3 tools/run_coremark.py --tt-placement-disks build/tt-placement`.
Démarrer chaque image depuis A: avec TOS 3.06 UK, 4 Mio de ST-RAM, sans
TT-RAM, dans le même mode vidéo et avec les mêmes caches. Les deux images
diffèrent d’un octet et exécutent le lanceur officiel de CoreMark. Relever
les itérations/s et les CRC à la pause finale. Avec ce démarrage depuis A:
après la correction des créneaux, les scores étaient de 9,892 et 8,103 it/s,
avec validation de CoreMark dans les deux cas.

Les durées de CMP, CMPA, JSR, BSR et RTS dans les modes utilisés par le
banc ont ensuite été revues d’après le manuel Motorola ([B] même manuel, § 11.6, p. 11-24 et suivantes).
Sous TOS 3.06 UK, les disquettes natives contenant le binaire original
donnent **9,955 et 8,151 it/s**. Les deux parcours du banc depuis C:
donnent 9,982 sous EmuTOS et 8,145 sous TOS 3.06 UK.

### CoreMark et NemBench : valeurs non datées retirées de REFERENCE_LADDER

Ces valeurs de NeoST figuraient dans la table des verdicts de [REFERENCE_LADDER](REFERENCE_LADDER.md) (lignes
`run_coremark.py` et `run_nembench.py`), qui ne garde que la source [A], la tolérance et le lien. ⚠ Elles ne sont pas
datées et diffèrent d'autres relevés : leur rang dans l'historique n'est pas établi. Pour le départager, relancer les
bancs, ce qui n'a pas été fait lors de leur transfert ici.

- **CoreMark du TT.** Les deux parcours du banc sous EmuTOS et TOS 3.06 UK donnent respectivement 10,225 et 8,274 it/s,
  contre le score TT de 8,70 ([A] tiers, Christian Zietz et contributeurs du wiki, `d9272da`, ST-RAM et cache actif ; TOS,
  placement et CACR du relevé inconnus). ⚠ Diffère des valeurs successives de cette section (de 9,830 et 7,997 à 9,982 et
  8,145 it/s) et de celles du [TODO](../TODO.md) § 10, « Écart CoreMark du TT en ST-RAM » (10,554 et 8,449, soit les
  −2,9 % du tableau du recouvrement des instructions, après le 2026-12-28) : à départager par
  `python3 tools/run_coremark.py --only tt-stram,tt-stram-tos306`.
- **NemBench.** Lecture, écriture et copie en ST-RAM, en Mio/s, mesurées par le programme de Douglas Little. Sur TT :
  7,934 / 7,934 / 3,962 (référence 7,867 / 7,867 / 3,947, [A] tiers, dexterslab, TT à 32 MHz,
  [atari-forum t=17970](https://www.atari-forum.com/viewtopic.php?t=17970), p=155683). Sur Falcon : 5,425 / 6,673 / 3,336 en 2 couleurs et
  4,161 / 5,048 / 2,526 en True Color (RGB 640 × 400), soit des rapports de 0,767 / 0,756 / 0,757 ; sur la machine de Xerus
  il vaut 0,748 à 0,751 ([A] tiers, Falcon en 68030 à 16 MHz sur RGB, machine modifiée selon son auteur, [atari-forum p=212022](https://www.atari-forum.com/viewtopic.php?p=212022)). Sur Falcon, les deux copies (3,336 et 2,526) sont celles du tableau du 2026-12-31 dans
  [Recouvrement des instructions du 68030](#recouvrement-des-instructions-du-68030) ; les débits 5,679 / 6,898 / 3,280 et
  4,742 / 5,461 / 2,634 de [HATARI_DIVERGENCES § 17](HATARI_DIVERGENCES.md#bande-passante-de-la-st-ram-en-true-color--nembench-21-écart-voulu-ne-pas-réaligner)
  datent du 2026-12-10. ⚠ Sur TT, diffère de 7,876 / 7,876 / 3,947 (ci-dessus et [TODO](../TODO.md) § 10), sans date pour
  les ranger : à départager par `python3 tools/run_nembench.py --strict`.

### CoreMark TT : influence de la pile et des données

Les huit disquettes créées par
`python3 tools/run_coremark.py --tt-layout-probes build/tt-placement`
croisent les deux tailles du lanceur avec deux positions de la pile et deux
positions du bloc de travail. À adresse de code fixe, le démarrage de la
libc peut réserver deux octets de plus sous SP. Les relais de
`portable_malloc` et `portable_free` réservent quatre octets de marge et
décalent de zéro ou deux octets le pointeur utilisable. Ces changements
interviennent en dehors de la région chronométrée. Chaque variante vérifie
les CRC du benchmark. Démarrage depuis A:, même configuration que ci-dessus.

| Déplacement par rapport au témoin du lanceur | 1 024 octets (it/s) | 1 026 octets (it/s) |
| --- | ---: | ---: |
| Aucun | 9,955 | 8,151 |
| Bloc de données de deux octets | 9,418 | 8,547 |
| Pile de deux octets | 8,574 | 9,358 |
| Pile et données de deux octets | 8,175 | 9,879 |

Dans la boucle de liste, la trace retrouve `MOVE.L (A2),D1` à $1DF94
pour le premier lanceur et à $1DF96 pour le second. CACR vaut $3111 dans
les huit cas. Sur les témoins, A7 et A2 valent tous deux 0 modulo 4 dans
la première colonne, 2 modulo 4 dans la seconde. La sonde de pile change
uniquement l’alignement d’A7, celle de données uniquement celui d’A2.

La pile explique la plus grande variation à code fixe dans les deux colonnes.
En compensant à la fois la pile et le bloc de données du second lanceur,
la différence avec le premier témoin passe de 1,804 à 0,076 it/s.
Motorola documente les transferts supplémentaires d’un mot long à cheval sur
deux entrées ([B] même manuel, § 6.1.2, p. 6-6, et fig. 6-10, p. 6-15). Ces durées sont des mesures de NeoST.
Les mêmes comparaisons sur un TT à 32 MHz permettraient de vérifier leur
amplitude indépendamment de la configuration du score publié de 8,70.

## 10. NeoST Workstation : la RAM rapide du 68040 (2026-12-18)

**Charge.** Falcon030 avec 68040 générique à 32 MHz, 14 Mio de ST-RAM et 64 Mio de RAM rapide,
FreeMiNT, XaAES et fVDI sur IDE (`--fvdi --nf-ethernet`), EmuTOS 512 Ko US. Deux scénarios :
le bureau au repos (trames 2000 à 3000) et une fenêtre ouverte puis glissée (script de souris,
trames 2300 à 4000). Avant : 105 trames/s au headless (×1,75 le temps réel), le même en
800×600, 1440×900 et 1920×1080 ; sur le web, ~17 ms de wasm par trame à 60 Hz.

**Profil d'avant** (`sample`, glisser de fenêtre) : 61 % du temps dans le chemin d'un accès mémoire, car seule la ST-RAM avait
un raccourci. Chaîne d'appels traversée et tête du profil : [archive](archive/PERFORMANCE_FASTRAM_68040_2026-12.md).

**Changements** (aucun cycle, aucun octet d'état) :

- `Bus::fastRamSpan` : un accès dont TOUS les octets tombent dans la RAM rapide posée, sur
  l'adresse brute (la normalisation y est l'identité : TT et 68040 ne replient que sous
  $01000000 et au-dessus de $FF000000 ; DFB1 de 64 ou 128 Mio, puissance de deux, banques
  spéciales hors plage). `Bus::read*`/`write*` y lisent et écrivent le tableau directement.
  Fermé carte de chaleur attachée (`fastMask_`), et pour les écritures 16/32 bits quand le
  crochet `NEOST_WATCH` est armé. Accès à cheval sur la fin, hors de la RAM ou sur un miroir
  du DFB1 (mot à $0EFFFFFF sous 64 Mio, dont le second octet se replie en $000000) : chemin
  complet.
- `NeostMoira::fastRamCpu` : sur ce même accès, saute `busFaultN` (sa propre sortie RAM rapide
  rend faux), les branches Mega STE et port hôte du DSP, `card040Cycle` (vide pour la région
  TtRam) ; garde `bus030Cycle` sur le 68030, `latchDb` et `udsDone` dans le même ordre ;
  fermé quand `NEOST_BUS_DIAG` est armé. Puis `Bus::fastRamRead*`/`fastRamWrite*` : la même
  lecture gros-boutiste, sans refaire les tests de `Bus::read16` (qui restait 8,8 % du profil).
  Les watchpoints du débogueur sont testés par Moira avant l'adaptateur : inchangés.
- Coûts fixes : `falconDspHost` préfiltre les 24 bits bas de l'adresse brute avant de
  normaliser ; `bus030Cycle` calcule la région une fois pour `bus030Wait` ; `busFaultN` du
  68030 teste la RAM rapide avant de calculer la fin de la ST-RAM.
- Portes d'entrée : l'adresse (>= $01000000) et `bus030` d'abord, la taille de la RAM rapide
  avant `wide32()`. Sans elles, le ST nu payait +1,6 % d'instructions retirées.

**Gardes.** `testFastRamFastPath` (`tests/fastram_fastpath_logic.cpp`, dans `neost-selftest`) compare le chemin court au
chemin complet sur TT, Falcon 68040 et DFB1 : valeurs, verdicts de `busFaultN`, durée de chaque instruction, latch du bus
de données, crochet `NEOST_WATCH`. Il attrape un `bus030Cycle` ou un `latchDb` oublié (essayé). Empreintes
`--arch-hash-every` et `--state-hash-every` identiques à la référence `main` 5b84b2fe4 sur ST, STE, Mega STE, Falcon030,
Falcon 68040, TT et Linux/m68k. Profils, preuves et autres bancs : [archive](archive/PERFORMANCE_FASTRAM_68040_2026-12.md).

**Deux pièges du banc**, qui frappent aussi deux exécutions du même binaire : l'empreinte d'une
image IDE ou d'un dossier GEMDOS dépend de la date du fichier hôte (`cp -p` pour la copie
de départ, sinon tout l'état diffère dès la trame 25 ; dossier Linux : écart passager aux
trames 5550-5600). Et FreeMiNT réécrit l'image vers la trame 850 : sa date change, donc
l'empreinte, donc `state-hash` et `machine=`. Seuls `cpu=` et l'état sauvé hors en-tête
(octets 63 à 83 : empreinte du média IDE) comparent alors deux exécutions.

**Gain** (instructions retirées de l'hôte, `/usr/bin/time -l`, médiane de 3 ; trames par
seconde sur la fenêtre de chaque scénario, Mac M1). Le Mac était partagé pendant la seconde
série (charge 3 à 19, d'autres builds) : ses trames par seconde ne valent rien, les
instructions retirées varient d'environ 1 % d'une passe à l'autre.

| Charge | Référence | Raccourci (étape 1) | + coûts fixes et accès directs (étape 2) |
|---|---:|---:|---:|
| Workstation au repos, 3 000 trames | 422,5 G | 252,9 G (−40 %) | 213,7 G (−49 %) |
| Workstation, glisser de fenêtre, 4 000 trames | 608,7 G | 355,1 G (−42 %) | 296,7 G (−51 %) |
| Falcon 68040 nu, EmuTOS, 1 500 trames | 75,0 G | 75,3 G | 73,6 G |
| ST nu, EmuTOS 192, 3 000 trames | 44,6 G | 44,7 G | 44,1 G |
| Falcon030 nu, EmuTOS 512, 1 500 trames | 68,9 G | 69,1 G | 68,6 G |
| TT 4 + 16 Mio, EmuTOS 512, 1 500 trames | 109,4 G | 109,6 G à 110,6 G | 109,5 G à 110,9 G |

Trames par seconde, Mac calme (charge ~2, première série, trois passes à ±0,3 %) : bureau au
repos 104,9 → 182,1 (×1,74) et glisser 104,3 → 180,0 (×1,73) avec le seul raccourci ; ST
1 170 → 1 142 avant les portes d'entrée, 1 164 après (−0,5 %, dans le bruit d'une série à
l'autre). Le TT et le Falcon030 sous EmuTOS ne gagnent rien : leur code et leurs données
restent en ST-RAM et en ROM.

**Web** (Chrome 159 sans écran, `?profile=ws-ocean`, page servie en local, Mac partagé, une exécution par mesure) :
23,5 ms de wasm par trame sur `main` 5b84b2fe4 (42 trames/s, charge 4,4), 17,0 ms après (−28 %, 58 trames/s, charge 5,5).
La boucle sous JSPI (`FramePacer::runStep`, `main_web.cpp`) joue une trame par tâche et enchaîne la suivante par
`MessageChannel` si elle est déjà due : le navigateur affiche et livre les entrées entre deux tâches. Seule la première
trame après chaque tour rAF est téléversée (`Module.neostShowDue`). Mêmes bornes de rattrapage que `runDue` (tests de
`neost-selftest`) ; `tools/check_web_jspi.mjs` vert (nominal, catchup, orders, saves, fiber0, exception, audioedges,
profiles). Boucle sans JSPI (`?fiber=0`) et Android inchangées. Résultat : 57,2 images/s et 98,5 % du débit du son,
contre 14,4 images/s et 96,2 % avec la boucle d'avant (charge 9 à 12) ; le défaut de celle-ci et les étapes
intermédiaires sont dans l'[archive](archive/PERFORMANCE_FASTRAM_68040_2026-12.md). `-flto` pour la cible web : essayé
le 2026-12-19 et écarté ([PGO et LTO des paquets de bureau](#pgo-et-lto-des-paquets-de-bureau)).

**Reste** : [TODO](../TODO.md) § 9, « ST-RAM du Falcon à 68040 : raccourci d'accès ».

### Démarrage accéléré de la Workstation au bureau : temps de lancement et preuve d'équivalence (2026-12-18)

La règle (étapes, seuil de 2 s, garde de 150 s) reste dans
[WORKSTATION § Démarrage accéléré](WORKSTATION.md#démarrage-accéléré), qui garde aussi le relevé [D] et un résumé de la
preuve ; le texte d'origine complet suit.

[D] Relevé sous NeoST @ 273c7d571 le 2026-12-18 (headless, profil Ocean) : entre `OpenWk` et la fin du dessin du fond
(trame ~1690), le plus long silence commun au pilote et au disque mesure 29 trames ; 2 s en valent 4 fois. Garde : 150 s
émulées sans bureau, retour à 100 %. Le bandeau s'affiche sous l'écran Atari, dans l'interface et non dans l'image, et
disparaît à l'arrivée du bureau. Preuve d'équivalence (2026-12-18, `--arch-hash-every 100`, horloges de date figées comme
au headless) : le champ `cpu=` est identique aux 24 relevés jusqu'à la trame 2400 entre deux démarrages accélérés et un
démarrage à 100 % ; `machine=` l'est jusqu'à la trame 800, puis diffère aussi entre deux démarrages accélérés, car
FreeMiNT écrit sur le disque vers la trame 850 et l'empreinte inclut la date du fichier.

| Mesure (Mac M1 de 8 Go partagé avec d'autres builds, fenêtre, 3 passes, secondes) | Ocean 1440 × 900 | Graphite 1920 × 1080 |
| --- | --- | --- |
| Lancement → bureau, 0.7.8 (100 %) | 31,2 ; 32,0 ; 48,5 (1800 trames, 30,0 s au mieux) | 43,3 ; 47,4 ; 35,0 (1831 trames, 30,5 s au mieux) |
| Lancement → bureau, démarrage accéléré | 9,7 ; 8,5 ; 8,8 | 9,1 ; 9,6 ; 10,7 |

### Démarrage accéléré dans la page web : première mesure sur un Mac chargé (2026-12-19)

Première mesure, retirée de [WORKSTATION](WORKSTATION.md) car dépassée par la suivante ([CHANGELOG 0.7.9](archive/CHANGELOG_0.7.md),
« Démarrage accéléré de la Workstation : mesuré, et sans JSPI aussi » : Mac à charge ~3, 29,7 s à 100 %, 14,1 s accéléré,
8,1 ms de wasm par trame). Suivi ouvert : [TODO](../TODO.md), « Web : l'émulation borne le démarrage accéléré ».

| Mesure (Chrome 159 sans écran, Mac M1 de 8 Go partagé avec d’autres builds, charge 4 à 7, quatre passes, 2026-12-19) | Ocean 800 × 600 |
| --- | --- |
| Lancement → bureau, Fast start décoché (rythme d’avant) | 30,6 ; 35,5 ; 32,4 ; 30,0 s (1774 trames, 29,6 s émulées) |
| Lancement → bureau, Fast start | 21,6 ; 38,2 ; 22,2 ; 22,1 s (1774 trames) |
| Demande d’arrêt → extinction, bureau au repos | 0,6 ; 1,4 s |

Le gain dépend de l’hôte : sur ce Mac une trame de la Workstation coûte ~17 ms de wasm pour 16,7 ms de temps réel,
l’accéléré ne gagne que ce que le rythme réel laissait inoccupé (attente de l’échéance, téléversement de chaque image). La
passe à 38,2 s tournait à la fin d’une longue série du banc, l’hôte saturé : l’accéléré n’y a rien gagné, sans cause
établie ([F] à remesurer sur un hôte calme). Ce [F] est transféré tel quel, ni levé ni retiré : la mesure suivante, à
charge ~3, attribue les « 22 s » au Mac chargé, sans rejouer la passe à 38,2 s.

## 11. Carte de chaleur : coûts mesurés (2026-11-29)

Modèle, crochets et harnais : [DEV § Carte de chaleur](../DEV.md#carte-de-chaleur-des-accès-mémoire-coreheatmap-coreheatmapview-guiheatmapwindow).

**Coûts mesurés** (Apple M1, 2026-11-29, `NEOST_HEATVIEW_BENCH=1
NEOST_HEATVIEW_ROM=roms/etos256us.img ./build/neost-selftest`) :

- carte attachée, bureau EmuTOS STE : ×1,54 (1 Mo) et ×1,55 (4 Mo) sur le temps
  d'émulation ; fermée : ×1,00 ;
- composition par trame sur machine réelle : incrémentale 0,12 à 0,30 ms, complète 0,9
  à 2,9 ms (1 et 4 Mo) ;
- banc synthétique 14 Mo tout chaud au cadrage complet : 16,4 ms la composition
  complète, d'où l'incrémentale ;
- inspecteur : 0,2 ms par pas de 32 pages (comptes aléatoires), 3,0 ms au pire ;
- fenêtre de 1 180 × 760 sur Retina, STE : 1,75 ms par trame au cadrage en pixels
  logiques, 2,45 ms au framebuffer (×2) ; zoomé à 2 px par cellule, 1,2 ms dans les
  deux cas (commande `stats` du harnais, `hidpi 0|1`) ;
- mémoire résidente, TT avec 16 Mo de TT-RAM, TOS 3.06 UK, 1 500 trames (le TOS teste
  toute la TT-RAM : 5 252 pages de 4 Ko touchées), `/usr/bin/time -l` le 2026-11-30 :
  55 Mo sans carte, 325 Mo avec la carte seule (`--heatmap`), 658 Mo avec la couche
  détail (`--heatmap-top`, mode *Cumulative* ou inspecteur ouvert).

**Carte détachée** (ni carte ni watchpoint) : mêmes empreintes et même débit qu'avant l'ajout des crochets — 3 passes de
3 000 trames STE : 2,954 / 2,955 / 2,945 s avant, 2,921 / 2,934 / 2,955 s après (rejoué le 2026-11-30 après la chasse).
Méthode de la neutralité (`--arch-hash-every 10` sur 600 trames, avec et sans `--heatmap`) :
[DEV § Carte de chaleur : crochets et coût nul détachée](../DEV.md#carte-de-chaleur--crochets-et-coût-nul-détachée).
