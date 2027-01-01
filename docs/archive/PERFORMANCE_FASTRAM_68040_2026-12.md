# NeoST Workstation : la RAM rapide du 68040 (2026-12-18), compte rendu complet (dossier clos)

Ce que couvre cette archive : le compte rendu complet du raccourci de RAM rapide du 68040 sous NeoST Workstation — profils
d'avant et d'après, preuves d'équivalence, gain mesuré, autres bancs et états intermédiaires de la page web.
Texte d'origine de [`docs/PERFORMANCE.md`](../PERFORMANCE.md) § 10 (à partir de la ligne 1267), sorti de ce document lors du
nettoyage du 2027-01-01.
Le document vivant [PERFORMANCE § 10](../PERFORMANCE.md#10-neost-workstation--la-ram-rapide-du-68040-2026-12-18) y renvoie ;
il garde la charge, les changements, le gain et les pièges du banc, qui ne sont pas répétés ici : un renvoi les remplace.

## RAM rapide du 68040 : charge, profils, preuves d'équivalence, gain, autres bancs et page web (2026-12-18)

**Charge.** Machine, système, les deux scénarios et les cadences d'avant :
[PERFORMANCE § 10](../PERFORMANCE.md#10-neost-workstation--la-ram-rapide-du-68040-2026-12-18), « Charge ».

**Profil d'avant** (`sample`, glisser de fenêtre) : 61 % du temps dans le chemin d'un accès
mémoire. Chaque accès du 68040 à la RAM rapide, mots d'instructions compris, traversait
`NeostMoira::read16` → `busFaultN` → `falconDspHost` (normalisation) → `card040Cycle` →
`bus030Region` → `Bus::read16` (raccourcis ST-RAM et ROM en échec) → `read16Slow` → deux
`read8` → `read8Slow` (tests Nova) → `ttRam[off]`. Seule la ST-RAM avait un raccourci. Top :
`Bus::read8Slow` 16,2 %, `Bus::read8` 7,2 %, `NeostMoira::read16` 6,8 %, `Bus::read16` 5,3 %,
`bus030Region` 4,7 %, `busFaultN` 4,6 %, `Scheduler::runTo` 4,5 %, `Cpu68k::run` 4,4 %,
`falconDspHost` 4,3 %, `read16Slow` 3,8 %.

**Changements** (aucun cycle, aucun octet d'état) : `Bus::fastRamSpan`, `NeostMoira::fastRamCpu`, coûts fixes et
portes d'entrée, décrits tels qu'ils sont en vigueur dans [PERFORMANCE § 10](../PERFORMANCE.md#10-neost-workstation--la-ram-rapide-du-68040-2026-12-18), « Changements ».

**Preuves d'équivalence.** Binaire de référence = `main` 5b84b2fe4, même recette Release.

- `--arch-hash-every 25 --state-hash-every 25` identiques à chaque point sur ST, STE et Mega
  STE (EmuTOS 192/256), Falcon030 nu, Falcon 68040 avec 64 Mio, TT 4 Mio + 16 Mio de TT-RAM
  sous EmuTOS 512 et sous TOS 3.06 (1 500 trames chacun), et Linux/m68k sur TT
  (`run_linux.py` : TOS 3.06, 10 + 16 Mio, GEMDOS en copie, 6 000 trames, toutes les 50).
- Workstation (3 000 trames au repos, 4 000 avec le glisser) : `cpu=` de `--arch-hash-every`
  identique à chaque point ; état complet sauvé en fin de course (`--save-state`) identique
  octet pour octet, sauf l'empreinte du média IDE de l'en-tête (octets 63 à 83).
- Deux pièges du banc, qui frappent aussi deux exécutions du même binaire (date du fichier hôte dans l'empreinte,
  image réécrite par FreeMiNT vers la trame 850) : [PERFORMANCE § 10](../PERFORMANCE.md#10-neost-workstation--la-ram-rapide-du-68040-2026-12-18), « Deux pièges du banc ».
- `neost-selftest`, `testFastRamFastPath` (`tests/fastram_fastpath_logic.cpp`, journal `[fastram]`) : sur TT, Falcon 68040 et DFB1, valeurs des
  lectures 8/16/32 bits, verdicts de `busFaultN` et écritures du Bus, raccourci ouvert contre
  fermé, aux bornes, à cheval, hors RAM et sur le miroir du DFB1 ; puis un programme 68030 et
  68040 en ROM qui lit, écrit, déborde (erreurs de bus) en RAM rapide, exécuté par le chemin
  court et par le chemin complet : même durée de chaque instruction, même état architectural,
  même latch du bus de données, même RAM ; et crochet `NEOST_WATCH` armé, mêmes octets vus.
  Le test attrape un `bus030Cycle` ou un `latchDb` oublié (essayé).

**Gain.** Méthode, tableau des instructions retirées par charge (−49 % au repos, −51 % au glisser) et trames par
seconde sur Mac calme : [PERFORMANCE § 10](../PERFORMANCE.md#10-neost-workstation--la-ram-rapide-du-68040-2026-12-18), « Gain ». Relevé resté ici, sans conclusion :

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
