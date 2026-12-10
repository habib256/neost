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
