# Porte du cœur Moira : rejouer avant et après chaque import

À ouvrir avant de toucher `extern/moira` (nouvelle épingle amont ou patch local). Trois parties :
[la porte](#la-porte), `tools/cpu_swap_gate.py`, qui compare les empreintes de NeoST avant et après ;
[le contrat](#ce-que-neost-attend-du-cœur) que `NeostMoira` attend du cœur, 68000 et 68030 ;
[les patches](#patches-de-neost-à-vérifier-à-chaque-import) à reconfronter à chaque épingle.

NeoST 0.7.0 utilise le cœur officiel de Dirk W. Hoffmann en mode 68000. Le
[plan de migration](MIGRATION_MOIRA_070.md) donne le pin, les machines couvertes,
les adaptations et la recette d'acceptation.

## La porte

Le suivi de la comparaison et les questions ouvertes du 68000 figurent dans
[`../TODO.md`](../TODO.md) § 2 et § 9.

`tools/cpu_swap_gate.py` rejoue quatre suites, NeoST contre NeoST, sans Hatari ni Pillow :

| Suite | Scénarios | Commande |
|-------|-----------|----------|
| `etalons` | les scénarios avec un nombre de trames de `tools/etalons.json` | celle de `run_etalons.py` |
| `replays` | les parcours de `tests/replays/replays.json`, diagnostic compris | celle de `compare_titles.py` côté NeoST, par `tools/title_cmd.py` : mêmes touches, joystick, souris, disquettes changées |
| `collection` | chaque image de `disks/st` et `disks/stx`, en ST/TOS 1.04, STE/TOS 1.62 et Mega STE/TOS 2.06 | ESPACE toutes les 500 trames de 1000 à 3500, 4000 trames |
| `megaste` | sondes blitter/IRQ et bus/cache à 8, 16 et 16 MHz + cache ; DMA disquette et blitter du catalogue étendu à 16 MHz ; blit sur ses propres registres (demi-teinte écrite puis relue) ; suite Q du diagnostic Field Service | générateurs de `run_megaste_blitter_checks.py`, `run_megaste_bus_oracle.py` et `timing_extended.py` (SCU ouvert et vitesse injectés en tête) ; recette de `run_megaste_diag.py` |

Les médias privés manquants (images, TOS Atari, cartouche) sont sautés et nommés à
l'enregistrement ; à la vérification, un scénario de la référence qui a disparu est un
échec. Toutes les 10 trames (à chaque trame pour les sondes Mega STE), la porte relève
l'empreinte `--arch-hash-every`, qui ne dépend pas de la façon dont le cœur sérialise ses
internes :

| Hachage | Contenu | Un écart désigne |
|---------|---------|------------------|
| `machine` | archive du save-state, **sans** l'en-tête (version de format) **ni** la section `Cpu68k::serialize` | un accès bus, sa date ou sa valeur |
| `cpu` | `Cpu68k::archState()` : D0-D7, A0-A7, USP, SSP, PC, SR, IRC, IRD, horloge **bus**, halt, stop | le cœur lui-même |

⚠ **Limite : la porte ne voit pas les internes du 68030.** Sur TT et Falcon, caches,
PMMU, 68882, `restart` et `dataCycle` sont dans la section CPU exclue de `machine` et
absents de `archState()`. Un import qui les touche se vérifie par
`--state-hash-every` (état complet) avant/après, et par la reprise d'un état pris au
milieu d'un gestionnaire de bus error (`neost-selftest`, « 68030 — cycle de donnée
fautif complété » et « 68030 — fautes de donnée imbriquées, abandonnées, recopiées,
RM »). Une forme d'accès changée dans l'écriture d'une trame (un long au lieu de deux
mots) se voit, elle, dans `machine` : l'historique du bus de données est sérialisé.
Un champ du cœur oublié par le format d'état se voit au témoin `Cpu68k::coreChecksum()`
(`Moira::checksum`, sérialiseur amont depuis `57a7035f`) : `neost-selftest`,
« Moira amont — checksum témoin de la couverture de l'état du cœur ».

```sh
# 1. Avant l'import ou le patch, palier full vert :
python3 tools/cpu_swap_gate.py --record /chemin/gate.json      # toutes les suites
# 2. Après :
python3 tools/cpu_swap_gate.py --check  /chemin/gate.json      # les suites de la référence
# Localiser : la commande d'un scénario, pour --trace F --trace-from N --regs --irq
python3 tools/cpu_swap_gate.py --show replay/golden_axe_ste
python3 tools/cpu_swap_gate.py --list --suite megaste
```

Les empreintes restent hors Git. La référence enregistrée sur le parent du portage (`4bccff0f`)
couvre 433 scénarios : **68 étalons, 29 parcours** (28 de compatibilité et le diagnostic Magic
Pockets), **294 scénarios de collection** en ST, STE et Mega STE et **42 sondes Mega STE** (8, 16
et 16 MHz + cache). Le [bilan du port](MIGRATION_MOIRA_070.md#verdict-du-comparatif-avec-le-parent)
donne le détail des 353 scénarios strictement identiques et des 80 écarts attribués. La référence
historique de la 0.6.5 publiée (`b3ced823`) couvre 422 scénarios : pour la refaire, utiliser le
binaire et le corpus du tag. Empreintes et sommes des deux fichiers :
[Relevés du port sur le commit de code `ea55549d`](MIGRATION_MOIRA_070.md#relevés-du-port-sur-le-commit-de-code-ea55549d).

À partir de la dernière trame en accord, relancer les deux binaires avec
`--trace F --trace-from N --regs --irq` et comparer avec `tools/trace_diff.py`.
Le [banc fx68k](FX68K_BENCH.md) aide à localiser les accès et leur date sur le cœur nu.
Arbitrer selon [l'échelle des références](REFERENCE_LADDER.md#les-règles-darbitrage) :
les mesures matérielles priment, les documents primaires précisent le contrat, et un
écart soutenu par le seul RTL garde son incertitude. Consigner la justification avant
tout recalage d'une référence.

### Ce que la porte ne couvre pas, à rejouer à part

- `python3 tools/run_all.py --tier full` : les auto-tests de logique, le banc fx68k (verdicts
  figés dans `tests/reference/fx68k_bench.json`), le banc CPU + GSTMCU, le diagnostic Mega STE.
- `tools/run_moira_runner.sh` : le cœur nu.
- `/usr/bin/python3 tools/run_game_replay.py` : l'accord des parcours avec Hatari (la porte
  ne vérifie que leur égalité NeoST contre NeoST ; Pillow requis, le `python3` de Homebrew
  ne l'a pas et sort en SKIP).
- `tools/run_determinism.py` : reprise de save-state avec le **nouveau** format CPU, et refus
  explicite d'un état d'une autre version (passe C).
- Mega STE à 16 MHz face à une référence extérieure : la porte ne dit que « inchangé ».
  L'accord avec Hatari et la borne physique du bus restent à `run_megaste_bus_oracle.py`
  et `run_megaste_blitter_checks.py`.

## Ce que NeoST attend du cœur

Le contrat relevé dans `src/core/Cpu68k.cpp` (classe `NeostMoira`) est
maintenu en mode 68000 lors de chaque import.

### Mots du bus CPU pour la vidéo

Les adaptateurs mémoire transmettent
chaque mot observé à `Bus::latchCpuDb(value, busOfClock(getClock()))`. Les octets
conservent la duplication sur les deux voies du modèle existant. Le nouveau cœur
doit préserver la valeur **et la date en cycles bus** : la vidéo consulte cet
historique pour la RAM absente (busdisplay d'Ika). L’historique entre dans l’état machine.
Aucun changement du cœur vendorisé ; ajout limité à l’adaptateur `latchDb`.

### Méthodes surchargées

| Méthode | Usage dans NeoST |
|---------|------------------|
| `read8/read16/read32, write8/write16/write32` | accès bus, wait-states, cache Mega STE |
| `read16OnReset`, `read16Dasm` | vecteur de reset par l'overlay ROM ; désassembleur sans effet de bord |
| `willAccessBus`, `didAccessBus`, `setBusLock` | arbitrage blitter sous l'instruction, verrou TAS |
| `sync(int)` | cycles internes : blitter, broches HBL/VBL datées au cycle |
| `willExecute` (instruction et exception), `didExecute` | trace, observateur de TRAP, carte de chaleur (retraite des instructions, abandon sur faute de groupe 0) |
| `willProcessFault(StackFrame)` | dernière faute de groupe 0 (A42) |
| `illegalOpcodeHook` | instruction illégale déléguée (GEMDOS HD) |
| `didHaltCPU` | double faute → halt |
| `willInterrupt`, `iackSyncBefore`, `iackSyncAfter`, `readIrqVector` | IACK : synchro E-clock, vecteur MFP/SCC |
| `didReachWatchpoint` | débogueur (gardes d'un octet et plages typées : lit `debugger.watchRanges.hit` et `debugger.watchRanges.hitAccess`, patch NeoST) |
| `watchAddress` | débogueur : adresse normalisée comme le Bus la décode (`Bus::normalizeAddress`), patch NeoST |
| `ciin` | TT seulement : E/S, cartouche et VME non cachables ([B] manuel TT § V p. 21-22), Falcon et ST au défaut |
| `read8`…`write32` sur TT et Falcon | durée réelle de chaque cycle physique du 68030 (`bus030Cycle`), en plus des deux horloges par opérande des tables de Moira |
| `cback` | TT seulement : rafale de remplissage des caches depuis la TT-RAM seule ([B] schéma C301762-001 f. 1 et 11), Falcon et ST au défaut (patch NeoST du délégué) |

Délégués amont ajoutés à l'épingle `57a7035f`, **non surchargés** (comportement par
défaut = celui d'avant) : `acceptsTasWrite` (toujours
accepté), `handleIllegal` et `handleTrap` (`false`), `didChangePC` (option
`MOIRA_NOTIFY_PC` fausse). Une surcharge future change le comportement : elle passe
par la porte. `ciin` est surchargé pour le TT seul : la porte ne
voit pas d'écart sur ST, STE et Falcon, où il rend toujours faux.

### Membres internes touchés

`clock`, `reg`, `queue`, `ipl`, `iplPrev`, `iplChangeClock(Prev)`, `iplDelay2/4`,
`iplDeferred`, `stopGraceUntil`, `fcl`, `readBuffer`, `flags` ; méthodes `pollIpl`,
`irqDeliverable`, `faultOrHalt`. Ils servent au save-state et à la prise d'IPL : un
renommage dans l'amont se reporte ici, une disparition demande un équivalent.
Sur 68030 (`serialize030`) : `budget`, `iCache`, `dCache`, `mmu.mmu030` (CRP, SRP, TC,
TT0/1, MMUSR, ATC), `fpu` (registres, FPCR/FPSR/FPIAR, environnement), `restart`
(reprise d'instruction après bus error) et `dataCycle` (cycle de donnée complété par
le gestionnaire : `completed`, `pc`, `addr`, `ssw`, `data` seulement,
la trame de bus error étant relue au RTE). `rmwCycle` (vrai pendant CAS/CAS2/TAS,
garde `RmwGuard`, amont depuis la PR #56) est transitoire, remis à faux au reset, hors état. Un champ d'état ajouté par
l'amont à l'un d'eux entre dans `serialize030`, avec une nouvelle version de format.
La carte de chaleur et les plages surveillées lisent `instrStreamRead()` (patch NeoST :
`getFC()`, `fcSource` et le drapeau `pcRelData`) pour séparer le flux d'instructions des
lectures de données ; rien de cela n'entre dans l'état. La carte mesure la longueur d'une
instruction par `disassemble`, à travers `read16Dasm` (opcode exécuté substitué).

### Instruction garée (coroutine de `runFrame`)

Mécanisme, dorsaux et refus d'état pendant le garage :
[Modèle d'horloge (`Machine::runFrame`)](../DEV.md#modèle-dhorloge-machinerunframe).
Quand un blit HOG franchit la fin de trame, la pile de `runFrame` est **suspendue au milieu de
l'instruction**, depuis `sync()` (Moira → `sync` → `Blitter::onSlice` →
`Scheduler::syncToRollingFrames` → `Machine::rollFrameInInstruction_`). Aucun patch de Moira ;
le cœur doit seulement :

- tolérer qu'une instruction soit suspendue puis reprise **sur le même fil** entre deux
  appels hôte — aucun état lié à l'adresse de pile ou au fil ;
- laisser traverser `execute()` une exception qui ne dérive **pas** de `std::exception`
  (`EmuFiber::Abort`, levée pour abandonner une instruction garée au reset ou à la
  destruction). Les gardes d'exécution de Moira traitent les fautes dérivées de
  `std::exception`. Un `catch (...)` interne peut libérer un verrou, puis doit
  relancer l'exception pour permettre l'abandon.

Garde : `tools/check_hog_park.py` (palier `fast`), dont l'abandon au reset.

### Patches de NeoST à vérifier à chaque import

Détail, preuves, dates et histoire des épingles → [`extern/moira/NEOST_VENDOR.md`](../extern/moira/NEOST_VENDOR.md).
Les patches repris par l'amont (PR #55, #56, #59, #61 et #62) n'y sont plus des patches et ne figurent pas ici.
Adaptations à confronter à chaque épingle :

**68000 et tronc commun**

| Patch | Section de `NEOST_VENDOR.md` |
|-------|------------------------------|
| STOP sensible au niveau | [STOP niveau-sensible](../extern/moira/NEOST_VENDOR.md#patch-local--stop-niveau-sensible-2026-07-03) |
| reset gardé | [Reset gardé](../extern/moira/NEOST_VENDOR.md#patch-local--reset-gardé-2026-07-08) |
| watchpoints masqués au bus 24 bits | [Watchpoints masqués au bus 24 bits](../extern/moira/NEOST_VENDOR.md#patch-local--watchpoints-masqués-au-bus-24-bits-2026-07-11) |
| `NEOST_IPLFETCH` (reconnaissance IPL différée) | [`NEOST_IPLFETCH`](../extern/moira/NEOST_VENDOR.md#patch-local--neost_iplfetch-reconnaissance-ipl-différée) |
| hooks d'IACK | [Hooks d'IACK](../extern/moira/NEOST_VENDOR.md#patch-local--hooks-diack-iacksyncbefore--iacksyncafter) |
| `NEOST_EXC_DIAG` | [`NEOST_EXC_DIAG`](../extern/moira/NEOST_VENDOR.md#patch-local--diagnostic-dexception-neost_exc_diag) |
| `illegalOpcodeHook` | [Instruction illégale délégable](../extern/moira/NEOST_VENDOR.md#patch-local--instruction-illégale-délégable-illegalopcodehook-2026-10-01) |
| `willProcessFault` | [Bornes bus et trace d'instruction](../extern/moira/NEOST_VENDOR.md#bornes-bus-et-trace-dinstruction-2026-10-19) |
| double rechargement ANDI/ORI/EORI #,SR/#,CCR et MOVE to CCR | [Double rechargement](../extern/moira/NEOST_VENDOR.md#andiorieori-srccr-et-move-to-ccr--double-rechargement-2026-10-20) |
| DIVU/DIVS : cycles avant le préfetch | [DIVU/DIVS](../extern/moira/NEOST_VENDOR.md#divudivs--cycles-internes-avant-le-préfetch-2026-10-20) |
| DIVS sans comportement indéfini | [DIVS sans comportement indéfini](../extern/moira/NEOST_VENDOR.md#divs--valeurs-absolues-sans-comportement-indéfini-2026-10-20) |
| STOP+8 : retenue d'IRQ de 4 cycles après STOP | [STOP+8](../extern/moira/NEOST_VENDOR.md#patch-local--stop8--retenue-dirq-de-4-cycles-après-stop-2026-10-22) |
| ordre des accès d'après fx68k (MOVEM, ADD/SUB.L mémoire, ADDX/SUBX.L, DBcc, JSR, trame de groupe 0, reset +2) | [Ordre des accès, d'après le banc fx68k](../extern/moira/NEOST_VENDOR.md#ordre-des-accès-daprès-le-banc-fx68k-2026-11-03) |
| `<cstdlib>` explicite (Emscripten 7) | [En-têtes standard explicites](../extern/moira/NEOST_VENDOR.md#en-têtes-standard-explicites-2026-11-09) |
| épingle `57a7035f` : appel amont `didChangePC` placé dans le `try` du reset gardé ; `acceptsTasWrite` sous le verrou TAS ; `illegalOpcodeHook` avant `handleIllegal` | [Mise à jour amont `57a7035f`](../extern/moira/NEOST_VENDOR.md#mise-à-jour-amont-du-2026-11-30-2--67e7a468--57a7035f) |
| MC68000 : `SYNC(2)` de `execAddressError` remis avant la trame, comme l'amont ; PC empilé par TAS sur une faute de lecture dans tous les modes, et un cycle avant sa trame ([A] Dio, STE réel, 18 mars 2013, ligne `tas *` du tableau « BUS error early (A0) », `extern/datasheets/atari-forum/33-Dio/p228068.txt` : les sept modes fautent en lecture (`RI5`), `tas -(An)` dure `*128` contre `*124` pour `st -(An)`, [Exceptions du 68000 sur STE](ATARI_FORUM_MESURES.md#exceptions-du-68000-sur-ste) ; [F] ce relevé avance par pas de 4 cycles, le cycle unique est le modèle retenu, une mesure au cycle près le trancherait) | [Erreur d'adresse et TAS fautif](../extern/moira/NEOST_VENDOR.md#mc68000-erreur-dadresse-et-tas-fautif-daprès-un-ste-réel-2026-12-28) |

**Débogueur et carte de chaleur**

| Patch | Section de `NEOST_VENDOR.md` |
|-------|------------------------------|
| drapeau `pcRelData` : lecture de donnée relative au PC (`readM`), pour la carte de chaleur | [Donnée relative au PC](../extern/moira/NEOST_VENDOR.md#donnée-relative-au-pc-distinguée-du-flux-dinstructions-2026-11-29) |
| `pcRelData` aussi sur le mot lu en trop par MOVEM (68000) en mode relatif au PC | [Donnée relative au PC](../extern/moira/NEOST_VENDOR.md#donnée-relative-au-pc-distinguée-du-flux-dinstructions-2026-11-29) |
| watchpoints de plage typés : `Debugger::watchRanges`, `watchpointMatches(addr, S, access)`, type passé par les cinq sites du chemin de données | [Watchpoints de plage typés](../extern/moira/NEOST_VENDOR.md#watchpoints-de-plage-typés-2026-11-30) |
| délégué `watchAddress` (comparaison des watchpoints sur adresse normalisée) ; `instrStreamRead()` : MOVES en espace programme = donnée ; doc de `WatchAccess::FETCH` corrigée | [Watchpoints sur adresses normalisées](../extern/moira/NEOST_VENDOR.md#watchpoints-sur-adresses-normalisées-flux-dinstructions-strict-2026-11-30-chasse) |
| type d'accès des watchpoints dans `readAcrossPages`/`writeAcrossPages` (adaptation de l'épingle `8668f3d8`) | [Mise à jour amont `8668f3d8`](../extern/moira/NEOST_VENDOR.md#mise-à-jour-amont-du-2026-12-09--6fe85982--8668f3d8) |

**MC68030**

| Patch | Section de `NEOST_VENDOR.md` |
|-------|------------------------------|
| MC68030 : code de fonction des cycles physiques du parcours PMMU (TT) | [Cycles physiques du parcours PMMU](../extern/moira/NEOST_VENDOR.md#mc68030--cycles-physiques-du-parcours-pmmu-2026-11-28) |
| MC68030 : invalidation D-cache sur une écriture partielle avec write allocation | [Écriture partielle et write allocation](../extern/moira/NEOST_VENDOR.md#mc68030--écriture-partielle-et-write-allocation-2026-11-28) |
| MC68030 : l'instruction reprise après un cycle de donnée complété par le gestionnaire s'exécute avant l'interruption en attente et avant la trace d'un RTE tracé (`Moira::execute`, sans champ nouveau ; PR amont #60). Depuis l'épingle `b0c0c0f7`, la PR #60 termine la reprise dans `execRte` ; le chemin lent de NeoST ne sert plus qu'aux complétions encore en attente dans les anciens états v88. | [Interruption en attente au RTE d'un cycle complété](../extern/moira/NEOST_VENDOR.md#mc68030--interruption-en-attente-au-rte-dun-cycle-complété-2026-12-03), [mise à jour amont `b0c0c0f7`](../extern/moira/NEOST_VENDOR.md#mise-à-jour-amont-du-2026-12-06--5011f37f--b0c0c0f7) |
| MC68030 : délégué `cback` (CBACK) consulté avant une rafale de remplissage des caches, défaut vrai ; surchargé pour le TT (TT-RAM seule) | [Délégué `cback`](../extern/moira/NEOST_VENDOR.md#mc68030--délégué-cback-rafale-de-remplissage-acquittée-par-le-système-2026-12-04) |
| MC68030 : adresse de l'étage B (SP + $24) dans la trame $B d'un défaut de prefetch ; défaut sur la cible d'un changement de flot pris après l'instruction (SR chargé, PC = cible), drapeau `BusError::atTarget` | [Défaut de prefetch, étage B](../extern/moira/NEOST_VENDOR.md#mc68030--défaut-de-prefetch-adresse-de-létage-b-et-cible-dun-changement-de-flot-2026-12-04) |
| MC68030 : BRA en 6 horloges (`execBra`, [B] MC68030 UM § 11.6.15), la colonne 68020 garde 10 ; opérande servi par le cache de données : calcul d'adresse d'une horloge plus court (`readOp`, sauf `(xxx).L`, [B] UM § 11.4 règles 1b-1c), drapeaux transitoires `Moira::dataCacheHit` et `DCache::lastHit` | [BRA et remise du cache de données](../extern/moira/NEOST_VENDOR.md#mc68030--bra-et-remise-du-cache-de-données-sur-le-calcul-dadresse-2026-12-04) |
| MC68030 : `Moira::operandSeq`, numéro du transfert d'opérande incrémenté à l'entrée de `read`/`write` (`C68020`), lu par `bus030Cycle` pour séparer deux opérandes consécutifs ; remise du cache de données refusée au format complet de l'extension (`readOp`, [B] UM § 11.6.1 queue 0) | [Numéro du transfert d'opérande](../extern/moira/NEOST_VENDOR.md#mc68030--numéro-du-transfert-dopérande-pour-lhôte-2026-12-05) |
| MC68030 : JSR, BSR, RTD par `fullPrefetchAt` et `jumpToVector` avec `atTarget` (défaut à la cible pris après l'instruction ou l'exception) ; trame $B : étage B en SP + $24 toujours posé (PC + 4 par défaut), FC + RC pour un mot fautif en PC + 2, images des étages relues à ces adresses | [Défaut à la cible de JSR, BSR, RTD](../extern/moira/NEOST_VENDOR.md#mc68030--défaut-à-la-cible-de-jsr-bsr-rtd-et-du-gestionnaire-dexception--étage-b-2026-12-05) |
| MC68030 : remise du cache de données selon le tableau fiea (`Moira::fieaImm`, posé par ADDI/SUBI/ANDI/ORI/EORI/CMPI, BTST/BCHG/BCLR/BSET `#`, MULS.L/MULU.L, DIVS.L/DIVU.L, CMP2 ; refusée pour les formes fiea à queue 0, [B] UM § 11.6.2) | [Remise du cache de données selon la forme fiea](../extern/moira/NEOST_VENDOR.md#mc68030--remise-du-cache-de-données-selon-la-forme-fiea-2026-12-05-lot-fin) |
| MC68030 : images des étages de la trame $B lues par `mmu.peek` (sans entrée d'ATC, bit U ni cycle de bus) | [Images des étages lues sans effet de bord](../extern/moira/NEOST_VENDOR.md#mc68030--images-des-étages-lues-sans-effet-de-bord-2026-12-05-lot-fin) |
| MC68030, recouvrement lecture puis écriture dans MOVE.W entre adresses indirectes (simples ou post-incrémentées), cache d’instructions actif. MC68030 UM § 11.3.4, équation 11-2. Garde de durée dans `testFalconDspWordRead`, contrôle du débit ST-RAM long par NemBench. | [Recouvrement interne de MOVE.W](../extern/moira/NEOST_VENDOR.md#mc68030-recouvrement-interne-de-movew-2026-12-10) |
| MC68030 : `MOVE.L (An)[+],(An)[+]` recouvre une horloge de sa lecture, comme `MOVE.W` ([A] rapporté : NemBench 2.1, Falcon 68030 à 16 MHz de Xerus, 640 × 400 en 2 couleurs sur RGB, copie 32 bits à 3,336 Mo/s, Atari-Forum p=212022 du 15 juin 2012, copie dans `docs/archive/recherche-2026-12-10/chasse/atari-forum_p212023_posts.txt`, [débits ST-RAM du Falcon](HARDWARE_SOURCES.md#nembench-21--débits-st-ram-du-falcon-et-du-tt) ; [F] l'horloge unique est ajustée sur ce débit, une capture du bus pendant cette copie la trancherait) | [Recouvrement interne de MOVE.W](../extern/moira/NEOST_VENDOR.md#mc68030-recouvrement-interne-de-movew-2026-12-10) |
| MC68030 : MOVE et MOVEA au tableau du 68030 (`Moira::moveCache030`, `feaCache030`, `is030` ; `execMove0`, `execMove2`-`execMove8`, `execMovea`), [B] MC68030 UM § 11.6.1 et 11.6.6 : la colonne 68020 comptait une horloge de plus par accès mémoire (225 cases) ; la colonne 68020 reste celle des autres modèles | [MOVE et MOVEA au tableau du 68030](../extern/moira/NEOST_VENDOR.md#mc68030--move-et-movea-au-tableau-du-68030-2026-12-10) |
| MC68030, TT0/TT1.CI pris en compte avec TC.E à zéro avant tout accès aux tables. MC68030UM § 9.7.3, contrôle par le compteur MFP du Falcon et DSPBench 3.0b. | [Traduction transparente avec TC.E à zéro](../extern/moira/NEOST_VENDOR.md#mc68030-registres-de-traduction-transparente-avec-tce-à-zéro) |
| MC68030, immédiats arithmétiques, logiques et CMPI vers Dn, durée de lecture de l’opérande selon sa taille (MC68030 UM § 11.6.2 et 11.6.9). | [Immédiats vers registre de données](../extern/moira/NEOST_VENDOR.md#mc68030-immédiats-vers-registre-de-données-2026-12-11) |
| MC68030, autres familles au tableau du manuel (`feaCache030`, `fieaCache030`, `ceaCache030`, `cieaWord030`, `jeaCache030`, `eaFull`), multiplications et divisions (`mulWord030`), décalages de registre sans le nombre de bits, adressages doublement indirects ([B] MC68030 UM § 11.6). Tout est gardé par `C68020` et `is68030()` : le 68000 et le 68010 ne changent pas. | [Autres familles au tableau du manuel](../extern/moira/NEOST_VENDOR.md#mc68030-autres-familles-au-tableau-du-manuel-2026-12-27) |
| MC68030, format complet : `(d16,An[,Xn])` et `([d16,An]…)` deux horloges sous la ligne `(d16,B)` (`penaltyCycles`, [B] MC68030 UM § 11.6.1 p. 11-27 et § 11.6.3 p. 11-31) | [Autres familles au tableau du manuel](../extern/moira/NEOST_VENDOR.md#mc68030-autres-familles-au-tableau-du-manuel-2026-12-27) |
| MC68030 : CHK, CHK2, CMP2, CAS, CAS2, MOVES et champs de bits au tableau du 68030 ([B] MC68030 UM § 11.6.7, 11.6.8, 11.6.14, 11.6.16) ; contrôles dans `testFalconFamilies` et `testFalconCasMovesChk` | [Autres familles au tableau du manuel](../extern/moira/NEOST_VENDOR.md#mc68030-autres-familles-au-tableau-du-manuel-2026-12-27) |
| MC68030 : le cache de données garde les opérandes relatifs au PC et compare FC0 à FC2 ([B] MC68030 UM § 6.1.2, p. 6-6) ; format d'état 115 ; `testFalconPcRelativeDataCache` | [Cache de données, opérandes relatifs au PC](../extern/moira/NEOST_VENDOR.md#mc68030--cache-de-données-opérandes-relatifs-au-pc-et-code-de-fonction-2026-12-31) |

L'amont a intégré à l'épingle `990e3d57` l'écriture partielle avec write allocation (PR #66) et TT0/TT1.CI avec TC.E à zéro
(PR #65), d'après [Mise à jour amont `990e3d57`](../extern/moira/NEOST_VENDOR.md#mise-à-jour-amont-du-2026-12-11--990e3d57) : ces deux lignes restent
tant que le `diff` ci-dessous les montre.

Le moyen le plus sûr : un `diff` de `extern/moira/Moira` contre le pin officiel, en mode 68000.
