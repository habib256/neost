# Précision cycle : modèle d'ordonnancement, constantes de datation et méthode de comparaison à Hatari

> (c) 2026 VERHILLE Arnaud.
>
> - **Contenu** : le modèle d'ordonnancement au cycle d'Hatari (§ 2) et ce que NeoST en a repris (§ 3), le *pourquoi* des
>   chantiers encore ouverts et les offsets de datation des accès vidéo (§ 4), ce que le schéma ST-4081 dit de la
>   contention sur la RAM, du DMA disque et du créneau, avec les modes pulse du MFP (§ 5), la méthode de comparaison à Hatari (§ 6).
> - **Quand l'ouvrir** : pour comprendre le `Scheduler`, relire ou choisir un offset de datation, comparer une trace à Hatari.
> - **La cible** est le véritable Atari ST et les variantes prises en charge : documentation et mesures matérielles
>   priment sur les émulateurs. Hatari (`extern/hatari/src`, lu, pas compilé — surtout `cycInt.c`/`cycInt.h`, `cycles.c`,
>   `video.c`, `mfp.c`, `fdc.c`) sert de référence comparative, sans reproduire ses défauts confirmés.
> - **Ailleurs** : le reste-à-faire au [`TODO.md`](../TODO.md) § 3 et § 9 ; le journal du beam-sync et de la convergence
>   Moira↔WinUAE dans [`MOIRA_WINUAE_CONVERGENCE.md`](MOIRA_WINUAE_CONVERGENCE.md) ; le cœur Moira, seul cœur, cycle-exact
>   (`MOIRA_PRECISE_TIMING=true`), dans [Le CPU (Moira, cycle-exact)](../DEV.md#le-cpu-moira-cycle-exact).

## 1. Pourquoi — le timing au cycle change le comportement

Le ST n'a ni scrolling matériel, ni copper : tout effet vidéo passe par la réécriture des
registres Shifter/Glue (`$820A`, `$8260`, palette, base) **à un cycle précis** du 68000 pendant
le balayage. Symétriquement, beaucoup de jeux **pollent** un registre (compteur vidéo `$FF8209`,
flag effacé par une IRQ) et décident en fonction. Si la **phase CPU↔faisceau** dérive ne
serait-ce que de quelques cycles, l'écriture tombe à la mauvaise ligne (image qui saute) ou la
boucle de poll ne sort jamais (gel).

Cas d'école historique : **Arkanoid** boucle sur `tst.b $26E7 / bne` (`$31736`), où `$26E7` doit
être remis à 0 par une IRQ à un instant précis. Le gel `$31736` exigeait un FDC au timing réel
(spin-up + débit MFM) — **résolu** par le modèle FDC rotationnel ([IMPLEMENTED § WD1772 : commandes et rotation](IMPLEMENTED.md#wd1772--commandes-et-rotation)). La boucle
qui subsistait à l'écran-titre a une cause distincte, tranchée le 2026-08-25 : une dépendance du jeu
à la version du TOS ([études de cas](CASE_STUDIES.md), ligne Arkanoid).

## 2. Le modèle d'Hatari (l'architecture cible)

Toute cette section décrit un émulateur : grade `[D]`, Hatari `extern/hatari/src` @ 36a8acf0 (épingle de
`tools/setup_hatari.sh`), `fichier:ligne` sous chaque paragraphe. Ce ne sont pas des mesures, sauf mention contraire.

### 2.1 Une horloge globale, des compteurs par instruction (`cycles.c`)

Un compteur de cycles **global** (`CyclesGlobalClockCounter`) partagé CPU + vidéo, avancé au
cycle. Chaque instruction CPU rapporte son **coût exact** ; `Cycles_GetInternalCycleOn{Read,
Write}Access` date un accès à la **fin du cycle bus** (`currcycle*2 + 4`), après alignement.
`[D]` `cycles.c:47`, `cycles.c:120-136` et `:167-182` @ 36a8acf0 ; la formule vaut pour le cœur en mode cycle-exact.

### 2.2 Ordonnanceur d'événements datés (`cycInt.c`)

Le cœur du modèle. Une **table d'interruptions futures**, une par source matérielle
(`INTERRUPT_VIDEO_VBL/HBL/ENDLINE`, `MFP_TIMERA..D`, `ACIA_IKBD`, `FDC`, `BLITTER`,
`DMASOUND_MICROWIRE`, `HDC_ACSI`…). On ne garde dans `PendingInterruptCount` que le nombre de
cycles jusqu'au **prochain** événement ; la boucle CPU le décrémente du coût de chaque
instruction ; à `≤ 0`, le handler dû s'exécute puis se **re-planifie** (absolu = période fixe
sans dérive ; relatif = depuis l'instant courant). Le **retard** (une instruction longue dépasse
l'échéance) est reporté au handler → **pas de dérive cumulée**.
`[D]` `cycInt.c:7-19` (commentaire d'en-tête), `:349` et `:372`, `includes/cycInt.h:15-43` @ 36a8acf0. Écart avec ce
paragraphe : à cette épingle, la boucle compare l'échéance `CycInt_ActiveInt_Cycles` à l'horloge globale
(`includes/cycInt.h:86-90`) et ne calcule plus `PendingInterruptCount` qu'à l'appel du handler, « for compatibility
with old cycInt code » (`cycInt.c:544-550`) ; le décompte décrit ici est celui de l'ancien code.

### 2.3 Unité interne CPU↔MFP (anti-arrondi)

Pour synchroniser CPU (8021248 Hz) et MFP 68901 (2457600 Hz) **sans flottant** :
`1 cycle CPU → 9600 unités`, `1 cycle MFP → 31333 unités` (ratio exact `31333/9600`,
`CYCINT_SHIFT`). Idée d'Arnaud Carre (sc68). `[D]` `cycInt.c:21-45`, `includes/cycInt.h:54` @ 36a8acf0 : Hatari y donne
2457600 Hz pour le MFP et 8021247 Hz pour le CPU d'un STF PAL, arrondi à 8021248. Le quartz de 2,4576 MHz porte un `[B]`
(schémas Atari) dans `src/io/Mfp.cpp:773`, non rouvert ici. Indispensable pour des périodes de timers exactes
sur des milliers de trames. NeoST conserve les échéances A/B/C/D en unités internes de
**1/256 cycle CPU** (`Mfp::timerDueSub_`) et n'arrondit au cycle entier qu'au moment de les
présenter au Scheduler ; la fraction reste l'ancre du rechargement suivant et survit au
save/load (format v11) ; fait le 2026-08-14.

### 2.4 Vidéo au cycle (`video.c`)

`video.c` planifie **par scanline** des événements à des cycles précis : début/fin de
Display-Enable (pour Timer B event-count et les bordures), `VIDEO_ENDLINE`, `VIDEO_HBL`,
`VIDEO_VBL`, avec gestion 50/60 Hz, écrans courts/longs, et suppression de bordures
(`BORDERMASK_*`). L'origine de trame est `VBL_ClockCounter = GlobalClock − PendingCyclesOver −
VblVideoCycleOffset` (offset 64 STF / 68 STE).
`[D]` `video.c:481-500` (`BORDERMASK_*`), `:5062-5064`, `includes/video.h:119-120` @ 36a8acf0 ; la première table STF
(WS1) prend 64 − 4 (`video.c:981`).

### 2.5 MFP (`mfp.c`) et FDC (`fdc.c`)

- **MFP** : timers A-D = événements datés, modes **delay** (prescaler 4/10/16/50/64/100/200),
  **event-count** (piloté par le Display-Enable vidéo ou un front GPIP), **pulse-width** ;
  latence d'IRQ (4 cyc) et IACK au cycle. `[D]` `mfp.c:382-393` (`MFPDiv`), `:379` (`MFP_IRQ_DELAY_TO_CPU`) @ 36a8acf0 ;
  le mode pulse-width y est traité comme un mode delay (`mfp.c:1394-1407`), cf. § 5.
- **FDC** : disque **temporel** — moteur on/off + spin-up, impulsion d'index de 3,71 ms, un tour en 200 ms
  ([Disquette (FDC WD1772 + DMA)](IMPLEMENTED.md#disquette-fdc-wd1772--dma)), step-rate, BUSY, DRQ/INTRQ via événements
  `INTERRUPT_FDC`, transfert par blocs dans le temps. `[A]` rapporté pour les 3,71 ms : `fdc.c:422-423` @ 36a8acf0,
  relevé de [NP] sur son STF, 1,5 à 4 ms selon le lecteur (même grade dans `src/io/Fdc.cpp:203-206`). `[D]` `fdc.c:408`
  @ 36a8acf0 pour les 300 tr/min, soit 200 ms.

## 3. Ce qui est ACQUIS (phases 0-6 + extensions)

Le squelette cycle-exact est en place. L'état de chaque brique est tenu ailleurs, l'histoire datée dans `CHANGELOG.md` et ses archives (`docs/archive/CHANGELOG_*.md`) :

| Brique | Où la lire |
|--------|------------|
| Scheduler daté, horloge continue avec report du dépassement, quantum sous la ligne (`Scheduler::liveNow`, préemption `Cpu68k::endTimeslice`), position du Timer B et du HBL | [Modèle d'horloge (`Machine::runFrame`)](../DEV.md#modèle-dhorloge-machinerunframe) |
| Cycles par instruction, attentes de bus (Shifter, PSG, MFP, ACIA) et E-Clock | [Cœur & boot](IMPLEMENTED.md#cœur--boot) |
| Vidéo par ligne, géométries 50/60/71 Hz, registres STE différés (compteur vidéo matérialisé, `vc_.lineBase`), bordures (machine Glue), Spectrum 512 | [Vidéo (Shifter)](IMPLEMENTED.md#vidéo-shifter) |
| Timers MFP datés, chaîne d'IRQ (délai de 4 cycles, chronologie multi-IRQ, IACK) | [Interruptions (MFP 68901)](IMPLEMENTED.md#interruptions-mfp-68901) |
| FDC temporel et rotationnel | [Disquette (FDC WD1772 + DMA)](IMPLEMENTED.md#disquette-fdc-wd1772--dma) |
| Microwire/LMC1992 et son DMA datés | [Audio](IMPLEMENTED.md#audio) |

La convergence Moira↔WinUAE au niveau instruction est atteinte (`NEOST_RAM_SLOT`, correctif DIV) : verdicts des verrous
`NEOST_*` dans [Verrous du cœur : verdicts](HATARI_DIVERGENCES.md#verrous-du-cœur--verdicts), journal dans
[`MOIRA_WINUAE_CONVERGENCE.md`](MOIRA_WINUAE_CONVERGENCE.md).

## 4. Ce qui RESTE — l'angle « précision cycle »

**La liste de l'ouvert, ses priorités et ses statuts vivent au [`../TODO.md`](../TODO.md)** (§ 3,
sous chaque puce ; § 9 pour ce qui touche le 68000). Cette section garde le *pourquoi* : ce
qui a été fait pour chaque chantier, et ce qui en reste exactement. Les divergences logiques
bornées (V1, S2, D3, M1…) sont cataloguées dans [`HATARI_DIVERGENCES.md`](HATARI_DIVERGENCES.md).

| Chantier encore ouvert | Item du `TODO.md` | Étalon type |
|------------------------|-------------------|-------------|
| Blitter : comparaison globale Mega STE 16 MHz/IRQ | « Résidu blitter/IRQ Mega STE 16 MHz » | démos CPU+blitter simultanés |
| Restes vidéo : ST et Mega ST sans netlist, phase Timer C | « Restes vidéo au cycle », « Tolérance du quartz MFP » | démos fullscreen |
| Bord final STOP_MIDDLE | « Bord de fin STOP_MIDDLE et signaux HSYNC/VDE » | sondes `blankline_*` |
| WS1-4 (WS3 par défaut), NO_SYNC/SYNC_HIGH au fer | « Wakestate WS3 par défaut », « Vidéo — mesures sur Atari », « Closure : ligne stabilisée en haute résolution, restes » | démos « extrêmes » (Closure en WS2 : étalon `closure_ws2`, seul étalon hors WS3) |
| Offsets de datation | « Offsets de datation dérivés d'Hatari » | Enchanted Land, Spectrum 512 |
| Latence de l'IACK du MFP | « Latence IACK MFP » | sonde `make_mfp_iack_probe.py` |

Clos depuis l'inventaire d'origine :

- **Beam-sync** (2026-07-09, complété le 2026-08-06) : journal, mesures et pistes éliminées dans
  [`MOIRA_WINUAE_CONVERGENCE.md`](MOIRA_WINUAE_CONVERGENCE.md). L'heuristique **V2** res-switch (line-shortening hi-res
  ≤56 cyc, opt-in `NEOST_V2`) est supplantée par le canal longueurs de ligne (`NEOST_LINELEN`, ON par défaut depuis le
  tranchage WS3) — elle reste un outil d'A/B, pas un chantier.
- **IACK du MFP** : le bloc vaut 12 cycles bus (`g_iackMfp`, `Cpu68k.cpp`), et non plus 16 ; `[D]` valeur d'Hatari, `includes/m68000.h:192` @ 36a8acf0
  (`CPU_IACK_CYCLES_MFP_CE`, « TODO value not measured on real STF »), pas une mesure : la capture de l'item « Latence
  IACK MFP » du TODO la trancherait — entrée « Durée de l'IACK
  MFP : 12 cycles » de [HATARI_DIVERGENCES § 12](HATARI_DIVERGENCES.md#12-cpu-68000-et-intégration--cpu68kcpp-externmoira--cpunewcpuc-gencpuc-hatari-gluec). Horloges de l'IACK sur Mega STE :
  [`HATARI_MEGASTE_AUDIT.md`](HATARI_MEGASTE_AUDIT.md#horloge-des-cycles-internes-après-iack) ; sonde matérielle, capture
  réelle à faire : [`MFP_IACK_MEASUREMENT.md`](MFP_IACK_MEASUREMENT.md).
- **Géométrie mid-trame V3** (2026-09-01) : entrée « [V3] Attribution de ligne à la grille réelle » de
  [Vidéo — refermés](HATARI_DIVERGENCES.md#vidéo--refermés). **`RestartVideoCounter`** (ligne 310/260, événement
  `Scheduler::VC_RESTART`, étalon ULM Dark Side of the Spoon) : [Cœur & boot](IMPLEMENTED.md#cœur--boot).
  **Mode STE 336 px** : [Vidéo (Shifter)](IMPLEMENTED.md#vidéo-shifter).
- **Fréquences exactes centralisées** : `neost::pacing::cpuHzInt()` / `busHzExact()` (`core/Pacing.hpp`),
  [Modèle d'horloge (`Machine::runFrame`)](../DEV.md#modèle-dhorloge-machinerunframe).
- **Unité interne ×256 des timers MFP** : § 2.3.

### Lignes masquées BLANK, NO_DE, STOP_MIDDLE : ce qui reste à mesurer

Le rendu des lignes masquées sans écriture palette, la capture live de la bordure basse et les branches NO_SYNC/SYNC_HIGH
sont faits (2026-10-19) : [Vidéo (Shifter)](IMPLEMENTED.md#vidéo-shifter) et
[Vidéo — refermés](HATARI_DIVERGENCES.md#vidéo--refermés) de HATARI_DIVERGENCES § 2. Sondes `blankline_*` et leur verdict :
[Sondes `blankline_*` : lignes masquées BLANK / NO_DE / STOP](TEST_SOFTWARE.md#sondes-blankline_--lignes-masquées-blank--no_de--stop). Onze contrôles Glue vérifient
le stride (BLANK 162, NO_DE 0, STOP_MIDDLE 54 octets pour les stimuli choisis), le masquage et l'absence d'extension.
Ce qui reste :

- **Couleur** : BLANK et VBLANK sortent noirs depuis le 2026-12-26, NO_DE et STOP_MIDDLE gardent la palette 0 — entrée
  « Couleur des lignes masquées » de [HATARI_DIVERGENCES § 2](HATARI_DIVERGENCES.md#2-vidéo-glue-mmu-shifter--shiftercpp-videogluecpp-videocountercpp--videoc-spec512c).
- **Bord final STOP_MIDDLE** : le résidu de trois pixels face à Hatari est tranché depuis le 2026-11-12 — entrée « Résidu
  STOP_MIDDLE de trois pixels » de [HATARI_DIVERGENCES § 2](HATARI_DIVERGENCES.md#2-vidéo-glue-mmu-shifter--shiftercpp-videogluecpp-videocountercpp--videoc-spec512c). Reste l'item « Bord de fin STOP_MIDDLE et signaux
  HSYNC/VDE » du TODO.
- **NO_SYNC/SYNC_HIGH** (lignes vides par manipulation du sync hi-res) : comparés à Hatari sur sondes ST/STE, sans
  changement d'exécution. Les signaux physiques HSYNC/VDE et la couleur du blanking restent à mesurer sur Atari — item
  « Vidéo — mesures sur Atari » du TODO.

### P2 — Blitter non-hog (`blitter.c:251,395`)

Porté : partage de bus non-hog le 2026-07-07, compléments du 2026-10-19 ([Blitter](IMPLEMENTED.md#blitter)). Depuis le
2026-11-04, le comptage des tranches suit la netlist ST-4082 et `stBlitter.sv`, et non plus le port d'Hatari :
[Verdicts du banc et règles retenues](STBLITTER_BENCH.md#verdicts-du-banc-et-règles-retenues). Mega STE à 16 MHz, dont
l'écart voulu du 2026-12-26 (cartouche, ROM et E/S au rythme du bus de 8 MHz) : [`HATARI_MEGASTE_AUDIT.md`](HATARI_MEGASTE_AUDIT.md)
et [CPU et cache MegaSTE à 16 MHz](HATARI_AUTOMATION.md#cpu-et-cache-megaste-à-16-mhz). **Reste** : la comparaison
temporelle exacte, item « Résidu blitter/IRQ Mega STE 16 MHz » du TODO.

### P2 — Son DMA STE (`dmaSnd.c:737`)

Porté : FIFO de 8 octets, compteur `$FF8909/0B/0D` au cycle (`DmaSound::liveCounter`), fin de trame datée au fetch du
dernier mot — [Audio](IMPLEMENTED.md#audio). L'étalon `dmasnd_poll` est une référence `snapshot`, Hatari n'étant pas
reproductible d'un run à l'autre : [HATARI_DIVERGENCES § 5](HATARI_DIVERGENCES.md#5-son-ym2149-dma-ste-microwirelmc1992--ym2149cpp-dmasoundcpp--psgc-soundc-dmasndc).

### P2 — Restes vidéo « plan »

Fait depuis l'inventaire : longueur de la ligne qui commence lue sur les registres vivants, fin de trame recalculée sur
la longueur réelle de sa dernière ligne (2026-10-22, `Machine::syncFrameEnd_`), VBL datée à la fin de trame + 64/68
(60 sur STF en WS1, `Machine.cpp` ; `[D]` Hatari `includes/video.h:119-120`, `video.c:981` @ 36a8acf0). État et restes : item « Restes vidéo au cycle » du TODO.

Phase de l'horloge MFP face au CPU et rapport CPU/MFP : options `--mfp-phase-seed` et `--quartz`
([Modèle d'horloge (`Machine::runFrame`)](../DEV.md#modèle-dhorloge-machinerunframe)). La phase ne décale un timer que
d'au plus un cycle MFP (≈ 3,26 cycles CPU, rapport 31333/9600 : `[D]` § 2.3) ; le rapport, lui, déplace le Timer C de ε × (cycles écoulés depuis son
armement) — mesure sur la course TOS 2.06 : `docs/CASE_STUDIES.md` ; item « Tolérance du quartz MFP » du TODO.

### P3 — Précision « démos extrêmes »

- **Wakeup states WS1-4** (`video.c:624 @ f0736b24`) : 4 jeux de timings ±1 cyc. La table est portée
  (`glue::wakestate()`, `kWsInc` dans `VideoGlue.hpp`) ; WS3 reste le défaut, choix acté pour le mode cycle-exact
  (item « Wakestate WS3 par défaut » du TODO). Réglage (`--wakestate`, `wakestate=`, `NEOST_WS`) et priorités : table
  des options de [Modèle d'horloge (`Machine::runFrame`)](../DEV.md#modèle-dhorloge-machinerunframe). Banc
  `tools/run_wsdetect.py` : ligne `run_wsdetect.py` de
  [Les verdicts hors étalons pixel](REFERENCE_LADDER.md#les-verdicts-hors-étalons-pixel).
- **Jitter HBL/VBL** : ⚠ `HblJitterArray/VblJitterArray` sont **morts** dans le Hatari courant
  (déclarés, jamais définis/référencés) — NE PAS porter. Le vrai jitter d'autovecteur = synchro
  **E-Clock** (`M68000_WaitEClock`), porté (`NEOST_IACK`).
- **Branche STE de la Glue** (V1) et **overscan med-res** : portés, cf.
  [Vidéo — refermés](HATARI_DIVERGENCES.md#vidéo--refermés). **Reste** : l'overscan des démos STE (E605, DHS) à rejouer
  contre l'oracle, item « Branche STE de la Glue : overscan des démos STE à rejouer » du TODO.

### Offsets de datation des lectures et écritures vidéo

`kVideoCounterReadOffsetCyc = −6` et `kSyncWriteOffsetCyc = +2` (`ShifterInternal.hpp`), `kSpec512AlignCyc = −25`
(`Shifter.cpp`) ne sont **pas** des constantes empiriques : ce
sont les valeurs fidèles dérivées de `Video_CalculateAddress` et
`Cycles_GetInternalCycleOn{Read,Write}Access` (2026-07-03). ⚠ **read et write se déplacent
PAR PAIRE** — bouger l'un seul casse Enchanted Land. Chaque nouveau mécanisme daté choisira
son offset par la même méthode (dérivation, puis contrôle au sweep vs oracle). Ce qui trancherait ces valeurs sur le
fer : item « Offsets de datation dérivés d'Hatari » du TODO.

## 5. Contention sur la RAM, DMA disque, créneau et modes pulse du MFP : ce que disent le schéma ST-4081 et la fiche MC68901

- **Contention DMA vidéo et son sur la RAM** : **tranché sur STE, il n'y en a pas au-delà du créneau.** `[B]` ST-4081,
  `ST4081S.PDF` (sha256 `935c4dd9…`) : feuille 21, `RAMCYC` n'a pour entrées que `RAMSEL` et `CYCSEL` ; feuille 19, `RAMSEL`
  ne voit qu'AS, les strobes, la zone et le DMA ; feuille 8, `DTACK` en découle. Ni `VIDEN`, ni `SNDEN`, ni `REFB`.
  [B] Feuille **23**, « Memory Addr Mux 1 of 3 », table en bas à gauche : pour
  `ADDRSELB=0`, `IXDMAB` sélectionne DMA (0) ou CPU (1). Pour `ADDRSELB=1`,
  `REF=1` sélectionne le rafraîchissement ; avec `REF=0`, `SADSEL` sélectionne vidéo (0)
  ou son (1). La feuille 22 dessine les sorties RAS/CAS. Dans le même PDF, le chronogramme
  p. 48 alterne les créneaux VIDEO/REF et CPU ; p. 49 montre VIDEO, CPU, SOUND, CPU, REFRESH.
  Le RTL `gstmcu.v:133-139 @ 4a6db7cc` reproduit cette sélection.
  Mesuré sur ce modèle (`Vste_tb --dtack`, palier `full`) : même latence, DE actif ou non, son à 50 kHz ou non.
  MAME (`stmmu.cpp`) modélise une contention : non retenue. `[F]` ST et Mega STE sans netlist.
- **Vol de cycles du DMA disque** : `[B]` il prend le bus par BR/BG et cadence ASO/DSO sur 4 cycles par mot (feuille 8). Les
  32 cycles de NeoST pour 8 mots concordent par lecture. L'arbitrage est relevé sur fx68k (2026-11-11) : le 68000 ne
  bloque qu'à son prochain accès, NeoST facture la rafale sans condition. → `TODO.md` § 9, « DMA disque : le CPU ne cède que le bus »
- **Créneau hors RAM** : `$FF8240-7F` et, sur STE, `$FF8920-3F` passent par `CYCSEL` (feuilles 19 et 21). ROM, cartouche,
  `$FF8001`, `$FF8200-0D`, `$FF820A`, `$FF8900-0F` répondent sans attendre. NeoST aligne maintenant `$FF8920-3F`, et n'aligne plus `$FF820A`.
- **Modes pulse du MFP (9-15)** : portés le 2026-11-03 d'après `[B]` MC68901 § 5.1.2. Hatari
  les approxime en mode délai : l'écart est voulu.

Suivi → `TODO.md` § 3.

## 6. Méthode de validation

Chaque chantier : **(1)** chercher la source la plus haute de l'échelle
([`REFERENCE_LADDER.md`](REFERENCE_LADDER.md)) et porter ce qu'elle établit → **(2)** re-tester les étalons
(`tools/run_etalons.py`, `--glue-selftest`, Spec512/overscan_top byte-identiques) → **(3)** diff à Hatari
(`extern/hatari/src`), qui LOCALISE un écart sans le juger → **(4)** arbitrer tout écart à cette même échelle, et
consigner son grade dans le code.

Recette du diff de traces (`tools/trace_diff.py`, `--align-pc`, `--periods`) :
[Recettes : cartouches de diagnostic, `--loopback`, `trace_diff`, oracles Hatari](../DEV.md#recettes--cartouches-de-diagnostic---loopback-trace_diff-oracles-hatari) ;
traces Hatari : [Traces de référence pour `trace_diff` (2026-11-12)](HATARI_AUTOMATION.md#traces-de-référence-pour-trace_diff-2026-11-12).

**Indicateur de progrès face à Hatari (pas face au matériel)** : à chaque phase, le point de première divergence recule, et les
points d'insertion d'IRQ coïncident avec Hatari (le diff cesse d'être « bruité » par le décalage
des interruptions). Bancs dédiés du harnais différentiel de cycles (`make_cycle_bench.py`, `make_respulse_test.py`) :
journal cité en tête. Catalogue des logiciels étalons par sous-système : [`TEST_SOFTWARE.md`](TEST_SOFTWARE.md).
