# Porte d'échange du cœur 68000 (Moira de NeoST → Moira officiel)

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
# 1. Sur la base immédiate du portage, avec l'ancien cœur et le palier full vert :
python3 tools/cpu_swap_gate.py --record /chemin/gate.json      # toutes les suites
# 2. Sur le commit de l'échange :
python3 tools/cpu_swap_gate.py --check  /chemin/gate.json      # les suites de la référence
# Localiser : la commande d'un scénario, pour --trace F --trace-from N --regs --irq
python3 tools/cpu_swap_gate.py --show replay/golden_axe_ste
python3 tools/cpu_swap_gate.py --list --suite megaste
```

La référence du portage a été enregistrée avec le binaire de son parent `4bccff0f` :
68 étalons, 29 parcours, 294 scénarios de collection et 42 sondes Mega STE, soit
433 scénarios. Pour la référence historique de la 0.6.5 publiée (`b3ced823`),
utiliser le binaire et le corpus du tag. Les empreintes restent hors Git.

La porte a été éprouvée le 2026-11-10 (commit `8dcbf65`) : accord contre elle-même ;
`NEOST_MFP_BATCH=0` est vu en `machine` seul, sur plusieurs scénarios ; `NEOST_IPLDELAY=1`
en `machine` et `cpu` dès la trame 10.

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

Le contrat relevé le 2026-11-10 dans `src/core/Cpu68k.cpp` (classe `NeostMoira`) est
maintenu en mode 68000 lors de chaque import.

### Mots du bus CPU pour la vidéo

Depuis le correctif Ika du 15 novembre 2026, les adaptateurs mémoire transmettent
chaque mot observé à `Bus::latchCpuDb(value, busOfClock(getClock()))`. Les octets
conservent la duplication sur les deux voies du modèle existant. Le nouveau cœur
doit préserver la valeur **et la date en cycles bus** : la vidéo consulte cet
historique pour la RAM absente. L’historique entre dans l’état machine depuis la v68.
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
par la porte. `ciin` est surchargé depuis le 2026-12-04 pour le TT seul : la porte ne
voit pas d'écart sur ST, STE et Falcon, où il rend toujours faux.

### Membres internes touchés

`clock`, `reg`, `queue`, `ipl`, `iplPrev`, `iplChangeClock(Prev)`, `iplDelay2/4`,
`iplDeferred`, `stopGraceUntil`, `fcl`, `readBuffer`, `flags` ; méthodes `pollIpl`,
`irqDeliverable`, `faultOrHalt`. Ils servent au save-state et à la prise d'IPL : un
renommage dans l'amont se reporte ici, une disparition demande un équivalent.
Sur 68030 (`serialize030`) : `budget`, `iCache`, `dCache`, `mmu.mmu030` (CRP, SRP, TC,
TT0/1, MMUSR, ATC), `fpu` (registres, FPCR/FPSR/FPIAR, environnement), `restart`
(reprise d'instruction après bus error) et `dataCycle` (cycle de donnée complété par
le gestionnaire, format v70 ; v71 : `completed`, `pc`, `addr`, `ssw`, `data` seulement,
la trame de bus error étant relue au RTE). `rmwCycle` (vrai pendant CAS/CAS2/TAS,
garde `RmwGuard`, amont depuis la PR #56) est transitoire, remis à faux au reset, hors état. Un champ d'état ajouté par
l'amont à l'un d'eux entre dans `serialize030`, avec une nouvelle version de format.
La carte de chaleur et les plages surveillées lisent `instrStreamRead()` (patch NeoST :
`getFC()`, `fcSource` et le drapeau `pcRelData`) pour séparer le flux d'instructions des
lectures de données ; rien de cela n'entre dans l'état. La carte mesure la longueur d'une
instruction par `disassemble`, à travers `read16Dasm` (opcode exécuté substitué).

### Instruction garée (coroutine de `runFrame`)

Depuis le 2026-11-11, `Machine::runFrame` tourne sur une pile à part (`src/core/EmuFiber`) :
quand un blit HOG parti dans une instruction franchit la fin de trame, la trame est close à
son heure et la pile est **suspendue au milieu de l'instruction**, depuis `sync()` (Moira →
`sync` → `Blitter::onSlice` → `Scheduler::syncToRollingFrames` →
`Machine::rollFrameInInstruction_`). Aucun patch de Moira ; le cœur doit seulement :

- tolérer qu'une instruction soit suspendue puis reprise **sur le même fil** entre deux
  appels hôte — aucun état lié à l'adresse de pile ou au fil ;
- laisser traverser `execute()` une exception qui ne dérive **pas** de `std::exception`
  (`EmuFiber::Abort`, levée pour abandonner une instruction garée au reset ou à la
  destruction). Les gardes d'exécution de Moira traitent les fautes dérivées de
  `std::exception`. Un `catch (...)` interne peut libérer un verrou, puis doit
  relancer l'exception pour permettre l'abandon.

`tools/check_hog_park.py` (palier `fast`) vérifie l'accord à l'octet avec une exécution d'un
seul tenant (`NEOST_NO_FIBER=1`), le refus de l'état pendant le garage et l'abandon au reset.

### Patches de NeoST à vérifier à chaque import

Détail et preuves → `extern/moira/NEOST_VENDOR.md`. Origine des adaptations à confronter à chaque pin :

| Date | Patch |
|------|-------|
| 2026-07-03 | STOP sensible au niveau |
| 2026-07-08 | reset gardé |
| 2026-07-11 | watchpoints masqués au bus 24 bits |
| — | `NEOST_IPLFETCH` (reconnaissance IPL différée), hooks d'IACK, `NEOST_EXC_DIAG` |
| 2026-10-01 | `illegalOpcodeHook` |
| 2026-10-19 | `willProcessFault` |
| 2026-10-20 | double rechargement ANDI/ORI/EORI #,SR/#,CCR et MOVE to CCR ; DIVU/DIVS : cycles avant le préfetch ; DIVS sans comportement indéfini |
| 2026-10-22 | STOP+8 : retenue d'IRQ de 4 cycles après STOP |
| 2026-11-03 | ordre des accès d'après fx68k (MOVEM, ADD/SUB.L mémoire, ADDX/SUBX.L, DBcc, JSR, trame de groupe 0, reset +2) |
| 2026-11-09 | `<cstdlib>` explicite (Emscripten 7) |
| 2026-11-28 | MC68030 : code de fonction des cycles physiques du parcours PMMU (TT) |
| 2026-11-28 | MC68030 : invalidation D-cache sur une écriture partielle avec write allocation |
| 2026-11-29 | drapeau `pcRelData` : lecture de donnée relative au PC (`readM`), pour la carte de chaleur |
| 2026-11-30 | watchpoints de plage typés : `Debugger::watchRanges`, `watchpointMatches(addr, S, access)`, type passé par les cinq sites du chemin de données |
| 2026-11-30 | ~~MC68030 : adresse LOGIQUE du cycle fautif dans la trame de faute de donnée~~ — intégré par l'amont (PR #55), plus un patch depuis `57a7035f` |
| 2026-11-30 | `pcRelData` aussi sur le mot lu en trop par MOVEM (68000) en mode relatif au PC |
| 2026-11-30 | délégué `watchAddress` (comparaison des watchpoints sur adresse normalisée) ; `instrStreamRead()` : MOVES en espace programme = donnée ; doc de `WatchAccess::FETCH` corrigée |
| 2026-11-30 | ~~MC68030 : trame de bus error autoportante et bit RM de CAS/CAS2/TAS~~ — intégré par l'amont (PR #56), plus un patch depuis `57a7035f` |
| 2026-11-30 | épingle `57a7035f` : appel amont `didChangePC` placé dans le `try` du reset gardé ; `acceptsTasWrite` sous le verrou TAS ; `illegalOpcodeHook` avant `handleIllegal` |
| 2026-12-03 | épingle `5011f37f` (PR #58, cycles RMC du MMU 68030) : aucun patch ajouté ni retiré |
| 2026-12-03 | MC68030 : les lectures d'instruction de CAS, CAS2 et TAS ne sont pas des cycles RMC pour le MMU (régression de la PR #58 ; PR amont #59) |
| 2026-12-03 | MC68030 : l'instruction reprise après un cycle de donnée complété par le gestionnaire s'exécute avant l'interruption en attente et avant la trace d'un RTE tracé (`Moira::execute`, sans champ nouveau ; PR amont #60) |
| 2026-12-06 | épingle `b0c0c0f7` : #59 identique à la copie locale. #60 termine la reprise dans `execRte` ; le chemin lent de NeoST ne sert plus qu'aux complétions encore en attente dans les anciens états v88. |
| 2026-12-08 | épingle `6fe85982` (ATC du 68040 à ensembles, timing de CHK du 68010) : aucun patch ajouté ni retiré ; `serialize040` suit les compteurs de remplacement, format d'état v89 ; porte en accord sur 436 scénarios contre `7b31c5fd` |
| 2026-12-04 | MC68030 : délégué `cback` (CBACK) consulté avant une rafale de remplissage des caches, défaut vrai ; surchargé pour le TT (TT-RAM seule) |
| 2026-12-04 | MC68030 : adresse de l'étage B (SP + $24) dans la trame $B d'un défaut de prefetch ; défaut sur la cible d'un changement de flot pris après l'instruction (SR chargé, PC = cible), drapeau `BusError::atTarget` |
| 2026-12-04 | MC68030 : BRA en 6 horloges (`execBra`, [B] MC68030 UM § 11.6.15), la colonne 68020 garde 10 ; opérande servi par le cache de données : calcul d'adresse d'une horloge plus court (`readOp`, sauf `(xxx).L`, [B] UM § 11.4 règles 1b-1c), drapeaux transitoires `Moira::dataCacheHit` et `DCache::lastHit` |
| 2026-12-05 | MC68030 : `Moira::operandSeq`, numéro du transfert d'opérande incrémenté à l'entrée de `read`/`write` (`C68020`), lu par `bus030Cycle` pour séparer deux opérandes consécutifs ; remise du cache de données refusée au format complet de l'extension (`readOp`, [B] UM § 11.6.1 queue 0) |
| 2026-12-05 | MC68030 : JSR, BSR, RTD par `fullPrefetchAt` et `jumpToVector` avec `atTarget` (défaut à la cible pris après l'instruction ou l'exception) ; trame $B : étage B en SP + $24 toujours posé (PC + 4 par défaut), FC + RC pour un mot fautif en PC + 2, images des étages relues à ces adresses |
| 2026-12-05 | MC68030 : remise du cache de données selon le tableau fiea (`Moira::fieaImm`, posé par ADDI/SUBI/ANDI/ORI/EORI/CMPI, BTST/BCHG/BCLR/BSET `#`, MULS.L/MULU.L, DIVS.L/DIVU.L, CMP2 ; refusée pour les formes fiea à queue 0, [B] UM § 11.6.2) ; images des étages de la trame $B lues par `mmu.peek` (sans entrée d'ATC, bit U ni cycle de bus) |
| 2026-12-10 | MC68030, recouvrement lecture puis écriture dans MOVE.W entre adresses indirectes (simples ou post-incrémentées), cache d’instructions actif. MC68030 UM § 11.3.4, équation 11-2. Garde de durée dans `testFalconDspWordRead`, contrôle du débit ST-RAM long par NemBench. |
| 2026-12-10 | MC68030 : MOVE et MOVEA au tableau du 68030 (`Moira::moveCache030`, `feaCache030`, `is030` ; `execMove0`, `execMove2`-`execMove8`, `execMovea`), [B] MC68030 UM § 11.6.1 et 11.6.6 : la colonne 68020 comptait une horloge de plus par accès mémoire (225 cases) ; la colonne 68020 reste celle des autres modèles |
| 2026-12-09 | ~~MC68040 : écriture fautive (ATC) gardée, instruction terminée, défaut pris avec le PC de la suivante~~ — intégré par l'amont (PR #61), plus un patch depuis `8668f3d8` |
| 2026-12-09 | ~~MMU : accès non aligné à cheval sur deux pages traduit page par page, MA sur 68040~~ — intégré par l'amont (PR #62), plus un patch depuis `8668f3d8` |
| 2026-12-09 | ~~MMU : `*ci` posé sur les chemins à cheval et d'écriture gardée~~ — sans objet depuis `8668f3d8` (le code amont l'initialise) |
| 2026-12-09 | épingle `8668f3d8` (PR #61, #62) : deux patches locaux retirés ; adaptation : type d'accès des watchpoints dans `readAcrossPages`/`writeAcrossPages` ; `serialize040` reprend `writeBacks`, format d'état v90 ; arch-hash et état identiques à `2d238cee^` sur ST, STE, Mega STE, TT et Falcon |
| 2026-12-10 | MC68030, TT0/TT1.CI pris en compte avec TC.E à zéro avant tout accès aux tables. MC68030UM § 9.7.3, contrôle par le compteur MFP du Falcon et DSPBench 3.0b. |
| 2026-12-11 | MC68030, immédiats arithmétiques, logiques et CMPI vers Dn, durée de lecture de l’opérande selon sa taille (MC68030 UM § 11.6.2 et 11.6.9). |
| 2026-12-11 | Épingle `990e3d57`, PR #63 à #67. Les cinq nouveaux cas amont passent sur le cœur intégré (260 assertions). Les empreintes CPU, machine et état complet concordent avec le binaire précédent toutes les 20 trames pendant 200 trames sur ST (TOS 1.04 FR), TT (3.06 UK) et Falcon (4.04). |
| 2026-12-27 | MC68030, autres familles au tableau du manuel (`feaCache030`, `fieaCache030`, `ceaCache030`, `cieaWord030`, `jeaCache030`, `eaFull`), multiplications et divisions (`mulWord030`), décalages de registre sans le nombre de bits, adressages doublement indirects ([B] MC68030 UM § 11.6). Tout est gardé par `C68020` et `is68030()` : le 68000 et le 68010 ne changent pas. |
| 2026-12-28 | MC68000 : `SYNC(2)` de `execAddressError` remis avant la trame, comme l'amont ; PC empilé par TAS sur une faute de lecture dans tous les modes, et un cycle avant sa trame ([A] tables de Dio sur STE) |
| 2026-12-28 | MC68030 : `MOVE.L (An)[+],(An)[+]` recouvre une horloge de sa lecture, comme `MOVE.W` ([A] NemBench, copie sur Falcon) |
| 2026-12-28 | MC68030, format complet : `(d16,An[,Xn])` et `([d16,An]…)` deux horloges sous la ligne `(d16,B)` (`penaltyCycles`, [B] MC68030 UM § 11.6.1 p. 11-27 et § 11.6.3 p. 11-31) |
| 2026-12-28 | MC68030 : CHK, CHK2, CMP2, CAS, CAS2, MOVES et champs de bits au tableau du 68030 ([B] MC68030 UM § 11.6.7, 11.6.8, 11.6.14, 11.6.16) ; contrôles dans `testFalconFamilies` et `testFalconCasMovesChk` |
| 2026-12-31 | MC68030 : le cache de données garde les opérandes relatifs au PC et compare FC0 à FC2 ([B] MC68030 UM § 6.1.2, p. 6-6) ; format d'état 115 ; `testFalconPcRelativeDataCache` |

Le moyen le plus sûr : un `diff` de `extern/moira/Moira` contre le pin officiel, en mode 68000.
