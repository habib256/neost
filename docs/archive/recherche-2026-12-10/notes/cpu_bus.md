# Suites de test et mesures 68000 / 68030 et bus, relevées sur machine réelle

Notes du 2026-12-10. Échelle des grades de NeoST : A = mesure sur machine réelle, B = document
primaire, C = désassemblage de ROM, D = autre émulateur ou RTL, E = affirmé sans source,
F = inconnu. Statut NeoST : « intégré », « partiel » ou « nouveau ». Il a été vérifié dans
`docs/TEST_SOFTWARE.md`, `docs/REFERENCE_LADDER.md`, `docs/FX68K_BENCH.md`,
`docs/CPU_SWAP_GATE.md`, `tools/run_hatari_suite.py`, `tools/run_moira_runner.sh`, `CHANGELOG.md`
et `docs/archive/ETUDE_ACCELERATEURS_FALCON_040_060.md`.

Conclusion générale : **aucune source publique ne vaut, pour le 68000 ou le 68030, les tests du
BLiTTER de Cyprian.** Il faudrait à la fois un programme source publié et des sorties capturées
sur un ST, un TT ou un Falcon réel. La seule source CPU/bus de grade A propre à l'Atari est
`tests/buserror/results` d'Hatari. NeoST en rejoue déjà les quatre machines ST ; les relevés du TT
et du Falcon restent à rejouer. Les grands corpus d'instructions (cputest de WinUAE,
SingleStepTests) tirent leurs attendus d'un émulateur. Ils sont donc de grade D, même quand
l'auteur dit les avoir rapprochés du fer.

## Inventaire des candidats (synthèse)

### Takeaway
Seule source neuve de grade A, CPU et bus Atari : les relevés de bus error du TT et du Falcon,
dans `tests/buserror/results` d'Hatari. Ils sont déjà sur disque et pas encore rejoués. Tout le
reste est D (cputest, SingleStepTests, fx68k), B/E (documents d'ijor, YACHT) ou déjà intégré.

### Cited Findings

| # | Source | Ce qu'elle teste | Origine des attendus | Grade | Licence | Format, taille | Exécution headless | Statut NeoST |
|---|---|---|---|---|---|---|---|---|
| 1 | Hatari `tests/buserror/results/tt_{b,w}.txt`, `fal_{c,n}_{b,w}.txt` | Plages d'E/S `$FF8000-$FFFFFF` qui fautent, en octet et en mot, sur un TT et un Falcon (modes compatible et normal) | Relevés sur machine réelle (readme). Le fichier du Falcon en mode normal a été corrigé à la main en 2021 (carte Magnum) | **A** (tiers, puces non consignées) | GPL v2+ (dépôt Hatari) | `.txt`, liste de plages ; programmes `buserr_b.prg` et `buserr_w.prg` | Même harnais que `run_hatari_suite.py` : il lit `BUSERR_B.TXT`/`BUSERR_W.TXT` sur le disque GEMDOS | **Partiel** : ST, Mega ST, STE et Mega STE rejoués (8 cas) ; TT et Falcon (6 fichiers) non rejoués |
| 2 | cputest de WinUAE (`cputest/`, cible `atari.S` + `makefile.st`) | Registres entiers et FPU, CCR (y compris les drapeaux indéfinis), trames d'exception, bus et address errors, écritures mémoire ; 68000 à 68060 | Générés par le cœur UAE (`gencpu`). L'auteur affirme que le 68000 a été « 100 % confirmé » sur un vrai CPU. Aucun relevé d'exécution publié | **D** (rapproché du fer par l'auteur, sans relevé publié) | GPL v2 (dépôt WinUAE) | `.dat` gzip + `lmem/hmem/tmem.dat` générés localement ; `cputest.ttp` | Sous GEMDOS, `cputest.ttp basic/all` ; un écart s'affiche à l'écran. Il faudrait générer les données avec la carte mémoire ST | **Nouveau** : les images Amiga de Moira ont été écartées (CHANGELOG, A35) ; la cible Atari n'a jamais été jouée |
| 3 | SingleStepTests `m68000` | Une instruction par test : état avant et après, journal des cycles de bus (UDS/LDS) | Générés par le 68000 microcodé de MAME | **D** | MIT | `.json.bin` (+ `decode.py`) ; environ 260 000 tests | Déjà joué par `Smoke` de Moira | **Intégré** (hors paliers) par `tools/run_moira_runner.sh` |
| 4 | SingleStepTests `680x0` (Tom Harte) | Même principe, ancien format | Générés par une implémentation « believed-good » (Clock Signal) ; un banc sur fer y trouve 1 642 écarts sur ASR.b | **D** (erreurs connues) | Aucune licence | JSON, environ 9 Go selon transistorfet | Adaptateur à écrire | **Nouveau**, mais moins sûr que n° 3 |
| 5 | fx68k (Jorge Cwik) | Le 68000 au cycle de bus | RTL | **D** (`rtl`) | GPL v3 | SystemVerilog | Banc Verilator | **Intégré** (`run_fx68k_bench.py`) |
| 6 | `div68kCycleAccurate.c` (ijor, 2005) | Nombre exact de cycles de DIVU et DIVS | Méthode non dite dans le fichier ; reprise par WinUAE puis Hatari | **E** (méthode non sourcée) ; D par les cœurs qui la portent | GPL v2+ | C, une fonction par instruction | Oracle de cycles pour un auto-test | **Nouveau** comme oracle direct |
| 7 | « Instruction prefetch on the 68000 » (ijor, v1.3, 2005) | Ordre préfetch/écriture, code auto-modifiant | Méthode non dite | **E** | « freely distributed as long as is not modified » | HTML | Lecture seulement | **Intégré** de fait (cité dans `MoiraExec_cpp.h:3101,3354`) |
| 8 | YACHT (« Yet Another Cycle Hunting Table ») | Ordre et dates des accès de bus par instruction | Brevet Motorola et « actual hardware testing » non décrit | **E** (brevet = B possible pour l'ordre) | Aucune | `.txt` | Lecture seulement | Non cité dans NeoST |
| 9 | Hatari `tests/cycles/cyccheck` | Appariement et cycles de séquences courtes sur ST couleur 8 MHz | `test_out.txt` sans provenance | **hatari** (D) | GPL v2+ | `.txt` | Déjà rejoué | **Intégré** |
| 10 | Hatari `tests/cpu/int_test` | 30 tests d'arithmétique entière | D'après la suite de Thorsten Otto ; provenance des attendus non dite | **hatari** (D) | GPL v2+ | `.tos` + `.c` | Déjà rejoué | **Intégré** |
| 11 | `68k-test-runner` (transistorfet) | Rejoue ProcessorTests sur un 68000 réel (carte Computie) | Fer réel | Outil, pas de jeu de données | GPL v3 | Python + SQLite | Non applicable | **Nouveau** (méthode) |
| 12 | Relevés A1200 cités dans Moira | PC et SSW de la trame $B d'un fetch impair, sur 68020 | Fer réel (A1200), non publiés | A par ouï-dire, sans données | — | — | — | Intégré de fait dans le code vendorisé (`MoiraExceptions_cpp.h:432-441`) |

Sources du tableau : détaillées dans les sections ci-dessous.

### Inferences
- Ce qui peut monter le plus vite à l'échelon `hardware` : étendre `run_hatari_suite.py` aux
  machines TT (TOS 3.06) et Falcon (modes compatible et normal). Six verdicts A, sans rien
  télécharger, puisque `extern/hatari/tests/buserror/results` est déjà sur disque.
- Pour le CPU nu, rien de public ne dépasse D. Le meilleur rapport coût/valeur est cputest en
  cible Atari. Il exerce le programme sous TOS, dans le vrai plan mémoire de NeoST : trames,
  drapeaux indéfinis, address errors. Ses attendus restent ceux d'UAE.

### Gaps
- Aucun dépôt public ne publie de **sortie de cputest capturée sur un ST, un TT ou un Falcon**.
  Il faudrait un journal d'exécution sur le fer, publié par N. Pomarède ou par un utilisateur
  d'Hatari ; aucune recherche n'en a trouvé.

## cputester de Toni Wilen (WinUAE) : attendus réels ou émulés ? Jeux publiés, licence, usage hors Amiga ?

### Takeaway
Les attendus viennent du cœur CPU d'UAE. Le programme cible rejoue les tests sur un vrai CPU et
signale les écarts. Toni Wilen dit avoir ainsi rapproché le 68000 du fer, cycles compris sur
Amiga. Il ne publie pas de jeu d'attendus figé : chaque utilisateur génère le sien. Le dépôt
porte une cible Atari (STF/STE/TT/Falcon), écrite par Nicolas Pomarède, mais sans mesure de
cycles. Grade **D**.

### Cited Findings
- Origine des attendus : « Tester is based on UAE CPU core (gencpu generated special test core).
  All the CPU logic comes from UAE CPU core. » —
  [cputest/readme.txt @ WinUAE master `91fade10`](https://raw.githubusercontent.com/tonioni/WinUAE/91fade10a1e578476927d396e27b9fea4cdad0a0/cputest/readme.txt)
- Ce qui est vérifié : « All CPU registers… All FPU registers… Generated exception and stack
  frame contents… Memory writes… Cycle counts (68000/68010, Amiga only) ». Bus et address errors
  en option : « Bus error testing requires extra hardware/logic. » — [readme, idem](https://raw.githubusercontent.com/tonioni/WinUAE/91fade10a1e578476927d396e27b9fea4cdad0a0/cputest/readme.txt)
- Rapprochement avec le fer, selon l'auteur, dans le journal du readme :
  - « 09.02.2020 — All 68000 tests are 100% confirmed, including full cycle-count support. »
  - « 16.02.2020 — … All prefetch bus error tests verified. 68000 read bus errors re-verified. »
  - « 15.02.2020 — 68000 re-verified (except bus errors) ».
  - Couverture : « 68000: Complete. Including bus and address error stack frame/register/CCR
    modification undocumented behavior. Full cycle count support. »
  - « 68020: Almost complete (DIV undocumented behavior is not yet known) » et « 68030: Same as
    68020 ».

  Source : [readme](https://raw.githubusercontent.com/tonioni/WinUAE/91fade10a1e578476927d396e27b9fea4cdad0a0/cputest/readme.txt)
- Le journal de WinUAE 4.3.0 beta I (19/10/2019) annonce : « Fixed CPU tester detected
  differences between UAE and real CPUs », « Bus errors emulated, condition codes, stack frame,
  register contents are 100% correct. » La beta IX (14/12/2019) : « Executed full 68000 and 68020
  CPU tester recheck (Including trace and address errors). » — [t2e.pl, recopie des notes de
  beta](https://www.t2e.pl/News/devbuild.406/amiga-winuae-4.2.0-beta-i.20436). Source secondaire :
  la page reproduit les notes de Toni Wilen.
- Limites : MMU jamais (« MMU instructions (Not going to happen) »), ni instructions de cache
  020+, ni FSAVE/FRESTORE. Les cycles se comptent par `0xDFF006`, à ±2 cycles : « Currently only
  supported hardware for cycle counting is 7MHz 68000/68010 PAL Amiga with real Fast RAM. » — [readme](https://raw.githubusercontent.com/tonioni/WinUAE/91fade10a1e578476927d396e27b9fea4cdad0a0/cputest/readme.txt)
- Cible Atari : en-tête « cputester's machine specific support for Atari's STF/STE/TT/Falcon —
  2019/09 Nicolas Pomarede ». Le comptage de cycles y est désactivé : « Not used for now, cycle
  counting is only in Amiga mode ». Le dépôt fournit `makefile.st`, avec
  `m68k-atari-mint-gcc` et la sortie `cputest.ttp`. Dernière modification d'`atari.S` :
  `0a0b254e`, 2020-07-22, « Atari ST fixes. » — [atari.S](https://raw.githubusercontent.com/tonioni/WinUAE/91fade10a1e578476927d396e27b9fea4cdad0a0/cputest/atari.S),
  [makefile.st](https://raw.githubusercontent.com/tonioni/WinUAE/91fade10a1e578476927d396e27b9fea4cdad0a0/cputest/makefile.st),
  [historique](https://github.com/tonioni/WinUAE/commits/master/cputest/atari.S)
- Jeux d'attendus : pas de jeu publié. Chaque utilisateur les génère avec `cputestgen.ini`
  (« Update cputestgen.ini to match your CPU model, memory settings etc. ») — [readme](https://raw.githubusercontent.com/tonioni/WinUAE/91fade10a1e578476927d396e27b9fea4cdad0a0/cputest/readme.txt).
  Moira range dans `Tests/CpuTester/` des « Test images (ADF and HDF) that have been created with
  Toni Wilen's cputester. They run inside an Amiga emulator and are not part of the build. » — [Moira Tests/README.md](https://raw.githubusercontent.com/dirkwhoffmann/Moira/master/Tests/README.md)
- Licence : le dépôt WinUAE est sous GPL v2 (API GitHub : `"spdx_id":"GPL-2.0"`) ; `atari.S` ne
  porte pas de mention propre — [tonioni/WinUAE](https://github.com/tonioni/WinUAE)
- Usage hors Amiga : un enrobage MIT existe pour d'autres émulateurs et les FPGA —
  [emoon/m68k_cpu_tester_api](https://github.com/emoon/m68k_cpu_tester_api)
- Statut NeoST :
  - Le CHANGELOG note « `Cputester` écarté (disquettes Amiga pour vAmiga) ».
  - L'étude archivée relève la cible Atari (« `cputest/atari.S`, « STF/STE/TT/Falcon »,
    N. Pomarède, `makefile.st` ») et la note « D (attendus du cœur UAE) tant que non rejoués sur le
    fer ».

  Sources : `/Users/gistair/src/neost/CHANGELOG.md:5384` (depuis le 2027-01-01 : `docs/archive/CHANGELOG_0.6.md`, entrée du 2026-10-20) ;
  `/Users/gistair/src/neost/docs/archive/ETUDE_ACCELERATEURS_FALCON_040_060.md:373`.

### Inferences
- Pour NeoST :
  1. Générer un jeu 68000 avec la carte mémoire d'un ST. La mémoire basse et la RAM de test sont
     libres sous TOS, la haute mémoire est absente.
  2. Lancer `cputest.ttp` depuis le disque GEMDOS du headless.
  3. Lire le verdict à l'écran (capture ou OCR) ou par un code de sortie.

  Cela donnerait un verdict `hatari`/D et couvrirait les trames de bus et d'address error dans le
  vrai plan mémoire, ce que le Runner de Moira ne voit pas.
- Les dires de l'auteur (« 100% confirmed ») ne valent pas A dans NeoST. Le fer a servi à
  corriger le générateur, mais aucun relevé n'est publié, et les cycles n'ont été confirmés que
  sur Amiga (bus à 7 MHz, sans les états d'attente du ST).
- Sur TT et Falcon (68030), cputest ne couvre que la sémantique des entiers et de la FPU. Il ne
  dit rien de la PMMU, des caches ni du bus.

### Gaps
- Le fil EAB où Toni Wilen décrit sa vérification sur le fer n'a pas été trouvé par la recherche.
  Les machines exactes restent non consignées dans ce qui a été lu : A500 ? CPU de quelle
  révision ? Quelles cartes 020, 030, 040, 060 ?
- On ne sait pas si `cputest.ttp` a été exécuté sur un vrai ST, TT ou Falcon, ni si un journal
  existe. Le TOS rend-il la main à `cputest` sous une bus error provoquée ? Rien de sourcé.
- `cputest/readme.txt` avertit : « TAS test will return wrong results if test RAM region is not
  fully TAS read-modify-write special memory access compatible ». Le comportement du TAS sur la
  RAM ST n'est pas sourcé ici.

## SingleStepTests / ProcessorTests (Tom Harte) pour le 68000 : comment les attendus ont-ils été produits ? Licence ?

### Takeaway
Ce sont deux jeux distincts, d'origine émulée tous les deux, donc de grade **D**.
- `680x0` (Tom Harte) vient de son émulateur Clock Signal. Il n'a pas de licence, et un banc sur
  fer réel y trouve des erreurs de drapeaux.
- `m68000` vient du 68000 microcodé de MAME, sous licence MIT. NeoST le joue déjà via `Smoke` de
  Moira.

### Cited Findings
- `680x0`, méthode : « To generate each test set, an implementation is used that: conforms to all
  available documentation… passes all other published test sets; and has been verified by usage in
  an emulated machine. » — [SingleStepTests/680x0 README](https://github.com/SingleStepTests/680x0)
  (dernier push 2024-05-14 ; pas de fichier LICENSE, champ `license` vide à l'API GitHub).
- Ancêtre dans Clock Signal : « All tests are randomly generated, and the end results were
  achieved empirically using a believed-good 68000 emulation. Some have subsequently been patched
  as and when 68000 emulation faults are found. » — [CLK, « 68000 Comparative Tests » (miroir
  applefritter)](https://git.applefritter.com/6502/CLK/src/commit/01851874ea5d945c8e2f9e9d5e2ddcd62283ab7d/OSBindings/Mac/Clock%20SignalTests/68000%20Comparative%20Tests)
  (lu au travers d'un résumé de recherche ; page non ouverte en entier).
- `m68000` : « Generated using the microcoded core in MAME. STATUS: all of the tests except TAS and
  TRAPV are verified as good. » « TAS doesn't properly handle the special 5-cycle TAS
  read-modify-write timing. » « Any bugs that exist in Mame's microcoded M68000 emulator will
  exist here too. » Licence « MIT License, Copyright (c) 2024 SingleStepTests ». Épingle
  `64b25311`, 2024-08-01. — [SingleStepTests/m68000](https://github.com/SingleStepTests/m68000)
- Contre-épreuve sur le fer : « The ASR.b instructions are showing that 1642 tests don't match
  what the hardware is doing, and I think the hardware is correct… the test thinking the extend
  and carry flags shouldn't be set, but the hardware thinking they should. » Le banc tourne sur
  le SBC Computie, par liaison série ; licence GPL v3. —
  [transistorfet/68k-test-runner](https://github.com/transistorfet/68k-test-runner)
- Moira : `Smoke` « Runs the 68000 against the SingleStepTests suite (about 260,000 tests recorded
  from MAME) ». La même page précise : « MAME's expected results differ from the real hardware in
  a few places. » — [Moira Tests/README.md](https://raw.githubusercontent.com/dirkwhoffmann/Moira/master/Tests/README.md)
- Statut NeoST : `tools/run_moira_runner.sh` (épingle `8668f3d8`) bâtit les suites amont, dont
  `Tests/Smoke` et `Tests/SST`. `docs/FX68K_BENCH.md:17` cite le « corpus d'instructions
  individuelles du 68000 enregistré sous MAME ». L'étude archivée note « `m68000` MIT ; autres
  sans licence ». Sources : `/Users/gistair/src/neost/tools/run_moira_runner.sh:12-18` ;
  `/Users/gistair/src/neost/docs/archive/ETUDE_ACCELERATEURS_FALCON_040_060.md:372`.

### Inferences
- Les attendus de `m68000` restent D. Ce corpus apporte la cohérence avec MAME, pas la vérité du
  silicium. Pour TAS et TRAPV, l'auteur lui-même dit le corpus faux.
- `680x0` n'apporte rien de plus que `m68000`. Il a des erreurs connues et pas de licence : ne pas
  le redistribuer dans le dépôt.

### Gaps
- Aucune exécution publiée de `m68000` (format MAME) sur un 68000 réel n'a été trouvée. Le banc de
  transistorfet n'a publié que ASL.b et ASR.b, sur l'ancien format.

## Jorge Cwik (ijor) : mesures au niveau du microcode, recherches sur le bus, le préfetch et les exceptions, programmes de test sur ST

### Takeaway
ijor publie du code et des documents : fx68k (RTL), le calcul exact des cycles DIVU/DIVS, une étude
du préfetch. Aucun de ces textes ne décrit de protocole de mesure ni ne joint de relevé brut d'un
ST. Grade **D** pour le RTL, **E** pour les documents dans l'état publié. Aucun programme de test
avec relevés sur ST n'a été trouvé à son nom.

### Cited Findings
- fx68k : « FX68K is a 68000 cycle exact compatible core. At least in theory, it should be
  impossible to distinguish functionally from a real 68K processor. » « The only feature that is
  not implemented yet is bus retry using the external HALT input signal. » « It was designed to
  replace an actual chip on a real board. This wasn't yet tested however… » Licence GPL v3. —
  [ijor/fx68k README](https://github.com/ijor/fx68k)
- DIVU/DIVS, fichier `div68kCycleAccurate.c` :
  - « Compute exact number of CPU cycles taken by DIVU and DIVS on a 68000 processor. Copyright (c)
    2005 by Jorge Cwik » ; licence GNU GPL v2 « or (at your option) any later version ».
  - Bornes : « DIVU: Overflow (always): 10 cycles. Worst case: 136 cycles. Best case: 76 cycles.
    DIVS: Absolute overflow: 16-18 cycles… Worst case: 156 cycles. Best case without signed
    overflow: 122 cycles », « (Note the difference with the documented range.) ».
  - Le fichier ne dit pas comment ces chiffres ont été obtenus.

  Source : [pasti.fxatari.com/68kdocs/div68kCycleAccurate.c](http://pasti.fxatari.com/68kdocs/div68kCycleAccurate.c)
- La page d'index ne dit rien de la méthode non plus. Elle crédite seulement « Toni Wilen and
  Russell Hayward ». — [pasti.fxatari.com/68kdocs/](http://pasti.fxatari.com/68kdocs/)
- Préfetch, « Instruction prefetch on the Motorola 68000 processor, Version 1.3, Copyright © 2005
  by Jorge Cwik » :
  - Conditions de diffusion : « This documented may be freely distributed as long as is not
    modified in anyway. »
  - Contenu : « All bus accesses, including prefetch ones, are fixed in microcode… for a specific
    opcode, prefetchs are always executed exactly at the same cycles. » Exemple Atari : « in an
    Atari ST with 4 MB of RAM, this will trigger a bus error. »
  - Le document ne décrit pas de banc de mesure.

  Source : [68kPrefetch.html](http://pasti.fxatari.com/68kdocs/68kPrefetch.html)
- ijor, sur gendev, le 5 juin 2019 :
  - Sur un test générique : « I doubt there is a generic test suit like that. »
  - Sur la division : « There is no simple formula for computing DIV timing. »
  - Sur la multiplication : « MUL timing might sound weird, but it is accurate as documented. »
  - Nemesis, dans le même fil, sur son test de timing du bus : « it only worked (on hardware)
    about 98% of the time ». Il ne l'a pas publié.

  Source : [gendev.spritesmind.net, « 68K cycle timing test ROM? »](https://gendev.spritesmind.net/forum/viewtopic.php?p=35561)
- YACHT, le 21 mai 2013. Nemesis dit qu'il s'appuie sur « the patent information on the internal
  operation of the M68000 » et sur « actual hardware testing ». Il cite l'auteur : « Most of the
  technical things written in it have been proven to be right by years of practice on real
  hardware. » Original sur atari-forum t=24710 (inscription requise), miroir
  `nemesis.hacking-cult.org/MegaDrive/Documentation/Yacht.txt`. Aucune licence. —
  [gendev.spritesmind.net, « New Documentation: M68000 microcode-level bus access
  timing »](https://gendev.spritesmind.net/forum/viewtopic.php?p=19775)
- Statut NeoST :
  - fx68k est intégré à l'échelon `rtl` (`run_fx68k_bench.py`, 48 variantes, épingle `0602ee46`).
  - Le document sur le préfetch est cité dans le cœur vendorisé (« Source:
    http://pasti.fxatari.com/68kdocs/68kPrefetch.html »).
  - YACHT et `div68kCycleAccurate.c` n'apparaissent dans aucune doc NeoST.

  Sources : `/Users/gistair/src/neost/docs/REFERENCE_LADDER.md:41,60` ;
  `/Users/gistair/src/neost/extern/moira/Moira/MoiraExec_cpp.h:3101,3354`.

### Inferences
- `div68kCycleAccurate.c` peut servir d'**oracle indépendant du cœur** dans `neost-selftest`. On
  balaie des couples dividende/diviseur et on compare les cycles de Moira. Le grade reste E pour la
  méthode : ce n'est pas un relevé. Le fichier est sous GPL v2+, compatible avec une réécriture en
  test.
- YACHT : la partie tirée du brevet pourrait valoir B pour l'ordre des accès, si l'on retrouve le
  numéro du brevet. Les corrections « d'expérience » restent E.

### Gaps
- Aucun relevé brut d'ijor sur ST n'a été trouvé : capture d'analyseur logique, programme de test
  sur fer. Un résumé de recherche lui prête cette phrase sur la gigue HBL/VBL d'atari-forum : « The
  jitter is not random, it is deterministic and predictable (well, at least it is so in my ST) ».
  Le message source n'a pas été ouvert (atari-forum, protégé par Cloudflare) ; la citation est à
  vérifier avant tout emploi.
- L'origine de la microROM et de la nanoROM de fx68k (photo de puce décapsulée ? transcription ?)
  n'est pas dite dans le README lu.

## Tests d'address et de bus error, trames, préfetch, latence d'IRQ, TAS, MOVEP, divisions sur ST/STE/TT/Falcon réels

### Takeaway
Seule la carte des bus errors MMIO d'Hatari (`tests/buserror`) est documentée comme relevée sur de
vraies machines. Elle couvre aussi le TT et le Falcon, que NeoST ne rejoue pas encore. Les autres
tests d'Hatari (`cycles`, `cpu`) n'ont pas de provenance. Aucune suite publique trouvée ne mesure
sur ST la latence d'IRQ, TAS, MOVEP ou la durée des divisions.

### Cited Findings
- `tests/buserror/readme.txt`, Hatari @ `36a8acf0` (local) : « The programs in this directory can
  be used to test the IO memory addresses which cause a bus error on a real machine… In the
  "results" folder, there are sample files that have been taken on real machines. Note that the
  Falcon has two bus modes (STE compatible and normal), so there are two sets of results for the
  Falcon available. » — `/Users/gistair/src/neost/extern/hatari/tests/buserror/readme.txt` ;
  amont [hatari/tests/buserror](https://github.com/hatari/hatari/tree/main/tests/buserror)
- En-têtes des fichiers : `tt_b.txt` « (on a TT with TOS 3.06) » ; `fal_c_b.txt` « (Falcon,
  compatible mode) » ; `fal_n_w.txt` « (Falcon, normal mode) ». — `extern/hatari/tests/buserror/results/`
- Correction du Falcon (Hatari `95ba6079`, 2021-04-24) : « The original bus error listing has been
  taken on a Falcon with a Magnum fast RAM card that intercepts the addresses between 0xff8060 and
  0xff8063. Stock Falcons generate a bus error here. Thanks to Christian Zietz for the hint! »
  Le relevé est donc en partie corrigé à la main d'après un témoignage. —
  [hatari commit 95ba6079](https://github.com/hatari/hatari/commit/95ba60799cb9edc8f9ef77cc2f6aa07b33db40bf)
- Contributeurs des relevés : Mega ST4 « thanks to MasterOfGizmo » (`d535c47d`, 2014-12-15) ;
  Mega STE4 « thanks to Cyprian Konador » (`7d952d66`, 2014-12-24). — `git log` de
  `extern/hatari/tests/buserror/results/`
- Statut NeoST : `run_hatari_suite.py` ne joue que `st`, `megast`, `ste` et `megaste`, en octet et
  en mot (8 cas `hardware`). Les relevés `tt_*` et `fal_*` ne sont pas rejoués. La ligne de
  `REFERENCE_LADDER.md` nomme pourtant le Falcon parmi les machines des fichiers. —
  `/Users/gistair/src/neost/tools/run_hatari_suite.py:58-68` ;
  `/Users/gistair/src/neost/docs/REFERENCE_LADDER.md:28`
- `tests/cycles/cyccheck.s` : « Check CPU cycles. Note that this test only runs in 8 MHz ST color
  modes! » Le commit d'origine (`db667c5e`, 2018-05-20, « Add a tester for CPU cycles ») ne dit pas
  d'où vient `test_out.txt`. NeoST le range en `hatari`. —
  `/Users/gistair/src/neost/extern/hatari/tests/cycles/cyccheck.s:1` ;
  `/Users/gistair/src/neost/docs/REFERENCE_LADDER.md:32`
- `tests/cpu/int_test.c` (`2638b895`, 2018-05-14) : « Based on the CPU test suite from Thorsten
  Otto, but code has been rewritten… » Licence GPL v2+. Provenance des attendus non dite. —
  `extern/hatari/tests/cpu/int_test.c:1-6`
- Moira code les trames d'erreur d'adresse du 68020 d'après le fer : « According to recordings made
  on a real A1200, the stacked PC is always the address of the instruction (JMP, JSR, BSR, DBcc,
  RTS, RTR) », et « Special status word as recorded on the A1200 ». Les relevés eux-mêmes ne sont
  pas publiés. — `/Users/gistair/src/neost/extern/moira/Moira/MoiraExceptions_cpp.h:431-441` ;
  [Moira Tests/README.md](https://raw.githubusercontent.com/dirkwhoffmann/Moira/master/Tests/README.md)
  (« the PC of address error frames (Moira follows recordings of a real A1200) »).
- Déjà intégré, pour mémoire. Il ne s'agit pas d'un relevé CPU au sens strict, mais d'un rapport
  de vitesse : `run_hwtst_loop.py` juge le rapport de vitesse du Mega STE d'après les relevés HWTST
  de bullis1 et d'AtariZoll (atari-forum t=24862). Grade A tiers. —
  `/Users/gistair/src/neost/docs/REFERENCE_LADDER.md:29`
- Le fil atari-forum « 68000 clock cycles table » (p=76105) contient des mesures sur STF et STE
  réels, avec les états de réveil. Il porte en fait sur les bascules d'overscan du GLUE (« 44
  cases… 24 work with Steem v3.2 but none of these 24 work on my STF »). Les pièces jointes ne
  s'ouvrent qu'avec un compte : « You do not have the required permissions to view the files
  attached to this post. » Le fil est à classer côté vidéo/GLUE, pas CPU. —
  [atari-forum p=76105](https://www.atari-forum.com/viewtopic.php?p=76105)

### Inferences
- Prochaine action concrète : six cas `hardware`, `buserror-tt-{b,w}` et
  `buserror-falcon-{compat,normal}-{b,w}`. Il faut passer les profils TT/Falcon et le mode de bus
  du Falcon au headless. La plage `$FF8060-$FF8063` du Falcon en mode normal suit la correction de
  2021 (machine nue), et le commentaire doit le dire.
- Les trames de bus error du 68000 sur ST n'ont aucun relevé public sur fer trouvé. Elles restent
  D : cputest/UAE, MAME, fx68k.

### Gaps
- Aucun programme publié avec relevés sur ST, STE, TT ou Falcon n'a été trouvé pour :
  - la latence et la gigue de l'IACK (NeoST a déjà sa propre sonde,
    `docs/MFP_IACK_MEASUREMENT.md`, capture à faire) ;
  - TAS sur la RAM ST ;
  - MOVEP sur les puces 8 bits ;
  - les cycles de DIVU/DIVS mesurés sur ST.
- La révision des puces des machines de `tests/buserror/results` n'est pas consignée.

## 68030 (TT/Falcon) : tests de MMU, de cache et de cycles de bus avec résultats sur fer

### Takeaway
Aucune suite publique trouvée ne teste la PMMU, les caches ou les cycles de bus du 68030 avec des
résultats relevés sur un TT ou un Falcon. cputest exclut explicitement la MMU et les instructions
de cache. Pour TT et Falcon, la seule source A trouvée côté bus est la carte des bus errors MMIO
d'Hatari (voir plus haut).

### Cited Findings
- cputest : « 68030 (only difference between 020 and 030 seems to be data cache and MMU) »,
  « 68030: Same as 68020 », « MMU instructions (Not going to happen) », « 68020+ cache related
  instructions » parmi les non-implémentés. —
  [readme @ `91fade10`](https://raw.githubusercontent.com/tonioni/WinUAE/91fade10a1e578476927d396e27b9fea4cdad0a0/cputest/readme.txt)
- Moira : les tests 68030 sont différentiels contre UAE (`SequenceUAE030`, `exceptionuae --cpu
  68020`) ou sans référence (`retrymoira`, « Needs no reference core »). —
  [Moira Tests/README.md](https://raw.githubusercontent.com/dirkwhoffmann/Moira/master/Tests/README.md)
- `68k-test-runner` présente le 68030 comme une cible possible, sans résultat publié : « could be
  helpful in testing against other variants of the 68k, such as the 68030 ». —
  [transistorfet/68k-test-runner](https://github.com/transistorfet/68k-test-runner)
- Côté contrat (B), déjà relevés par NeoST : `itest`/`ftest` de Motorola dans le paquet 060SP. Ils
  prouvent les vecteurs et les trames attendus par le paquet, pas le silicium du 030. —
  `/Users/gistair/src/neost/docs/archive/ETUDE_ACCELERATEURS_FALCON_040_060.md:374`

### Inferences
- Pour le 68030, l'échelle de NeoST plafonne aujourd'hui à B (MC68030 User's Manual) et D (UAE,
  Moira amont). Linux/m68k et NetBSD, que NeoST démarre déjà, exercent la PMMU sans juger le
  silicium : ce sont des preuves de contrat.

### Gaps
- Aucun relevé publié de PTEST/PMOVE, des ATC ou des caches, ni de chronogramme du bus du Falcon ou
  du TT (rafales, états d'attente de la ST-RAM), n'a été trouvé. Les benchmarks publics (vitesses
  TT/Falcon sur AtariAge, atari-forum) donnent des durées globales, pas des tests.
- Le fil EAB de cputest n'a pas été trouvé : on ne sait pas si Toni Wilen a vérifié le 68030 sur le
  fer, ni sur quelle machine.
