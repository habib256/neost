# Performance du cœur NeoST — profil, optimisations, recette de build

Ce document raconte une campagne d'optimisation menée au **callgrind**, avec ses
mesures avant/après et le raisonnement de chaque changement. Il sert deux buts :
donner la **recette pour refaire le profil**, et éviter qu'on ne « ré-optimise »
au jugé du code déjà traité — ou qu'on ne défasse une optimisation sans savoir
ce qu'elle payait.

**Contrainte non négociable de tout ce qui suit** : NeoST est un émulateur
*cycle-exact*. Aucune de ces optimisations ne change une seule valeur produite.
Chacune a été validée par la suite d'étalons pixel-exacts
(`python3 tools/run_etalons.py`, 15 étalons, tolérance **0 pixel**), et les
variantes de compilation ont été vérifiées **octet-identiques** sur des captures
de 6801 et 29500 trames.

---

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

| Poste | % des instructions | Cause |
|-------|--------------------|-------|
| `Scheduler::runTo` + `scanNextDue` | **17,7 %** | deux balayages linéaires des 19 sources pour trouver le minimum |
| `Bus::read16` / `read8` + `mmuTranslate` | **20 %** | décodage MMU **refait à chaque octet** |
| `Shifter::decodeLineIndices` | 6,6 % | dé-entrelacement des bitplanes **bit à bit** |
| `Bus::busFaultN` | 5,5 % | testé à chaque accès CPU, presque toujours pour rien |
| `Shifter::renderLine` | 4,8 % | conversion `$0RGB → ARGB` **par pixel** |
| `NeostMoira::sync` | 7,4 % | appelé à chaque groupe de cycles |

Total : **6 665 M** instructions.

---

## 3. Les optimisations, et ce qu'elles paient

### 3.1 Ordonnanceur — du balayage linéaire au minimum tenu à jour

`Scheduler` garde une échéance par source (19 sources à l'époque de cette campagne ;
31 aujourd'hui, cf. `Scheduler::SRC_COUNT`). Deux endroits balayaient
tout le tableau : la sélection du prochain événement dans `runTo`, et
`scanNextDue()` qui rafraîchit le cache `nextDue_`.

Trois changements successifs, dont **le deuxième a été une fausse piste
instructive** :

1. **Masque `armed_`** — un bit par source armée, parcouru par `__builtin_ctz`.
   Gain réel mais limité : en régime établi **~14 des 19 sources sont armées**,
   le masque ne retire qu'un quart des tours. − 9,7 % au total.

2. **Minimum sans branche** (essayé puis **abandonné**) — un miroir du tableau où
   « inactif » vaut `INT64_MAX`, balayé sans aucun test. Séduisant sur le papier
   (vectorisable, zéro mauvaise prédiction), mais **+1,4 % d'instructions** :
   parcourir systématiquement 19 entrées coûte plus que d'en sauter 5. Retiré.

3. **Le vrai coupable** — le balayage chaud n'était pas celui qu'on croyait. Le
   profil l'attribuait à `Machine::runFrame`, parce que l'appelant chaud est
   `sched.nextDue()` **dans la boucle de trame**, une fois par bloc CPU. La
   correction n'est donc pas d'accélérer le balayage mais de **ne plus le faire** :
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

> **Piège rencontré** : la première version ne traitait que la RAM et ne rendait
> que −4,4 %. Le profil montrait `read8Slow` toujours chaud — parce que **le code
> du TOS s'exécute depuis la ROM** : chaque mot d'opcode passait par le chemin
> lent. Ajouter la fenêtre ROM au chemin rapide a fait passer le gain à −20 %.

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

L'optimisation à l'édition de liens du module libretro (`NEOST_LIBRETRO_LTO`, active avec Clang) s'y ajoute : le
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

Mêmes pixels, avant et après les segments : 109 contenus sur 109 de la collection locale, et 141 comparaisons des logiciels étalons sur ST et
STE. Deux archives n'affichent rien ; un écart venait des dates d'extraction, corrigées le même jour.

---

## 4. Résultat des optimisations de code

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

Sur le Pi, tout passe par les scripts (les paquets de bureau, par `packaging/pgo_build.sh`,
§ 8) :

```sh
packaging/raspberry/build_native_pi.sh --pgo            # sur le Pi (2 passes + LTO)
packaging/raspberry/build_native_pi.sh --pgo --install  # + /opt/neost
```

et la CI (`.github/workflows/pi-borne.yml`) le fait déjà pour l'artefact
`cortex-a72` : l'entraînement tourne sur le runner ARM64, pas sur le Pi.

Le parcours d'entraînement est `packaging/raspberry/pgo_train.sh`. Il couvre
volontairement plusieurs familles de charge (boot ST et STE, 50 et 60 Hz, haute
résolution monochrome, démos à retraits de bordure et musique YM, Spectrum 512,
blitter, son DMA, les auto-tests) : **un profil trop étroit est pire que pas de
profil**, il fait déclarer « froid » du code qui ne l'est pas.

Chaque famille a une charge **publique** — EmuTOS (`etos192fr/us`, `etos256fr/us`) et
disquettes suivies par git (`disks/diskA.st`, `disks/etalons/` : No Cooper, Cuddly
Demos, `spec512_view`, `blitter_hog`, `dmasnd_poll`) — que le script **exige** : moins
de `PGO_MIN_PUBLIC` réussites (défaut : toutes, 13) et le build échoue. Les TOS Atari
et les jeux privés ne sont que des charges optionnelles, sautées en leur absence.
Jusqu'au 2026-11-12, toutes les charges sauf une exigeaient `tos102uk`/`tos162uk` ou
un jeu privé : en CI, le profil livré dans les paquets Pi n'avait vu qu'un boot
EmuTOS de 300 trames, sans que rien ne le signale.

### ⚠ Le piège du PGO, qui coûte le gain sans rien dire

GCC nomme chaque fichier `.gcda` d'après le **chemin absolu de l'objet compilé**.
Instrumenter dans `build-A` puis relire depuis `build-B` ne trouve **aucun
profil** — et `-Wno-missing-profile` (indispensable par ailleurs, pour les objets
du frontend GUI qui ne sont pas entraînés) rend l'échec **totalement silencieux** :
le binaire sort sans le moindre gain et sans le moindre message.

C'est arrivé pendant cette campagne : une première mesure annonçait « PGO = −4 % »,
qui n'était que du bruit. Les deux passes partagent donc désormais **le même
répertoire de build**, et les scripts **échouent** si aucun profil n'a été collecté
pour `Cpu68k`, `Bus`, `Shifter` et `Moira`.

---

## 6. Ce qui reste sur la table

> **Mesuré avant la 0.7.0** : trois de ces quatre postes sont dans Moira ou dans son
> enveloppe, que le cœur officiel a remplacés. Refaire le profil (§ 1) sur ce cœur
> (`TODO.md` § 9) avant d'optimiser quoi que ce soit ici.

Par ordre de poids dans le profil final, avec la raison de ne pas y avoir touché :

| Poste | Part | Pourquoi c'est resté |
|-------|------|----------------------|
| `NeostMoira::sync` | 12 % | appelé à chaque groupe de cycles ; le réduire demande de toucher la granularité SYNC de Moira, c'est-à-dire le cœur du modèle cycle-exact |
| `Scheduler::runTo` (dispatch) | 10 % | ~2 passes par appel, l'une pour déclencher l'autre pour constater qu'il n'y a plus rien ; supprimer la seconde suppose de savoir qu'un callback n'a pas touché l'ordonnanceur |
| `NeostMoira::read16` | 9 % | déjà réduit à l'essentiel (fenêtre blitter, bus error, créneau bus, latch) ; chaque test correspond à un comportement matériel |
| `Moira::read<>` | 8 % | code tiers vendorisé |

Une piste mesurable sans risque sémantique : convertir l'échéance de broche IRQ
(`pinNextDue`, champ de l'état CPU lu par `g_cur->pinNextDue` dans `Cpu68k.cpp`) en horloge cœur pour que `sync()` ne fasse plus qu'une
comparaison — à valider contre le changement de vitesse Mega STE, qui déplace la
conversion.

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

**Reste** : l'interpréteur du DSP (un tiers d'EPlay), la PMMU et les caches de Moira (code
tiers, `TODO.md` § 9), `neostUpdateIpl` et `NeostMoira::dsack/read32` (adaptateur
`Cpu68k.cpp`, chantier du comptage de cycles du 68030).

## 8. Sonolumineszenz dans le GUI d'un MacBook Air (2026-12-10)

**Signalement.** L'auteur a vu de rares ralentissements de Sonolumineszenz 1.2 (Avena) dans
le GUI, le 2026-12-09, sur le MacBook Air M1 8 Gio de développement (Falcon030 RGB,
EmuTOS 512 Kio, 4 Mio). Ce jour-là, plusieurs agents, builds et Hatari tournaient en même
temps (charge 8 à 11).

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

**Mesures**, toutes faites pendant un build de POM2 en `make -j3` (charge 4,2 à 5,6) ; la
passe de référence sur un Mac au repos n'a pas été faite :

| Passe | Résultat |
|---|---|
| Headless, 18 000 trames, une trame sur 50 datée | ×2,57 du temps réel ; pire tranche de 50 trames ×1,84 (7 800-7 850) ; trames 11 000-15 000 vers ×1,9 |
| Headless, 18 000 trames, chaque trame datée | médiane 8,1 ms, p99 12,5 ms, p99,9 19,9 ms pour 20 ms de budget ; une rafale de 173 ms (12 996-13 021) absente de la première passe : l'hôte, pas la démo |
| GUI, 15 000 trames | aucun trou du son, 294,7 s murales, 48 % d'un cœur |

**Profil** (`sample` du GUI, 6 s vers la trame 12 300) : émulation 66 % du fil principal,
sommeil 24 %, présentation, événements et dessin environ 10 %. Dans l'émulation, près de
la moitié revient au DSP56001, rattrapé par deux voies : le 68030 qui lit le port hôte
(`btst #7,$ffffa201` → `Bus::rdDsp` → `Machine::syncDsp`) et la lecture DMA de la matrice
(`Crossbar::slotDmaPlay` → `Dsp56001::runUntil`).

**Lecture.** La démo seule tient le temps réel avec une marge d'environ ×2 au pire passage,
build parallèle compris : les ralentissements demandent une charge hôte plus forte (non
reproduite). La piste d'optimisation est le coût du rattrapage du DSP. Reste : la passe de
référence au repos et une passe sous la charge du jour du signalement (`TODO.md`, « TT030 et
Falcon030 hors du bureau : essais réels »).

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

**Reste** : l'interpréteur lui-même (`dsp56k_execute_instruction`, `dsp_calc_ea`, `dsp_pm_*`,
`read_memory`, `dsp_write_reg`, environ les trois quarts du temps du DSP) ; la boucle de
`runUntil` (une dizaine de cycles par instruction, l'état relu après chaque appel opaque) ;
les dates des trois domaines de la matrice recalculées à chaque `Crossbar::runTo`, puis
dans `notifyNext`.

### Interpréteur du DSP et compilation guidée par profil (2026-12-10)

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
`pgo_train.sh` avant ce jour, sans aucune charge TT ni Falcon : le profil des paquets Pi
déclarait froids le 68030 et l'interpréteur du DSP, et n'apportait au Falcon guère plus
que le LTO. Le parcours compte désormais le bureau TT, le bureau Falcon et trois démos
Falcon versionnées (Sonolumineszenz jusqu'à la trame 3 500, Lockup, Electric Night),
18 charges publiques en 50 s sur ce Mac ; `Dsp56001` rejoint les profils exigés.
Mesures sur Apple Silicon avec clang : le gain sur Pi (GCC, Cortex-A72) n'est pas mesuré.

**Paquets de bureau** (2026-12-10) : macOS, AppImage x86_64 et aarch64 et Windows passent
par `packaging/pgo_build.sh` (deux passes dans le même dossier, `pgo_train.sh` entre les
deux, échec si `Cpu68k`, `Bus`, `Shifter`, `Moira` ou `Dsp56001` n'ont pas de profil ;
`NEOST_PGO=0` pour un build simple). GCC range ses `.gcda` à côté des objets, clang dans
`<dossier>-profile/` ; la tranche x86_64 du binaire universel macOS s'entraîne sous Rosetta
quand il est là. Essai local (clang, M1) : Falcon TOS 4.04, 900 trames, 7,58 G → 5,51 G
cycles (−27 %), empreintes identiques. Le parcours gagne deux charges de mixage du son
(`--sound-dump`), chemin que le GUI parcourt à chaque trame. Restent en `-O3` simple : la
page web et l'APK, dont l'entraînement demanderait un navigateur ou un appareil.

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

### Débit sur le Mac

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

### Cadence produite par le Falcon invité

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

[A] Sur le Falcon de Xerus, NemBench RGB conserve environ 75 % du débit
ST-RAM monochrome en True Color. (Depuis le 2026-12-28, NeoST en garde 76 à 77 %, d'après la
[loi du retard](BUS_FALCON_MESURES.md#loi-du-retard) ; les chiffres qui suivent datent du 10 décembre.)
Avec la contention du VIDEL, NeoST passe de 100 % à 83,5 % en lecture, 79,2 % en écriture et 80,3 % en copie sur les mêmes
modes 640 × 400 RGB. Sur les 241 captures du parcours VGA ci-dessus, rejoué depuis
le même état avec les attentes vidéo, les changements de base passent de 30 à 25,
les changements du décor de 29 à 24 et l’intervalle médian de 8 à 9,5 VBL.
C'est un indice
indépendant sur l'arbitrage vidéo. Appliquer ce facteur au débit global de
Hangar en VGA serait injustifié. Le partage de l'écart de Hangar entre les
cycles 68030, les accès DSP et la mémoire reste ouvert. Pour le trancher,
mesurer sur le fer le port hôte puis le parcours VGA dans la même version
du jeu. [Mesures NemBench](HARDWARE_SOURCES.md#nembench-21-le-plus-riche) ·
[Hypothèses de timing du port DSP](FALCON_BRINGUP.md#port-hôte-vu-du-68030)

### Contre-épreuve sans MMU dans les deux émulateurs (2026-12-10)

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

### Attribution de l'écart de cadence de Hangar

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

Le test indépendant NemBench 2.1 permet de départager les modèles pour la
bande passante. Même programme, même lanceur de mode RGB 640 × 400, même
EmuTOS 512 et mêmes 4 Mio sur les deux émulateurs. Les témoins en RAM donnent
01A8 et 40 mots/ligne en monochrome, 012C et 640 mots/ligne en True Color.
Les valeurs sur le fer sont celles de Xerus.

| Lecture / écriture / copie linéaires, Mio/s | Monochrome | True Color |
|---|---|---|
| Falcon réel | 5,475 / 6,660 / 3,336 | 4,113 / 4,983 / 2,501 |
| NeoST | 5,679 / 6,898 / 3,280 | 4,742 / 5,461 / 2,634 |
| Hatari, MMU coupée | 7,185 / 7,972 / 3,991 | 7,193 / 7,972 / 3,996 |
| Hatari, MMU active | 7,905 / 7,914 / 3,947 | 7,905 / 7,914 / 3,947 |

Sur le fer, le passage en True Color coûte environ 25 % de débit. Hatari
reproduit moins de 0,2 % de variation. NeoST reproduit une perte de 16,5 à
20,8 % selon l'opération. Le guide de maintenance Atari § 2.1.8 décrit
l'insertion d'attentes pendant les accès vidéo à la DRAM. Hatari rend donc
trop de bande passante au CPU sur ce test ; NeoST en rend également un peu
trop. Le banc RGB ne fixe pas une cadence cible pour Hangar en VGA. Le coût
exact du port DSP et le recouvrement des écritures 68030 restent ouverts.
[Mesures publiées sur Falcon](HARDWARE_SOURCES.md#nembench-21-le-plus-riche) ·
[Port DSP et bus du Falcon](FALCON_BRINGUP.md#port-hôte-vu-du-68030)

### DSPBench sur le port hôte et accélérateurs 68030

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

### Correction de la lecture DSP → ST-RAM sur Falcon030 à 16 MHz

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

### Écriture ST-RAM → DSP sur Falcon030 à 16 MHz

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

### Coût d’une écriture DSP selon la source du mot

Sur le Falcon030 émulé à 16 MHz, `BUS030.PRG` écrit seize mots consécutifs vers TXM/TXL
($FFFFA206) à chaque tour. Le cache d’instructions reste actif. Chaque mesure dure huit
VBL en RGB PAL sous TOS 4.04. Du temps par tour, on retranche celui d’une boucle témoin
avec le même calcul de pointeur et le même CACR, puis on divise par seize. Ces durées
mesurent le côté émetteur. Le contrôle des données reçues est assuré séparément par le
cas 5 de `run_falcon_dsp.py`.

| Source pour seize MOVE.W | Cache D | Horloges CPU par mot, port actuel (5 + 4) | Contre-épreuve (3 + 3) |
|---|---|---:|---:|
| Registre D2 | coupé | 10,06 | 7,04 |
| Registre D2 | actif | 10,05 | 7,04 |
| Mêmes 32 octets de ST-RAM | coupé | 14,32 | 11,33 |
| Mêmes 32 octets de ST-RAM | actif | 13,06 | 10,05 |
| Lecture séquentielle dans un tampon circulaire de 1 Kio | coupé | 14,26 | 11,28 |
| Même flux de 1 Kio | actif | 15,79 | 12,84 |

Trois démarrages de NeoST donnent les mêmes valeurs au centième. Pour reproduire la
colonne du modèle actuel, lancer `python3 tools/run_bus030_bench.py --machine falcon --only bench`.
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

### Warum, mot par mot du 68030 au DSP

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

Pour reproduire, activer `NEOST_DSP_HOST_TRACE=25aa:160000` sur la recette Warum,
rediriger stderr dans un fichier et exécuter `python3 tools/check_warum_dsp_trace.py fichier.log`.
Le déclencheur est le PC du DSP en hexadécimal, suivi du nombre maximal d’événements.
Les lignes donnent les valeurs et les drapeaux **avant** l’accès. Pour TXH/TXM/TXL, la
date est celle demandée par le bus lors du rattrapage du DSP. Pour HRX, c’est le
début de l’instruction de lecture dans le modèle. Le champ `cursor` indique où
l’interpréteur est arrivé et peut dépasser la date du bus. Les captures finales
sont identiques octet pour octet à celles des deux réglages relevées sans cette sonde.

### Warum, intervalles entre deux écritures du 68030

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

Pour reproduire la fenêtre sur le profil et l’installation de la recette Warum, ajouter
`NEOST_HTRACE=bus030 NEOST_HTRACE_PC=1f74c NEOST_HTRACE_SKIP=1 NEOST_HTRACE_N=6`
et `NEOST_DSP_HOST_TRACE=25aa:2500`. Dans le journal, `HT030 CPU` donne les bornes de
l’instruction, `BUS` les cycles physiques et `DSP` les accès au port. `clk` est l’horloge
du 68030 avant attribution du coût, `duration` la durée modélisée du cycle et
`tableCredit` la part déjà prévue au tableau. `carry` est le reliquat de Moira. Les
dates d’écriture vues par le DSP restent celles des lignes `DSP-HOST`.

### DSPBench 3.0b sans traduction de pages

Même exécutable officiel sur les deux émulateurs, Falcon030 à 16 MHz, DSP à 32 MHz,
4 Mio, EmuTOS 512 US, sans FPU, RGB 640 × 400 monochrome. Hatari 2.6.1-devel
utilise `--cpu-exact on --mmu off --dsp emu`. Dans NeoST, le lanceur coupe TC
et réserve TT1 à la plage $FF000000–$FFFFFFFF, non cachable, où DSPBench lit ses E/S.
La ST-RAM du banc est en mémoire basse. Le contrôle relit TC à la trame 3000.
Les débits sont ceux de l’horloge invitée. Le mode vidéo du Falcon physique
n’est pas établi par le relevé publié. [DSPBench officiel](https://www.leonik.net/dml/sec_nemb.py)
· [Relevé de dml sur Falcon de série](https://www.exxosforum.co.uk/forum/viewtopic.php?f=112&start=90&t=8042)

| DSPBench 3.0b | Falcon de série publié | NeoST | Hatari |
|---|---:|---:|---:|
| DSP → ST-RAM, mots de 16 bits (Mo/s) | 2,758 | 2,748 | 2,608 |
| ST-RAM → DSP, mots de 16 bits (Mo/s) | 2,343 | 1,969 | 2,360 |
| MAC, code et deux opérandes internes (Mips) | 16,000 | 16,000 | 32,100 |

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

### Port DSP depuis registre selon la largeur du MOVE

BUS030 exécute seize MOVE consécutifs entre D2 et (A5). Pour 8, 16 et 32 bits,
A5 vaut respectivement $FFFFA207, $FFFFA206 et $FFFFA204. Dans les trois cas,
le dernier octet atteint RXL ou TXL. Le temps par accès est la différence entre
la boucle complète et le témoin qui exécute le même LEA et le même comptage,
divisée par seize. Chaque boucle dure huit VBL. Le banc mesure la cadence du
68030, y compris si le DSP n’a pas consommé le mot précédent.

Falcon030 de série émulé, 16 MHz, 4 Mio, EmuTOS 512 US, RGB 50 Hz,
traduction de pages coupée par le programme, cache I actif et cache D coupé.
Même PRG dans NeoST et Hatari 2.6.1-devel en mode CPU exact.
Le matériel est documenté par les lignes R et W de Nimbench, cache I actif.
Le message publié fournit les résultats de Doug Little. L’exécutable original
et ses boucles n’ont pas été retrouvés. La correspondance avec BUS030 est
donc vérifiable par largeur et par sens, avec une incertitude sur le protocole.
[Relevé matériel de Nimbench](https://listengine.tuxfamily.org/lists.tuxfamily.org/hatari-devel/2017/02/msg00081.html)

| Horloges CPU par MOVE | Falcon publié (Nimbench) | NeoST (BUS030) | Hatari (BUS030) | NeoST expérimental, écriture à 3 horloges par octet |
|---|---:|---:|---:|---:|
| Lecture 8 bits | 6 | 6,06 | 3,01 | 6,06 |
| Lecture 16 bits | 9 | 9,07 | 7,03 | 9,07 |
| Lecture 32 bits | 15 | 15,12 | 18,07 | 15,12 |
| Écriture 8 bits | 4 | 6,06 | 3,01 | 4,03 |
| Écriture 16 bits | 7 | 10,06 | 7,02 | 7,10 |
| Écriture 32 bits | 13 | 18,14 | 18,07 | 13,16 |

Sur le matériel, passer de un à deux octets coûte trois horloges supplémentaires
en écriture. Passer de deux à quatre en coûte six. Dans NeoST livré, les mêmes
différences valent 4,00 et 8,08. La variante expérimentale reproduit la pente
sur les trois largeurs. Le contrôle de la première rafale de Warum donne 80 mots
reçus sur 80 avec le modèle livré, contre 79 avec la variante, dont un mot
mélangé en position 49. La prochaine mesure doit contraindre le MOVE à source
mémoire et la cadence de lecture du DSP pendant cette rafale.

Pour rejouer les deux colonnes depuis la racine du dépôt :

```sh
python3 tools/run_bus030_bench.py --only dsp-widths
python3 tools/run_bus030_bench.py --only dsp-widths --hatari extern/hatari/build/src/hatari
```

### Correction des écritures vers le DSP du Falcon de série

Le cœur 68030 distingue les écritures vers les registres de données du DSP selon
l’opérande du MOVE. Pour MOVE.B/W/L Dn,(An), BUS030 mesure 4,03 / 7,10 / 13,16
horloges par accès. Le relevé Nimbench sur Falcon donne 4 / 7 / 13. Pour les
MOVE.W (An),(Am) et (An)+,(Am) vers TXM/TXL, NeoST identifie la lecture physique
de ST-RAM du même MOVE grâce au numéro de l’instruction et à celui de l’opérande.
Il applique alors trois horloges par octet du port. Une source servie par le cache
D conserve le coût effectif de cinq puis quatre horloges. Ce partage est une
approximation [F] du recouvrement entre CPU et bus. Les références disponibles
mesurent des boucles entières et la chronologie de HEN et DSACK0 reste à confirmer.
[Relevé de Nimbench](https://listengine.tuxfamily.org/lists.tuxfamily.org/hatari-devel/2017/02/msg00081.html)

| DSPBench 3.0b, mots de 16 bits | Avant | Après | Référence |
|---|---:|---:|---:|
| Registre → DSP | 3,003 Mo/s | 4,222 Mo/s | 4,410 Mo/s (valeur intégrée à la 3.0a) |
| ST-RAM → DSP | 1,969 Mo/s | 2,175 Mo/s | 2,343 Mo/s (Falcon mesuré) |
| DSP → ST-RAM | 2,748 Mo/s | 2,748 Mo/s | 2,758 Mo/s (Falcon mesuré) |

Deux démarrages du binaire corrigé, avec DSPBench 3.0b, donnent une sortie identique.
Conditions : Falcon 16 MHz, DSP 32 MHz, 4 Mio, EmuTOS, RGB monochrome, caches actifs
et traduction de pages coupée par le lanceur. Le MAC interne donne 16,000 Mips.
Pour reproduire, utiliser `tools/run_dspbench.py dspb300b.zip --no-mmu` et
`tools/run_bus030_bench.py --only dsp-widths`.

Les cinq cas DSP passent. Au cas 5, le DSP mémorise chaque mot reçu dans sa RAM X
interne en deux horloges à la place de l’addition et restitue les 200 mots après la
rafale. Le 68030 les copie dans le tampon de résultat ; le banc vérifie leur valeur
et leur ordre. Le consommateur garde sa boucle de 26 horloges DSP. Le modèle
expérimental à trois horloges par octet pour toutes les écritures échoue à ce test.
La première rafale de Warum donne 80 mots identiques sur 80, dans l’ordre.
Les quatre parcours de Warum, Autowaschen Verboten, Sonolumineszenz et Lockup
se terminent sans écrasement TX signalé.

Dans BadMooD 2.01, Hangar, reprise du même état à 14 Mio sous TOS 4.04,
MMU et caches actifs. Sur 3 600 intervalles VGA (59,94 Hz), une rotation continue
donne 399 changements de tampon avant et 401 après (+0,50 %). Les nombres par
tranche de 720 intervalles passent de 77/81/79/81/81 à 78/81/79/82/81.
Sur les 721 premières captures, la scène change 77 fois après, contre 76 dans
le relevé avant correction. Le jeu, le WAD et les réglages correspondent aux
empreintes de la mesure de référence.

### Flux séquentiel de mots vers le DSP

DSPBench 3.0b exécute seize `move.w (a0)+,(a4)` par tour. En ST-RAM,
une lecture manquant le cache D remplit une entrée de quatre octets en deux
cycles de bus. L’instruction suivante peut consommer directement le second
mot. NeoST comptait intégralement la préparation de cette écriture. Le premier calage
accordait deux horloges de recouvrement à la paire lorsque la seconde lecture
touchait effectivement cette entrée. Un accès physique intercalaire annule le
crédit. Les deux écritures d’octet gardent leurs dates dans le MOVE.
Le manuel décrit le recouvrement des écritures avec les lectures en cache
(§11.1, §11.2.5.2). Sa durée sur cette boucle reste un calage de débit [F].
[Motorola, MC68030 User’s Manual](https://www.nxp.com/docs/en/reference-manual/MC68030UM-P2.pdf)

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

```sh
python3 tools/run_dspbench.py /chemin/dspb300b.zip --no-mmu --strict
python3 tools/run_falcon_dsp.py
```

**Recalage du 29 décembre 2026.** Même Falcon 16 MHz, DSPBench 3.0b,
`--no-mmu --strict`. Les débits sont ceux qu’affiche le programme en Mo/s.
Le test d’intégrité est indépendant du chronométrage. Il exécute 200
écritures sans poignée de main sous TOS 4.04, puis vérifie chaque mot.

| Variante | TX 16 bits | RX 16 bits | Rafale |
|---|---:|---:|---|
| Référence matérielle de débit | 2,343 | 2,758 | — |
| Recouvrement de deux horloges | 2,278 | 2,735 | 200/200 |
| Trois horloges entre octets de données sur le port, même en cache | 2,405 | 2,735 | mot écrasé |
| Recouvrement fixe de trois horloges | 2,395 | 2,730 | 200/200 |
| Deux horloges plus une si le cœur a une horloge en attente | 2,395 | 2,735 | 200/200 |
| Deux puis trois horloges en alternance | **2,347** | **2,735** | **200/200** |

La dernière ligne respecte la tolérance de 2 % dans les deux sens, et elle a
été retenue du 29 au 30 décembre 2026. **Elle est retirée** : Warum et
Autowaschen Verboten envoient leurs échantillons sans poignée de main à une
boucle DSP de 26 Tc par mot, que des interruptions allongent. Le flux arrivait à
25,8 Tc par mot en moyenne sur les quinze intervalles précédant la perte d’un
mot, puis la démo se figeait. La rafale de 200 mots, sans interruption, ne le
voyait pas.

NeoST garde donc deux horloges par paire : 2,278 Mo/s en émission, 2,8 % sous le
Falcon mesuré. Le gain s’applique uniquement à deux MOVE.W (An)+,(Am) consécutifs
vers TXM/TXL lorsque le premier a rempli l’entrée de cache en ST-RAM et que le
second y trouve le mot attendu sans autre accès physique. Le format 112 des
sauvegardes garde l’octet de la fraction, ignoré à la lecture.

[F] Les deux contraintes viennent de la machine : le débit de DSPBench et des
démos qui y tournent. L’écart de 2,8 % se cherche donc hors de ce recouvrement.
Pour trancher, relever AS, CPUCLK, les adresses et DSPDS pendant une rafale en
distinguant les remplissages des lectures servies en cache. Répéter avec le
cache D coupé et consigner CACR et le mode vidéo.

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

Une copie qui lit le port du DSP n'en ouvre pas [F]. Sonolumineszenz lit ses pixels sans poignée de main, par `MOVE.W (A1),(A3)+` et
`DBRA`, d'une boucle DSP de 32 Tc par mot : ces deux instructions durent donc au moins 16 horloges sur le fer. Recouvertes, elles en
prenaient 14 et la démo se figeait. Compter la queue sans ses attentes pour toutes les copies la sauve aussi, mais Enraged redevient blanc.

Les écarts du TT se creusent : la queue de ses écritures reste à revoir. `MOVEM` vers la mémoire n'ouvre pas de recouvrement [F] :
l'essai RAM de GEMBench passerait de −1,5 à −4,1 %. Reste ouvert : 4 à 5 % sur CoreMark dans les modes à plans.

## CoreMark du TT030 en ST-RAM

Avant la correction des immédiats du 11 décembre, sous EmuTOS 512 US, TT 4 Mio, le cas `tt-stram` donne 9,932 it/s. Avec
la même ROM et un lecteur C: GEMDOS, lancer le `!RUNME.TOS` de
l’archive avec son `AUTOEXEC.BAT` donne 9,914 it/s (110 itérations,
2 219 ticks, CRC validés). Le lanceur officiel explique moins de 0,02 it/s
sur les 1,23 it/s qui séparent le banc du relevé de 8,70 sur TT sans Storm,
cache activé. [Configuration publiée](HARDWARE_SOURCES.md#coremark-de-christian-zietz-le-plus-facile-à-lancer)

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

Le chronométrage des immédiats vers Dn du MC68030 (§ 11.6.2 et 11.6.9)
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
banc ont ensuite été revues d’après le manuel Motorola (§ 11.6).
Sous TOS 3.06 UK, les disquettes natives contenant le binaire original
donnent **9,955 et 8,151 it/s**. Les deux parcours du banc depuis C:
donnent 9,982 sous EmuTOS et 8,145 sous TOS 3.06 UK.

#### Influence de la pile et des données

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
deux entrées (§ 6.1.2 et fig. 6-10). Ces durées sont des mesures de NeoST.
Les mêmes comparaisons sur un TT à 32 MHz permettraient de vérifier leur
amplitude indépendamment de la configuration du score publié de 8,70.

## 10. NeoST Workstation : la RAM rapide du 68040 (2026-12-18)

**Charge.** Falcon030 avec 68040 générique à 32 MHz, 14 Mio de ST-RAM et 64 Mio de RAM rapide,
FreeMiNT, XaAES et fVDI sur IDE (`--fvdi --nf-ethernet`), EmuTOS 512 Ko US. Deux scénarios :
le bureau au repos (trames 2000 à 3000) et une fenêtre ouverte puis glissée (script de souris,
trames 2300 à 4000). Avant : 105 trames/s au headless (×1,75 le temps réel), le même en
800×600, 1440×900 et 1920×1080 ; sur le web, ~17 ms de wasm par trame à 60 Hz.

**Profil d'avant** (`sample`, glisser de fenêtre) : 61 % du temps dans le chemin d'un accès
mémoire. Chaque accès du 68040 à la RAM rapide, mots d'instructions compris, traversait
`NeostMoira::read16` → `busFaultN` → `falconDspHost` (normalisation) → `card040Cycle` →
`bus030Region` → `Bus::read16` (raccourcis ST-RAM et ROM en échec) → `read16Slow` → deux
`read8` → `read8Slow` (tests Nova) → `ttRam[off]`. Seule la ST-RAM avait un raccourci. Top :
`Bus::read8Slow` 16,2 %, `Bus::read8` 7,2 %, `NeostMoira::read16` 6,8 %, `Bus::read16` 5,3 %,
`bus030Region` 4,7 %, `busFaultN` 4,6 %, `Scheduler::runTo` 4,5 %, `Cpu68k::run` 4,4 %,
`falconDspHost` 4,3 %, `read16Slow` 3,8 %.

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

**Preuves d'équivalence.** Binaire de référence = `main` 5b84b2fe4, même recette Release.

- `--arch-hash-every 25 --state-hash-every 25` identiques à chaque point sur ST, STE et Mega
  STE (EmuTOS 192/256), Falcon030 nu, Falcon 68040 avec 64 Mio, TT 4 Mio + 16 Mio de TT-RAM
  sous EmuTOS 512 et sous TOS 3.06 (1 500 trames chacun), et Linux/m68k sur TT
  (`run_linux.py` : TOS 3.06, 10 + 16 Mio, GEMDOS en copie, 6 000 trames, toutes les 50).
- Workstation (3 000 trames au repos, 4 000 avec le glisser) : `cpu=` de `--arch-hash-every`
  identique à chaque point ; état complet sauvé en fin de course (`--save-state`) identique
  octet pour octet, sauf l'empreinte du média IDE de l'en-tête (octets 63 à 83).
- Deux pièges du banc, qui frappent aussi deux exécutions du même binaire : l'empreinte d'une
  image IDE ou d'un dossier GEMDOS dépend de la date du fichier hôte (`cp -p` pour la copie
  de départ, sinon tout l'état diffère dès la trame 25 ; dossier Linux : écart passager aux
  trames 5550-5600). Et FreeMiNT réécrit l'image vers la trame 850 : sa date change, donc
  l'empreinte, donc `state-hash` et `machine=`. Seuls `cpu=` et l'état sauvé hors en-tête
  comparent alors deux exécutions.
- `neost-selftest`, test `fastram-fastpath` : sur TT, Falcon 68040 et DFB1, valeurs des
  lectures 8/16/32 bits, verdicts de `busFaultN` et écritures du Bus, raccourci ouvert contre
  fermé, aux bornes, à cheval, hors RAM et sur le miroir du DFB1 ; puis un programme 68030 et
  68040 en ROM qui lit, écrit, déborde (erreurs de bus) en RAM rapide, exécuté par le chemin
  court et par le chemin complet : même durée de chaque instruction, même état architectural,
  même latch du bus de données, même RAM ; et crochet `NEOST_WATCH` armé, mêmes octets vus.
  Le test attrape un `bus030Cycle` ou un `latchDb` oublié (essayé).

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

`tools/run_perfbench.py --budget` (référence puis version finale, deux fois, charge ~5) : ST
707 et 835 contre 664 et 606 tr/s, TT 169 et 196 contre 190 et 190, Falcon030 203 et 233
contre 312 et 301 ; écarts de ±25 % d'une passe à l'autre du même binaire, sans conclusion.

**Autres bancs.** `cpu_swap_gate.py` (référence enregistrée avec le binaire de `main`,
vérifiée avec le nouveau) : accord sur 96 scénarios, étalons 55/55 et Mega STE 41/41 ; parcours
de jeu et collection sautés, faute des TOS Atari et des images privées dans l'arbre de travail.
`run_all.py --tier fast` vert, séquenceur MIDI sauté (Cubase Lite absent).

**Profil d'après** (`sample` 10 s, bureau au repos à partir de la trame 2000, toutes les
étapes) : `NeostMoira::read16` 17,0 % (raccourcis en ligne compris, et la ST-RAM : écran et
tampons de fVDI), `Moira::execute` 9,0 %, `Cpu68k::run` 8,4 %, `Scheduler::runTo` 7,7 %,
`readInstr<4>` 4,5 %, `Videl::renderPixels` 4,4 %, `willExecute` 3,9 %, `readInstr<0>` 3,8 %,
`Moira::translate` 3,3 %, `neostUpdateIpl` 3,0 %. `Bus::read8Slow`, `read8`, `read16Slow`,
`busFaultN`, `bus030Region` et `falconDspHost` ont quitté le haut du profil ; `Bus::read16`
y était encore à 8,8 % avant les accès directs.

**Web** (Chrome 159 sans écran, `?profile=ws-ocean`, page servie en local, Mac partagé ;
chaque mesure est UNE exécution, la charge de la machine en tête). Le fil principal est saturé
(97 à 99 % du profil dans le wasm) : la durée d'une trame se lit sur les trames jouées.

| Page | Charge | ms de wasm par trame | Trames/s | Images/s | Son (temps réel) |
|---|---:|---:|---:|---:|---:|
| `main` 5b84b2fe4 | 4,4 | 23,5 | 42 | — | — |
| Étapes 1 et 2, ancienne boucle | 5,5 | 17,0 (−28 %) | 58 | — | — |
| Étapes 1 et 2, ancienne boucle | ~9 | — | — | 14,4 | 96,2 % |
| Une trame par tâche, chaque trame téléversée | ~10 | — | — | 52,1 | 87,6 % |
| Une trame par tâche, une image par tour rAF | ~12 | — | — | 57,2 | 98,5 % |

L'ancienne boucle sous JSPI jouait jusqu'à `kMaxCatchUp` = 4 trames par tour rAF et n'en
montrait qu'une : à 17 ms par trame pour 16,7 ms d'écran, le rattrapage ne s'arrêtait jamais
et l'image tombait à ~15 par seconde. La nouvelle (`FramePacer::runStep`, `main_web.cpp`) joue
une trame par tâche et enchaîne la suivante par `MessageChannel` si elle est déjà due : le
navigateur affiche et livre les entrées entre deux tâches. Téléverser chaque trame coûtait
9 points de débit du son ; seule la première trame après chaque tour rAF est téléversée
(`Module.neostShowDue`). Mêmes bornes de rattrapage que `runDue` (tests de `neost-selftest`) ;
`tools/check_web_jspi.mjs` vert (nominal, catchup, orders, saves, fiber0, exception,
audioedges, profiles). Boucle sans JSPI (`?fiber=0`) et Android inchangées. `-flto` pour la
cible web : non essayé, faute d'une machine assez calme pour le mesurer.

**Reste.** La ST-RAM du Falcon passe toujours par `busFaultN`, `falconDspHost` et
`card040Cycle` (cycle de la carte mère, qui compte) avant `Bus::read16` : un raccourci de
même forme y garderait `card040Cycle`. `NeostMoira::dsack` et `willExecute` à chaque accès,
et `Moira::translate` (code tiers, `extern/moira`, non touché).
