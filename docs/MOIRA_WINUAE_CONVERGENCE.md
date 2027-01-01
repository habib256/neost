# Convergence Moira ↔ WinUAE — chantier « full timing-engine » (beam-sync)

> **Dossier clos** (2026-07-09, complété le 2026-08-06). Journal du chantier qui a rendu le timing de Moira (cœur
> 68000 de NeoST) **cycle-identique à WinUAE** (= le cœur CPU qu'utilise Hatari, `extern/hatari/src/cpu/`), puis retiré
> les rustines empiriques de datation vidéo : cause racine commune des bugs beam-sync de Lethal Xcess, Enchanted Land,
> Cuddly et Super Hang-On.
>
> - **Contenu** : mesures, pistes réfutées, recettes de bancs (harnais différentiel de cycles au § 1).
> - **Quand l'ouvrir** : avant de rouvrir une piste beam-sync ou de toucher à un offset de datation, pour ne pas rejouer
>   une piste morte. Le § 3 corrige des conclusions antérieures trop optimistes : le lire d'abord.
> - **État courant** : le bloc ci-dessous, puis [`CYCLE_ACCURACY.md`](CYCLE_ACCURACY.md) (modèle, offsets en vigueur,
>   chantiers ouverts) ; verdicts des verrous `NEOST_*` :
>   [Verrous du cœur : verdicts](HATARI_DIVERGENCES.md#verrous-du-cœur--verdicts) ; écarts logiques bornés :
>   [`HATARI_DIVERGENCES.md`](HATARI_DIVERGENCES.md).
> - **Décision de départ révisée** : du choix du 2026-06-16 (garder l'ordonnancement sync-driven, `PRECISE_TIMING=true`,
>   convergence complète plutôt qu'une greffe chirurgicale), seul l'ordonnancement sync-driven a été abandonné, pour le
>   dispatch par bloc (§ 6) ; `PRECISE_TIMING=true` et la convergence complète sont restés.
>
> ⚠️ **Sondes : état revérifié le 2026-10-20.** `NEOST_EXC_DIAG` (constatée absente le
> 2026-08-19) est de nouveau dans le Moira vendorisé (`[PIN]` dans `Moira.cpp`, `[EXC]` dans
> `MoiraExceptions_cpp.h`, `[JTV]` dans `MoiraDataflow_cpp.h`, cf. `extern/moira/NEOST_VENDOR.md`).
> `NEOST_HAT_IPLDIAG` est le gate d'un Hatari PATCHÉ, jamais dans `extern/hatari` tel quel : le
> patch est `tools/hatari_neost_oracle.patch`. `NEOST_SYNC_DISPATCH` a été **supprimée** (A34,
> 2026-08-28, cf. `tools/env_locks.json`). Toutes les autres `NEOST_*` de ce doc sont vivantes
> dans `src/`.

---

## ⭐ ÉTAT COURANT (posé le 2026-08-27 — lire CECI avant tout le reste)

**Le chantier beam-sync est CLOS** (2026-07-09, complété 2026-08-06). Ce document est un journal : ses sections datées
énoncent des valeurs et des plans **supplantés depuis**. Ce bloc donne l'état qui fait foi :

- **Verdict final** : « beam-sync EL CONVERGÉ, transitoire d'entrée INCLUS — aucun
  résidu NeoST » (re-mesure oracle du 2026-07-09 : datation re-arm 438/442/446, σ 3,0,
  meilleure que la cible Hatari ~444 ±8 ; diff `$8209` d'entrée byte-identique ;
  retrait haut `start=34` sur 249/249 trames). EL 12402/12402, Cuddly 250/250,
  Super Hang-On résolu le 2026-08-06. Le bloc IACK du MFP, monté ce jour-là de 12 à 16 cycles, est **revenu à 12** le
  2026-10-22 (`g_iackMfp`, `src/core/Cpu68k.cpp`) : entrée « Durée de l'IACK MFP : 12 cycles » de
  [CPU — écarts voulus (ne pas réaligner)](HATARI_DIVERGENCES.md#cpu--écarts-voulus-ne-pas-réaligner).
- **Valeurs de datation EN VIGUEUR** (celles du code, 2026-07-03) :
  `kVideoCounterReadOffsetCyc = −6`, `kSyncWriteOffsetCyc = +2`,
  `kSpec512AlignCyc = −25`. Read et write se déplacent PAR PAIRE — bouger l'un seul casse Enchanted Land.
- **Défauts des verrous EN VIGUEUR** (relus dans le code) :
  - `NEOST_RAM_SLOT`, `NEOST_IACK`, `NEOST_IACK_AT` : ON ; `NEOST_IPLFETCH`, `NEOST_IPLDELAY` : OFF
    (`src/core/Cpu68k.cpp`) ;
  - `NEOST_PIN_ARM` : 3 (HBL et VBL), actif seulement sur STE à 8 MHz (`pinsAtCycle`, `src/core/Cpu68k.cpp`) ;
  - `NEOST_RAISE_COMMIT` : 3 (`src/core/Cpu68k.cpp`) ; `NEOST_MFP_EXACT` : 3 (`src/io/Mfp.cpp`) ;
  - IRQ HBL à la frontière de ligne (`kHblOff` = 0, `src/core/Machine.cpp`), −4 seulement en wakestate 1 ;
    `NEOST_HBL_OFF` reste l'A/B ;
  - `NEOST_LINELEN` : ON (`src/core/Shifter.cpp`) ; `NEOST_VC_WAIT` : 0 (`src/core/Shifter.cpp`).

  ⚠ Le journal ci-dessous cite les défauts de son époque (read −14 / write −6, `NEOST_PIN_ARM` 1 puis 0,
  `NEOST_HBL_OFF=-4`, `NEOST_LINELEN` OFF) : étapes intermédiaires.
- **Le plan du § 8 est EXÉCUTÉ** (2026-07-02/03).
- **Ce qui reste ouvert** : [`TODO.md`](../TODO.md) § 3.1 (vidéo, dont « Offsets de datation dérivés d'Hatari ») et
  § 9 (« Latence IACK MFP ») ; la table des chantiers ouverts et de leurs items est dans
  [`CYCLE_ACCURACY.md`](CYCLE_ACCURACY.md) § 4.

Le reste du document est la MÉMOIRE du chantier (mesures, réfutations, recettes de bancs) — précieux pour ne pas
rejouer une piste morte, mais plus normatif nulle part où ce bloc dit autre chose.

**Grades et références Hatari** (relecture du 2027-01-01). Tout ce que ce journal dit d'Hatari ou de WinUAE est de
grade **[D]** : un émulateur, pas le silicium. Les « measured / tested on real STF » de ses commentaires sont un [A]
déclaré par Nicolas Pomarède, sans relevé publié, transmis par [D]
([Le son : loi de volume YM et fréquence DMA](HARDWARE_SOURCES.md#le-son--loi-de-volume-ym-et-fréquence-dma),
alinéa « Les commentaires d'Hatari »). Les `fichier:ligne` du journal viennent d'un arbre de juin-juillet 2026 dont la
révision n'a pas été notée : ceux de `newcpu.c` et de `video.c` ne tombent juste ni à `f0736b24` (2026-08-18) ni à
l'épingle ; `custom.c:148-153` et `m68000.c:810` y tombent encore dans le bon bloc. Équivalents relus à l'épingle
`36a8acf0` (v2.6.1-devel, 2026-11-24, `tools/setup_hatari.sh`), chemins sous `extern/hatari/src/`. L'arbre local porte
`tools/hatari_neost_oracle.patch`, qui décale `newcpu.c` dès sa ligne 116 et `video.c` après sa ligne 3910 : lire par
`git -C extern/hatari show 36a8acf0:src/…`.

| Référence du journal | [D] à l'épingle `36a8acf0` |
|---|---|
| custom.c:148-153 | `cpu/custom.c:145-152` (`wait_cpu_cycle_read`) ; écriture : `:240-247` |
| memory.c:1548/1798 | `cpu/memory.c:1546-1549` (CHIP16 par défaut) ; FAST16 : `:1778` et `:1783` (ROM), `:1792` (cartouche), `:1799` (E/S) |
| m68000.c:810 | `m68000.c:805-821` (`M68000_WaitEClock`) |
| newcpu.c:2958-3019 | `cpu/newcpu.c:2888-3032` (`iack_cycle` ; HBL et VBL : `:2970-3018` ; 4 cycles d'idle : `:3027-3029`) ; constantes : `includes/m68000.h:192-193` |
| newcpu.c:4982-4997 | `cpu/newcpu.c:5008-5023` (`ipl_fetch_next`) ; `ipl_fetch_now` : `:4996-5003` |
| newcpu.c:5030 | `cpu/newcpu.c:5033-5058` (`update_ipl`, changement à 2 cycles du début d'un accès) |
| newcpu.c:5672-5673 | `cpu/newcpu.c:5705-5706` (`regs.ipl[0] = regs.ipl[1]`), retrouvé par le contenu : [F] tant que l'arbre d'origine n'est pas retrouvé |
| video.c:978 ; video.h | `video.c:983` (`Hbl_Int_Pos_Low_50 = CYCLES_PER_LINE_50HZ - 4`, jeu `VIDEO_TIMING_STF_WS1` seulement ; WS2, WS3 et WS4 : `CYCLES_PER_LINE_50HZ` sans le −4, `:995`, `:1003`, `:1011` ; STE : `:1061`, idem) ; `includes/video.h:122` (`HBL_VIDEO_CYCLE_OFFSET`) |
| video.c:1396 | `video.c:1401` (`Video_GetCyclesSinceVbl_OnReadAccess() - 8`) |
| video.c:1508-1565 | `video.c:1384-1594` (`Video_CalculateAddress` ; taille et début de ligne : `:1515-1550`) |
| video.c:2244-2438, 2246-2438, 2683-2800, 2782-2800, 2849-2877 | `video.c:2217-3049` (`Video_Update_Glue_State` ; bordure droite à 60 et 50 Hz : `:2752-2801`) ; les autres sous-plages ne sont pas recalées |

---

## Journal du 2026-07-02 — attribution du +24

Refonte coordonnée du § 8, exécutée contre un oracle Hatari 2.6.1-devel bâti dans `extern/hatari/build` (Ubuntu). Le
résidu de phase **+24** (re-arm EL 468 contre 444 chez Hatari) était un CUMUL de quatre biais, tous mesurés.

### Les quatre biais du +24

| # | Biais | Correctif | Verrou | Mesure |
|---|---|---|---|---|
| 1 | **+8 IACK sur-compté** : l'ancien `willInterrupt` ajoutait E-wait+14 PAR-DESSUS les `SYNC(4)+SYNC(4)` stock de Moira. Avant : poll-beat de période 3 `{0,4,8}` contre période 5 `{0,4,8,12,16}` chez Hatari (E-clock mod 10 × créneau mod 4 = mod 20) ; RAM_SLOT absorbait l'E-clock appliquée trop tôt. | Hooks `iackSyncBefore/After` AU point d'IACK réel, entre l'écriture de PClo et la lecture du vecteur (`Moira.h` + `MoiraExceptions_cpp.h` vendorisés), comme `iack_cycle` d'Hatari. ⚠ Un `setClock` fait depuis `readIrqVector` (alors `readIrqUserVector`) est PERDU (mid-accès) : d'où le hook dédié. Même leçon que le fix DIV (§ 5) : l'ORDRE idle↔prefetch fait la phase du créneau. | `NEOST_IACK_AT`, défaut ON | Fait émerger le motif **mod-20** des positions d'IRQ (= Hatari). |
| 2 | **+2 skew d'alignement** : `chipWait8` alignait le point-MILIEU de l'accès Moira au lieu du DÉBUT (WinUAE) → fin d'accès ≡2 mod 4 contre ≡0 chez Hatari. | `slot=(c+bias−2)&3` | `NEOST_RAM_SLOT` | — |
| 3 | **−8 origine d'horloge trame** (NeoST lit +8 vs les coordonnées ligne Hatari), mesuré 2× indépendamment. | 2026-07-02 : `kVideoCounterReadOffsetCyc=−14`, `kSyncWriteOffsetCyc=−6`, `syncCpuBus` aligne fc+2. Supplanté le 2026-07-03 par −6 / +2 (§ Menu robot de Cuddly). | `NEOST_VC_OFF`, `NEOST_SYNC_OFF` (A/B) | Read fidèle empirique **−14** : banc poll + variante `lsr#3` exposant le bit 3 (l'ancien +4 était FAUX de +8 octets, invisible en palette). Write fidèle **−6** : diff du calibrateur loader EL, beam-syncé, positions 456/452/448/444 = Hatari EXACT. |
| 4 | **Position de l'INT HBL.** 1ʳᵉ passe : 512 (frontière de ligne, `HBL_VIDEO_CYCLE_OFFSET=0`) au lieu de cpl−4, tenu pour une calibration périmée d'avant l'IACK fidèle. 2ᵉ passe : **cpl−4 = 508 confirmée** (`Hbl_Int_Pos_Low_50 = CYCLES_PER_LINE_50HZ − 4`, video.c:978, [D] `video.c:983` @ `36a8acf0`, jeu `VIDEO_TIMING_STF_WS1` seulement : WS2 à WS4 et STE y valent cpl, `:995`, `:1003`, `:1011`, `:1061` — le commentaire « HBL_VIDEO_CYCLE_OFFSET=0 » de video.h est TROMPEUR) ; le 512 ne gagnait que parce qu'il compensait la broche en retard. | Retour à 508 le 2026-07-02. Défaut du code aujourd'hui : bloc État courant. | `NEOST_HBL_OFF` (A/B) | Moteur EL verrouillé 53 % à 508 avec broche tardive, 72 % à 512. |

### Deux bugs structurels débusqués par l'oracle

- **Commit du compteur à DE_end** — une écriture 60 Hz datée 376 (scan de calibration du loader EL, ouverture bordure
  droite) arrivait APRÈS le commit → `$8209` figé → **loader bloqué à `$ee78` pour toujours**. Fix = commit PARESSEUX
  (`while (vc_.lineY < y) endVideoLine()` en tête de renderLine, ≙ `Video_EndHBL`).
- **`Video_RestartVideoCounter` NON porté** (ligne 310/260, cycle 56) : la base était latchée à la ligne 0, AVANT le
  handler VBL du jeu → le stabilisateur d'EL lisait l'ANCIEN buffer toute la trame (aveugle). Fix = event `VC_RESTART`
  (Scheduler) + latch figé (`vc_.restartBase`).
- L'étalon `overscan_top` a été re-baseliné : les 24 px de diff étaient FAUX dans l'ancienne référence (vérifié
  pixel-à-pixel contre Hatari).

### Entrée d'IRQ : latence, broche IPL, commit au dispatch

- **« Latence d'exception −12 » = ARTEFACT DE TRACE.** Le Tracer NeoST logue l'instruction AVANT le check d'IRQ →
  quand l'exception préempte, la dernière ligne tracée est un **FANTÔME** (loggée, jamais exécutée) : le Δ mesuré en
  soustrayait 12 à tort. Instrumenté au vrai chemin (`NEOST_EXC_DIAG` → [EXC]/[JTV]/[PIN]) : **latence d'exception
  NeoST = Hatari EXACTEMENT** ({56,60}, idle+PClo=12, iack=E+14, SR/PChi=8-10, jumpToVector=20).
- **La broche IPL montait au DISPATCH de bloc** (frontière = fin de la dernière instruction du bloc, 0..24 cyc APRÈS
  l'instant vrai, avec jitter = le dépassement) au lieu du cycle exact. Prémisse de la 2ᵉ passe, contredite par
  l'oracle instrumenté de la 4ᵉ : Hatari lèverait la broche DANS `do_cycles`, en cours d'instruction, et l'instruction
  qui ENJAMBE l'événement la verrait à son échantillon IPL (fin−4). 2ᵉ passe : broches PRÉ-ARMÉES
  (`Cpu68k::armHblPinAt/armVblPinAt` posées à la PLANIFICATION, appliquées par le hook `sync()` au cycle bus près,
  mid-instruction ; le dispatch BLOC est conservé), `NEOST_PIN_ARM` (bit0 HBL, bit1 VBL).
- **4ᵉ passe (régression Super Hang-On) : pré-armement retiré, remplacé par le COMMIT au dispatch.** Le pré-armement
  créait une DOUBLE-PRISE HBL (exception dans le bloc → IACK efface → le callback re-lève → 2ᵉ HBL, période libre
  ~427 cyc) → course Super Hang-On injouable. Oracle INSTRUMENTÉ (fprintf [HPIN]/[HFETCH]/[HEXC] dans extern/hatari,
  gated `NEOST_HAT_IPLDIAG`) : **Hatari CE traite les INT vidéo À LA FRONTIÈRE d'instruction** (CycInt au boundary,
  currcycle flushé par instruction) et `intlev_load → ipl_fetch_now` commit l'IPL SANS délai → **exc−broche = 0**
  (12709/12711). La règle `ipl_fetch_next` 4/2-cyc ne concerne que les changements mid-accès (style Amiga).
  ⇒ modèle fidèle = **commit immédiat au dispatch**, `NEOST_RAISE_COMMIT` (défaut d'alors 1 = HBL seule,
  `NEOST_PIN_ARM` 0). Résultat : cadence d'exception = Hatari
  EXACT ({508,512,520} @ 2:2:1, motif par-5-lignes {x+8,x+4,x+4,x,x} identique, E-clock {2,4} identique).
- **`NEOST_IPLFETCH`** (défaut OFF) : la règle `ipl_fetch_next` COMPLÈTE — seuil `cdp` sur le changement PRÉCÉDENT
  (`ipl_pin_change_evt_p`), report différé ≙ `regs.ipl[1]` appliqué à la frontière suivante (rotation run-loop).
  Insuffisant seul (poll-entry 54/180) : la parité byte exigerait (a) l'audit des POINTS d'échantillonnage PAR
  INSTRUCTION (Moira POLL_IPL vs WinUAE fin−4 uniforme + re-sample « changement à pre+2 mid-accès », newcpu.c:5030),
  (b) la broche MFP (niv 6) exacte (chaîne TIMER_B→MFP_IRQ alors dispatch-late). Non requis par le verdict final.
- **Faux mystères des passes 1 à 4**, tous dus au double comptage du saut STOP (5ᵉ passe) : « la broche ou le commit
  VBL casse le loader d'Enchanted Land (chargement infini, couplage VBL↔IKBD/FDC) », « `NEOST_IPLFETCH=1` casse le
  loader EL (boucle FDC sur IRQ MFP) », taux de lock du moteur bloqué à 47-66 %.

### Modèle vidéo : le −16 du moteur EL (3ᵉ passe)

`Video_CalculateAddress` (video.c:1508-1565) NE lit PAS DisplayStart/EndCycle de la Glue pour l'intra-ligne : il
reconstruit **ds** (LEFT_OFF → LINE_START_CYCLE_71 = **0**, pas le HDE_On_Hi=4 de la Glue ; LEFT_PLUS_2 → 52) et la
**taille** = CurSize×2 par la table de bordures (fullscreen = 230, pas (End−Start)/2 = 229). L'erreur de 2-4 octets sur
lignes à tricks faussait l'estimation faisceau du stabilisateur d'EL → impulsions à −16 (freq) / +4 (res) contre
l'oracle in-game (Hatari : freq 376/384, res 4/12 & 444/456, sd=0) → elles rataient la fenêtre bordure-droite
(372,376] → retraits G/D sporadiques, micro-sauts de scroll. Le +4 est constant sur les sites res à pc IDENTIQUES ; le
+(−20) du site freq vient du nop-slide auto-patché. **Après le port fidèle : le moteur verrouille à 376/384 = HATARI
BYTE-EXACT** (res à −4, une case) ; trames verrouillées churn ~20 % vs 17 % Hatari (le scroll du paysage est LÉGITIME —
churn Hatari in-game = 17 % constant, mesuré à l'AVI).

Balayé sans effet sur la POSITION : `NEOST_ECLOCK_PHASE` (déplace le TAUX 57-75 %), offsets read (cassent le loader,
verrouillé par l'oracle).

### Mesures par passe

| Passe (2026-07-02) | Lock du moteur fullscreen EL | Flicker bordure haute EL | Autres |
|---|---|---|---|
| 1 — quatre biais, HBL à 512 | 72 % (Hatari 100 %) | 38-40/40 (base 34/40) | poll-bench 180/180 byte-identique Hatari (2 variantes) ; loader EL réparé ; LX titre 0,00 % de churn (était ~1,5 %) ; EL en jeu : paysage NET ; étalons 19/0 + TOUS OK |
| 3 — port de `Video_CalculateAddress` | 55-66 % | — | positions 376/384 = Hatari |
| 4 — commit au dispatch | ~47-66 % | **40/40**, top-trick parfait, une première | cadence d'exception = Hatari |
| 5 — rebase du saut STOP | **100 % (12402/12402)** | — | étalons 19/0 TOUS OK (défauts finaux) ; loader EL OK ; LX titre churn 0,00 % ; SHO titre/menus propres, période HBL régulière (pas de signature double-prise ~427) |

### Bancs poll et pièges de banc

- **`tools/make_poll_entry_test.py`** : poll-test + délai ~254 cyc → lecture `$8209` EN plein DE = la couleur encode la
  PHASE D'ENTRÉE du handler HBL au cycle près. Le poll-test de base lit pendant le blank, compteur FIGÉ, donc
  INSENSIBLE à l'entrée : il ne validait PAS la latence d'exception. Mesure du 2026-07-02 : structure de quantification
  IDENTIQUE Hatari↔NeoST, entrées par période de 5 lignes {x, x+4, x+8}, ratio 2:2:1, deltas/ligne {508,512,520} mêmes
  proportions.
- ⚠ **La phase E-clock PRÉCESSE de −4 cyc PAR TRAME** (160256 ≡ 16 mod 20, période 5 trames ; [D] déduit du modèle d'Hatari, 313 lignes de 512 cycles, `includes/video.h:41` et `:47`, E-clock modulo 10, `m68000.c:805-821` @ `36a8acf0`, créneau de 4 ; aucune capture sur machine) → comparer une capture
  NeoST à **5 trames consécutives** de l'AVI Hatari (le motif tourne). Les bancs poll/poll2 ne sont donc PAS
  comparables mono-trame (5 contenus distincts, frames AVI dupliquées ~2×).
- ⚠ Les constantes ajoutées au bloc IACK sont ABSORBÉES par la boucle main 12 cyc (équilibre auto-verrouillé :
  `IACK_VIDEO` 18/22/26 → images byte-identiques).
- ⚠ L'ancien « 180/180 » était CO-CALIBRÉ avec l'entrée d'avant (broche au dispatch) — depuis broche-exacte/HBL 508 les
  bancs poll ne matchent plus AUCUNE phase (les valeurs bougent par ligne, pas d'un offset constant), et les fenêtres
  des anciens AVI ne sont plus reconstructibles. Les refermer contre un oracle Hatari frais est un reste-à-faire
  ([`TODO.md`](../TODO.md) § 5.4).
- **Oracle Hatari en jeu** : cmd-fifo réel ~100 s (`hatari-event keydown 57` / `keyup`, `hatari-option --trace
  video_sync,video_res` — PAS `hatari-trace`, et la fifo est créée PAR Hatari).

### 5ᵉ passe — double comptage du saut STOP

**Lock moteur EL 100 % (12402/12402).** La cause n'était PAS la reconnaissance IPL : c'était un **DOUBLE COMPTAGE du
saut STOP** dans la comptabilité de quantum (`Cpu68k::run`, chemin STOP) — `setClock(jumpTo)` + `syncTo(jumpTo)`
avançaient `sched.now_`, mais `ran` (et `cyclesRunInQuantum`) mesuraient toujours depuis l'ANCIEN début de quantum →
le `runTo(now+ran)` de Machine recomptait le saut → `sched.now()`/`liveNow()` prenait une avance **δ = jumpTo −
quantumStart ∈ {4..26}** sur l'horloge CPU, STABLE jusqu'au STOP suivant. Toute la datation vidéo (beamClock, compteur
`$8209`, écritures freq/res) était donc décalée de δ vs les créneaux bus — impossible sur le vrai matériel (même
horloge). Quand δ ≡ 2 (mod 4), le calibrateur beam-sync d'EL (double lecture `$8209` à la ligne 65, pc 8db6/8dba,
détection du gel du compteur à DE-end) percevait une géométrie décalée d'un demi-créneau → patch faux → trame
déverrouillée.

- **Corrélation mesurée parfaite** : sweep à phase ≡0 mod 4 → 546/546 trames lock ; ≡2 → 69/69 unlock.
- **Fix** = REBASE de `quantumStartBus_/Clock_` après le saut.
- **Chaîne d'attribution** : lock 46,9 % → instrumentation `into=` (VC trace) → phase X flip à `into` constant →
  [BUS] diag : CPU épinglé m4=2 PARTOUT → c'est `liveNow`, pas le CPU → drift = δ vs frameStart théorique → le chemin
  STOP.
- **Les trois « mystères » avaient la MÊME cause** (tous re-testés verts après fix) : (a) taux de lock 47-66 % →
  **100 %** ; (b) « le commit VBL casse le loader EL » → passe, `NEOST_RAISE_COMMIT` **défaut 3 = HBL+VBL** (modèle
  fidèle complet) ; (c) « IPLFETCH=1 casse le loader » → passe (reste opt-in, non requis).
- **Broche MFP exacte** (`NEOST_MFP_EXACT`, défaut 3) : bit0 = anti-datation du tic Timer B event-count (≙
  Delayed_Cycles de `MFP_TimerB_EventCount`, l'IRQ court depuis l'échéance TIMER_B servie, pas la frontière de bloc) ;
  bit1 = prise à la frontière courante quand le délai de 4 cyc est écoulé (≙ `MFP_ProcessIRQ`) — fidèle mais NON
  nécessaire au lock (A/B : 100 % sans).
- Diagnostics de cette passe, restés branchés (gated) : `NEOST_FRAME_DIAG` (phase de l'ancre de trame),
  `NEOST_BUS_DIAG=<page-pc-hex>` (séquence bus + mod 4 par accès), champ `into=` dans `NEOST_VC_TRACE`.
- L'étalon `overscan_top` byte-exact couvre la mécanique du retrait haut ; la re-mesure du flicker est ci-dessous.

### Re-mesure à l'oracle du 2026-07-09

**VERDICT FINAL : beam-sync EL CONVERGÉ, transitoire d'entrée INCLUS — aucun résidu NeoST.** (⚠ Deux verdicts
intermédiaires FAUX en chemin, tous deux des artefacts de segmentation ; seul le diff `$8209` cycle-exact a tranché.)

Repro NeoST `NEOST_VC_TRACE=1 NEOST_GLUE_STAT=1 … tos102fr … --keys-at 3500 " " --frames 4200` (SANS `--fastfdc`).
Oracle Hatari : `--cmd-fifo` + SPACE tenu (scancode 57, keydown/keyup) à l'intro (~70 s temps réel),
`--trace video_addr,video_sync,video_border_v`.

- **(a) Datation re-arm write** (VERROU racine, `freq val=00 line=33 pc=0036ee`) : cyc
  **438/442/446 (mean 441.2, sd 3.0, spread 8)**, histo {438:99, 442:100, 446:50} ≈ 2:2:1
  (quantif E-clock). **BAT la cible Hatari** (~444 ±8) ; l'ancien tueur était 432-508
  sd≈18 spread 76. **Régime établi : retrait haut `start=34` sur 249/249 frames.**
- **(b) DIFF `$8209` D'ENTRÉE = BYTE-IDENTIQUE.** Le stabilisateur EL spin-poll `$FF8209`
  à `pc=$ee78/$ee80` (~7965 lectures/frame) en attendant que le compteur commence à
  avancer (078000→078006 = détection DE-start). NeoST et Hatari détectent le DE-start au
  **MÊME point** : **ligne 63, X≈60-68, val 2-6, ~7965 lectures** des DEUX côtés.
  ⇒ **la datation read `$8209` est fidèle en transitoire aussi** (rien à corriger).
- **(c) LE TRANSITOIRE D'ENTRÉE EXISTE DES DEUX CÔTÉS, DURÉE COMPARABLE.** EL calibre son
  overscan à l'entrée : freq toggle à la ligne **63 (VDE_On nominale)** pendant ~17-26
  frames, PUIS bascule ligne **32** (retrait haut) et verrouille. NeoST : ~19 frames à
  la ligne 63 (`start=63`) puis lock. Hatari (séquence brute des 60 Hz-open, chrono) :
  `33 33 | 63 71 79…223 (sweep de calibration) | 63 64 63 64 ×~26 | 32 33 35 36…` — soit
  ~17-26 frames ligne 63/64 avant lock ligne 32 (run VC : 17 frames poll consécutives
  TOUTES DE-start ligne 63, pas encore verrouillé). **⇒ NeoST reproduit fidèlement le
  transitoire de convergence propre au stabilisateur d'EL ; ce n'est PAS une divergence.**
- **(d) ⚠ ARTEFACTS RÉFUTÉS (ne pas rejouer).** (1) « transitoire = propriété démo, Hatari
  settle pareil » — juste par chance au 1ᵉʳ tour mais non prouvé. (2) « NeoST rate 17
  frames vs Hatari 1 » — **FAUX** : la segmentation par `detect remove top` + wrap `nHBL`
  des écritures sync FUSIONNE les frames transitoires de Hatari (leurs écritures restent
  à nHBL 63-64, jamais >150 → aucun wrap détecté → tout le transitoire compté comme 1
  « frame de 819 écritures »). La segmentation FIABLE = via les lectures poll `video_addr`
  (balayent nHBL 0→312/frame). Leçon : pour compter des frames en transitoire beam-sync,
  segmenter sur le POLL (couvre toute la trame), jamais sur les écritures (clusterisées).

### Menu robot de Cuddly (2026-07-03)

**Résolu : clignotement 10-47 % → 0 (250/250 trames verrouillées).** Verdict et repro aussi dans
[`CASE_STUDIES.md`](CASE_STUDIES.md), ligne « The Cuddly Demos ».

- **Symptôme mesuré avant correctif** (2026-07-02, traces `video_border_h` + `NEOST_GLUE_DIAG`) : ~**47 %** des trames
  rataient le retrait bordure haute → fenêtre oscillant **34..310** (haut+bas ouverts) ↔ **63..263** (nominale).
  Trames ratées : 1ʳᵉ paire 60/50 émise à **L34** au lieu de **L33**. Le poll de départ **`pc=f264`** (échantillonne
  L34–36) lit `$8209`, dont l'avancement dépend du retrait haut de la trame courante : trame verrouillée → compteur
  avance dès L34 ; trame ratée → gelé (**Δ=−160/ligne**, mesuré). Boucle **bistable** chez NeoST, écart de **±160
  octets** (une ligne) ; Hatari converge vers l'attracteur « toujours verrouillé ».
- **Cause** : les **datations lecture/écriture du compteur vidéo**, co-calibrées autour d'une « origine −8 » devenue
  artefact après le fix STOP de la 5ᵉ passe. Mesure décisive (oracle `video_addr` + `cpu_disasm`, landmarks
  f02e/f200/f264) : le synchroniseur de la démo (pc=f264, paire 60/50 par ligne, sortie sur octet bas de `$8209` >
  `$40` **SIGNÉ**) a un chemin CPU et une ancre VBL IDENTIQUES à Hatari (f200 = VBL+16548 des deux côtés), mais lisait
  des valeurs 4-6 octets plus petites → sortie L34 (marge Hatari +6..10) glissant à L36 → paire une ligne trop tard →
  retrait haut raté.
- **Fix : read −14→−6 et write −6→+2 ENSEMBLE (+8 chacun)** = les valeurs fidèles théoriques de la table § 8 (cibles
  #1 et #2 — la refonte coordonnée est ACHEVÉE : plus aucune rustine d'origine). ⚠ Read seul (+8) verrouille Cuddly
  mais CASSE EL (0/40) — la co-calibration read/write est réelle, ne bouger que PAR PAIRE.
- **Validé aux défauts** : Cuddly 250/250 (mur régulier = Hatari), EL loader + top-trick 40/40, LX titre propre, SHO
  byte-identique, étalons 19/19 + TOUS OK.
- **Éliminé (avec mesures)** : longueurs de ligne — canal PAR-LIGNE porté (`HBL_Pos`/`nCyclesPerLine`,
  `NEOST_LINELEN`), le menu restaure 512 finaux (paires freq/res), fidèle mais sans effet sur le clignotement, et
  l'oracle montre cycles_line=512 pendant le poll, pas 508 ; VDE_On 34/35 et comptage des lignes de bordure haute ;
  `Video_RestartVideoCounter` / restart compteur ; sortie de fenêtre du retrait haut (la paire reste à 448–456 ≪ 502,
  la démo compense la précession E-clock) ; masques Glue par ligne (strictement identiques entre trames stables et
  sautées ; port masques/DE Glue fidèle, cf. video.c 2246-2438 / 2849-2877).
- Avec `NEOST_LINELEN`, `videoCounter()` mappe la lecture sur la grille réelle des débuts de ligne (port de
  `Video_ConvertPosition`).
- Repro headless : `--fastfdc --keys-at 3000 " "`, ≈ trame 6000. Outils : `NEOST_VARLINE_TRACE`, `NEOST_GLUE_DIAG`,
  `NEOST_BORDER_TRACE`, oracle AVI.

---

## 1. L'outil n°1 — harnais différentiel de cycles (Moira ↔ WinUAE)

Le SEUL métrique fiable de convergence : comparer **les cycles par itération de boucle** entre les
deux cœurs sur du code identique (`src/core/Tracer.cpp` opt-in + `tools/trace_diff.py`).

Recette de `tools/trace_diff.py` (`--align-pc`, `--periods`) et commande complète du harnais sur le poll-test (NeoST,
Hatari, diff) :
[Recettes : cartouches de diagnostic, `--loopback`, `trace_diff`, oracles Hatari](../DEV.md#recettes--cartouches-de-diagnostic---loopback-trace_diff-oracles-hatari) ;
oracle épinglé : [Installer et épingler l'oracle : `tools/setup_hatari.sh`](HATARI_AUTOMATION.md#installer-et-épingler-loracle--toolssetup_hatarish) ;
traces d'une fenêtre de jeu par `tools/make_ref_traces.py` :
[Traces de référence pour `trace_diff` (2026-11-12)](HATARI_AUTOMATION.md#traces-de-référence-pour-trace_diff-2026-11-12).
Propre à ce harnais :

- `tools/make_poll_test.py <image.st>` : oracle de phase contrôlé — boote sans input, le handler HBL lit
  `$8209` → palette ; diffable au pixel, isole la datation read pure. Trace NeoST en `--machine st --mem 512k
  --frames 150`, trace Hatari en `--run-vbls 150 --trace cpu_disasm,cpu_video_cycles --trace-file …`, puis
  `python3 tools/trace_diff.py neost.txt hatari.txt --periods 173C 1742`.
- `NEOST_TRACE_CYC=1` → préfixe `cyc=<clock absolu>` (= `busClockNow()`, analogue de Hatari
  `CyclesGlobalClockCounter`). Trace par défaut **byte-identique** sans l'env.
- `--periods PC…` → pour chaque PC, la **période dominante** (delta d'horloge entre visites) côté
  NeoST et côté Hatari + verdict `OK`/`DIFF`. Robuste au split de flot (aligne sur landmarks).
- Landmarks du poll-test : `173C`=`bra.s self`, `1742`=lecture `$8209` du handler HBL.
- Bancs : `tools/make_cycle_bench.py` (boucles par classe d'instruction, § 5), `tools/make_respulse_test.py` (oracle
  Hatari `--trace video_res`, § 7), `tools/make_poll_entry_test.py` (§ Bancs poll et pièges de banc).
- `tools/beamsync_diff.sh <tos> <disk|-> <vbls> [machine]` = diff cycle-exact de la **phase
  CPU↔faisceau** (cycle/ligne où chaque IRQ/exception est prise + cycle où le CPU échantillonne
  `$FF8205/07/09`) NeoST vs oracle Hatari.
- Datation MMIO : `Cpu68k::cyclesIntoInstr()` (cycles écoulés dans l'instr courante, ≈ position sous-cycle de l'accès)
  + `NEOST_WRITE_DIAG` (Shifter, trace fcRaw/into de chaque écriture freq/res). `NEOST_HTRACE` (`Cpu68k.cpp`, gated) :
  dump cycle-exact en jeu. Diag `NEOST_RENDER_ALL` ; comparaison de rendu via profil par-ligne PIL (bbox/per-row).

---

## 2. Carte des divergences (source-grounded, 3 agents — file:line des DEUX côtés)

La colonne « Moira » décrit l'état d'avant portage ; les fonctions y sont citées par leur nom (`extern/moira/Moira/`).

| # | Mécanisme | Moira | WinUAE/Hatari | État |
|---|---|---|---|---|
| **A** | **Alignement créneau bus 4 cyc sur la RAM (CHIP16)** : avant un accès RAM, WinUAE attend `(4 - clock&3)` cyc (`wait_cpu_cycle_read`, custom.c:148-153). Moira NE l'a PAS. ROM/cart/**IO** = FAST (pas d'alignement, mesuré STF, memory.c:1798). [D] `cpu/custom.c:145-152`, `cpu/memory.c:1778`, `:1792` et `:1799` @ `36a8acf0` ; « mesuré STF » = commentaires « [NP] tested on real STF, no bus wait », [A] déclaré sans relevé publié, et celui des E/S excepte « some shifter registers ». | absent | custom.c:148-153 ; memory.c:1548/1798 | ✅ **PORTÉ** (`NEOST_RAM_SLOT`) |
| **B** | **Délai de reconnaissance IPL** : Moira reconnaissait l'IPL immédiatement (`POLL_IPL` ≡ `reg.ipl=ipl`, `MoiraMacros.h`). WinUAE diffère d'1 instr si le pin a changé <4 (ou prend l'ancien si <2) cyc avant l'échantillon (`ipl_fetch_next`, newcpu.c:4982-4997). [D] `cpu/newcpu.c:5008-5023` @ `36a8acf0` : changement vieux d'au moins `cpuipldelay4` → broche courante ; sinon changement précédent vieux d'au moins `cpuipldelay2` → ancienne valeur ; sinon report dans `regs.ipl[1]`, donc d'une instruction. | `POLL_IPL` (`MoiraMacros.h`) ; `setIPL`/`pollIpl` (`Moira.cpp`) | newcpu.c:4982-4997, 5672-5673 | ✅ **PORTÉ FIDÈLE `NEOST_IPLFETCH`** (cf. note ↓) |
| **C** | **E-clock + bloc occupé à l'IACK** : WinUAE applique l'attente E-clock (0..8, motif [0 8 6 4 2]) PUIS `CPU_IACK_CYCLES_VIDEO_CE(10)+idle(4)` au cycle d'IACK (`iack_cycle`, newcpu.c:2958-3019). [D] `m68000.c:805-821`, `cpu/newcpu.c:2970-3029` et `includes/m68000.h:193` @ `36a8acf0` ; le 10 y est commenté « value measured on real STF », sans auteur ni relevé : reste [D]. Moira n'avait ni l'un ni l'autre ; NeoST plaçait l'E-clock dans `willInterrupt` (≈14 cyc trop tôt). | `execInterrupt` (`MoiraExceptions_cpp.h`) | newcpu.c:2958-3019 ; m68000.c:810 | ✅ **PORTÉ** : hooks `iackSyncBefore/After` au point d'IACK réel, `NEOST_IACK_AT` défaut ON (2026-07-02, cf. journal ci-dessus) |

**Surface de fork.** Moira est vendorisé depuis le 2026-06-25 : la liste des patchs est dans
[`extern/moira/NEOST_VENDOR.md`](../extern/moira/NEOST_VENDOR.md). Le build copie `extern/moira/Moira/*` dans
`build/generated/moira/` et pose `MOIRA_PRECISE_TIMING=true` et `MOIRA_EMULATE_ADDRESS_ERROR=true` par définitions de
compilation (`CMakeLists.txt`). Les hooks NeoST vivent dans la sous-classe `NeostMoira` de `src/core/Cpu68k.cpp`.

> 🔧 **`NEOST_IPLFETCH` — port FIDÈLE de `ipl_fetch_next` (2026-06-18, mécanisme B).** Réalisé
> DANS Moira (≠ l'ancien `NEOST_IPLDELAY` qui retardait la broche de l'extérieur, crude) :
> `setIPL` historise la broche (≙ `update_ipl` : `iplPrev`/`iplChangeClock`/`...Prev`), et
> `POLL_IPL`→`pollIpl()` applique la règle 3-cas (`Moira.cpp`) : pin stable ≥4 cyc → nouvelle
> valeur ; changée 2-4 cyc avant → **ancienne** valeur ; <2 cyc → différée. Seuils posés par
> `setIplDelay(4×mul, 2×mul)` (`Cpu68k.cpp` constructeur + `setMegaSteSpeed`). **DÉFAUT OFF**
> (`iplDelay4=0` → `pollIpl` ≡ `reg.ipl=ipl`, **étalons 19/0 byte-identiques vérifiés**).
>
> 🔎 **Résultat EL (diagnostique) : `NEOST_IPLFETCH=1` EMPIRE le clignotement (6→20/40).** Le
> délai IPL RETARDE la reconnaissance → handler/écriture EL encore plus TARD. Or EL est DÉJÀ
> +20 cyc tard vs Hatari (écriture brute ~464 vs ~444). EL a besoin de l'écriture plus TÔT, pas
> plus tard → **le délai IPL est fidèle mais hors-sujet pour EL** (il rendrait WinUAE plus tôt
> sans-délai ; NeoST sans-délai est déjà trop tard). **Preuve que le +20 d'EL = latence de
> BASE** (Moira exécute le handler HBL d'EL ~4,5 % plus lentement que WinUAE sur ~448 cyc), donc
> **convergence du timing INSTRUCTION cumulé**, pas la reconnaissance IPL ni le bloc IACK
> (réduire `IACK_VIDEO` casse l'overscan = load-bearing). C'est le cœur restant.
>
> 🎯 **ACQUIS (2026-06-18, diff cycle-exact + oracle CE).** Outil ajouté : `NEOST_HTRACE` (Cpu68k.cpp,
> gated, dump cycle-exact en jeu). DEUX points SOLIDES :
> **(a) Moira ne mal-date AUCUNE instruction** — `movem.l` 10-reg = **88** (store (An)) / **92** (store
> (d16,An) + load) = Hatari EXACTEMENT ; `dbra`/`bra` PRIS = **12** = Hatari (datasheet dit 10, mais WinUAE
> CE facture 12 : prefetch réaliste — NOTRE 12 était déjà correct). [B] M68000UM Rev. 8 (1993, sha256 e41cbe7e), § 8.8,
> table 8-9, p. 8-7 : BRA et DBcc pris = 10(2/0). [E] le 12 : période relevée au harnais du § 1 sur Hatari 2.6.1-devel,
> révision non notée, relevé non rouvrable ; [F] l'explication : le créneau de 4 cycles de la RAM (`cpu/custom.c:145-152` @
> `36a8acf0`) arrondirait 10 à 12, ce que soutient le passage de 10 à 12 de `bra.s self` sous `NEOST_RAM_SLOT` (§ 3) ; une
> trace `cpu_video_cycles` d'Hatari à l'épingle sur cette boucle la trancherait.
> **La piste « instruction mal-datée » est RÉFUTÉE.**
> **(b) NeoST exécute le MÊME moteur fullscreen qu'Hatari** — prouvé par DUMP des octets en jeu : `$36ea` =
> `4238 820a` (`clr.b $820a`, 60Hz-open) et `$36f6` = `11fc 0002 820a` (`move.b #2,$820a`, 50Hz-close),
> IDENTIQUES à Hatari. ⚠ **Une étape intermédiaire concluait à tort « EL tourne du movem / code différent /
> `$f6f6` » — FAUX** : `$f6f6` était un typo oracle pour `$36f6`, et le `movem` vu par HTRACE à `$36dc`
> venait de l'**AUTO-MODIFICATION** du code (phase transitoire lue ; vrais octets = `nop`-ramp + `clr.b`).
> Les `movem` d'EL écrivent la PALETTE ($8240/$8840), jamais `$820a`. **Pas de divergence de code/contrôle.**
> Le mécanisme du retrait haut raté et ses mesures sont au § 7.

**En PRECISE_TIMING=true, les tables `CYCLES_*` de MoiraExec_cpp.h sont MORTES** (le timing vient
des `SYNC()` dans les accès/prefetch). Éditer ces tables ne fait RIEN. La convergence se fait par
DATATION (instants des accès), pas par comptage d'instruction.

---

## 3. Mesures du 2026-06-16/17 : RAM_SLOT, E-clock, offsets

- ✅ **A (RAM_SLOT) est un vrai gain de convergence INSTRUCTION** : `bra.s self` en RAM passe de
  **10 (Moira) → 12 (WinUAE) = OK** au différentiel ; le **pas du beat** poll passe de 2 → **4**
  (= Hatari). **Zone active pixel-exacte vs oracle Hatari** (overscan_top crop=active = 0 px ON/OFF).
  ⚠️ L'ancien « chipWait8 FALSIFIÉ » ajoutait un **+4 parasite** (miroir erroné du 16 MHz) ;
  la version FIDÈLE est **align-only** (pas de +4 à 8 MHz, Moira facture déjà l'accès). Gated, sûr.
  Convergence d'instruction complète : § 5.
- ❌ **L'E-clock NE converge PAS en isolation.** Le « 56 % → 34 % » d'une note antérieure
  est une **FRAME CHERRY-PICKED** (frame 390, phase 2 — PAS phase 8). Sur la **moyenne 5 frames**,
  l'E-clock fait **56 % → 70 %** (PIRE) : il ajoute du **jitter de phase trame-à-trame mal calé** sur
  Hatari. Le baseline 56 % est **stable** (offset constant), pas du jitter.
- ❌ **Aucun offset constant** (`NEOST_VC_OFF` -12..+12) ne descend la moyenne sous ~55 %. Le 56 %
  est **structurel** (motif de barres différent), pas un simple décalage → le **poll-screenshot est
  un métrique saturé/peu fiable**. Ne plus l'utiliser comme cible principale.
- 🔗 **Chicken-and-egg établi** : le jitter E-clock dépend de la phase d'horloge absolue, qui dépend
  de TOUT le timing d'instruction. ⇒ **converger le timing INSTRUCTION d'abord** (différentiel → 0),
  PUIS la phase d'IRQ tombe juste. L'E-clock ne se calibre PAS isolément.
- ⚠️ **RAM_SLOT est nécessaire mais pas suffisant pour les jeux** : le deadlock d'Enchanted Land venait du modèle de
  dispatch (§ 6), la corruption en jeu de la datation vidéo (§ 7).
- 🎯 **RAM_SLOT+IACK ENSEMBLE ont un impact JEU décisif (2026-06-17) — les deux DÉFAUT ON.** Testés en isolation, ils
  avaient fait conclure à tort « pas d'impact jeu » (l'E-clock @ IACK SEUL n'avait bougé ni le poll-screenshot ni les
  jeux). Mesure au banc `make_respulse_test.py` (oracle `video_res`, N=38) :
  - **Sans les flags : l'impulsion res se VERROUILLE à cyc ~480 sur CHAQUE ligne** (handler HBL ~88 cyc trop
    rapide) → ne balaye JAMAIS les fenêtres de retrait → `trick=0`, ZÉRO overscan (jamais, à tout N).
  - **Les deux ENSEMBLE** (accès RAM de la boucle dbra + bloc E-clock@IACK) → dérive du faisceau **+78/ligne =
    Hatari** → l'impulsion balaye → tricks détectés (trick 0→1), overscan rendu. Séparément : RAM_SLOT seul = dérive
    +64 (insuffisant), IACK seul = verrouillé (inutile). C'est le chicken-and-egg résolu dans le bon sens : RAM_SLOT
    (timing instruction) PUIS IACK (phase IRQ).
  - L'ancienne conclusion « divergence DOMINANTE = largeur d'affichage RIGHT_OFF / NeoST ouvre plus large » était
    FAUSSE (artefact de bbox : le profil par-ligne PIL montre une largeur ~normale des DEUX côtés) — c'est la PHASE
    CPU↔faisceau.
  - Coût : `overscan_top` re-baseliné (les 56 px diffèrent UNIQUEMENT en bordure haute overscan ; zone active
    byte-identique Hatari, ON et OFF).
  - **Validation jeux (A/B) : Super Hang-On titre byte-identique ; Enchanted Land logo propre (diff = phase anim) ;
    Lethal Xcess titre PROPRE on vs CORROMPU off → les flags RÉPARENT l'overscan LX. Aucun double-comptage avec les
    hacks empiriques observé.**
  - Restait alors l'overscan VERTICAL (phase absolue par-ligne, alternance 76/80) — § 7.

---

## 4. Implémenté (RAM_SLOT+IACK DÉFAUT ON depuis 2026-06-17 ; toggle via `=0`)

Verdicts de tous les verrous du cœur : [Verrous du cœur : verdicts](HATARI_DIVERGENCES.md#verrous-du-cœur--verdicts).
Détail propre à ce chantier :

`src/core/Cpu68k.cpp` (sous-classe `NeostMoira`) :
- `NEOST_RAM_SLOT` (+`_PHASE`) → `chipWait8()` align-only sur RAM <$400000 dans read8/16/write8/16.
  **DÉFAUT ON** (`NEOST_RAM_SLOT=0` désactive).
- `NEOST_IACK` (+`_VIDEO`/`_MFP`/`_LEAD`) → E-clock @ IACK (via `willInterrupt`+lead-in 14) + bloc
  occupé (supplanté le 2026-07-02 par `NEOST_IACK_AT`, défaut ON : hooks au point d'IACK réel ;
  le chemin `willInterrupt` ne sert plus qu'avec `NEOST_IACK_AT=0`). **DÉFAUT ON** (`NEOST_IACK=0` désactive). (Le bloc constant est ABSORBÉ par l'ordonnanceur
  beam-anchoré pour le beam-sync en boucle d'attente ; il compte pour le code de jeu non-spinnant.)
- `NEOST_IPLDELAY` (préexistant) → retard pin 4 cyc (approx `ipl_fetch_next`). Reste défaut OFF.

`src/core/Tracer.cpp` : `NEOST_TRACE_CYC=1` → colonne `cyc=` (harnais). `tools/trace_diff.py` :
mode `--periods`.

**SÛRETÉ vérifiée (défaut ON)** : `run_etalons` 19/0 + TOUS OK (zone active byte-identique Hatari ;
`overscan_top` re-baseliné — 56 px en bordure haute overscan SEULEMENT, zone active 0 px). A/B intact :
`NEOST_RAM_SLOT=0 NEOST_IACK=0` reproduit l'ancien comportement (banc respulse : trick=1→0).

---

## 5. ✅ CONVERGENCE INSTRUCTION — COMPLÈTE (validée par workflow 6 classes)

Le différentiel a été piloté vers 0 sur **tout le jeu d'instructions courant** (workflow 6 agents,
banc `tools/make_cycle_bench.py` par classe). **NEOST_RAM_SLOT converge 14/14 boucles** (vs 2/14 sans) ; le Δ+2 sur
quasi toutes (off) = le créneau bus manquant (WinUAE arrondit chaque période à un multiple de 4). Verdict **avec
NEOST_RAM_SLOT=1** :
- ✅ **5/6 classes 100 % OK** : modes d'adressage (toutes variantes src/dest), ALU & comparaison,
  branches & flot (Bcc/BRA/BSR/JMP/JSR/RTS/DBcc), décalages/rotations/bits, unaires & divers (y
  compris **écritures MMIO shifter `$8240/$8260/$820A`** — le `syncCpuBus` empirique de NeoST datait
  DÉJÀ comme WinUAE `M68000_SyncCpuBus`). MUL/MOVEM/move.l : OK.
- ✅ **DIV** (seule divergence résiduelle, Δ+4) : CORRIGÉE. Cause root-causée : Moira faisait
  `writeD; prefetch; SYNC(idle)` vs WinUAE `idle; store; prefetch` → le prefetch du DIV était aligné
  à la phase PRÉ-idle au lieu de POST-idle (DIFF ssi idle%4==2). **Fix** : reorder dans le chemin DIV du 68000
  (`execDivWord`, chemin commun de `execDivs`/`execDivu`, `MoiraExec_cpp.h` ; commit de fork `e4da365` du 2026-06-17). Neutre sans
  RAM_SLOT (étalons inchangés), converge avec.
  ⚠ **Perdu à la vendorisation du 2026-06-25, rétabli le 2026-10-20** par le port du
  correctif amont équivalent `f90fc50`, désormais gardé par la sonde `cpu_div_ram`
  (cf. `extern/moira/NEOST_VENDOR.md`).

⇒ **La datation cycle d'instruction de NeoST = WinUAE, cycle pour cycle, sur tout le jeu courant.**
C'est le « full WinUAE timing convergence » au niveau INSTRUCTION.

## 6. ✅ FONDATION CORRIGÉE — dispatch BLOC (Enchanted Land DÉBLOQUÉ)

**Le DEADLOCK EL N'ÉTAIT PAS la convergence ni PT — c'était le MODÈLE DE DISPATCH sync-driven.**
A/B décisif (réponse au « reconsidérer la fondation ») : repasser au **dispatch BLOC** (CPU borné à
l'événement suivant + dispatch à la frontière via `runTo`, modèle pré-sync-driven) **tout en gardant
PT=true + RAM_SLOT** → **EL DÉ-DEADLOCKÉ** : l'INTRO (logo Thalion + pluie) rend **PROPREMENT** (vérifié
visuellement ; était 0 %/NOIR dès la trame ~1200 sous sync-driven). Le sync-driven (dispatch
mid-instruction `do_cycles` WinUAE) faisait atteindre à EL sa boucle beam-sync `$EE78` ~50 lignes trop tard (spin
infini → deadlock noir) SANS corriger le jitter
(déjà falsifié) = **net-négatif, RÉFUTÉ**. La convergence d'instruction est **indépendante du dispatch**
(PT=true suffit). Validé au passage en défaut du dispatch bloc : étalons 19/0 + TOUS OK, différentiel 14/14
(RAM_SLOT), LX inchangé ; le sync-driven restait en opt-in `NEOST_SYNC_DISPATCH`, et `NEOST_SYNC_DISPATCH=1`
reproduisait le deadlock (A/B). Ce modèle a été **supprimé** le 2026-08-28 (A34, `tools/env_locks.json`).

> ⚠️ **NUANCE (vérifiée à l'image)** : le bloc DÉ-DEADLOCKE EL et rend l'INTRO propre, mais le
> niveau EN JEU (recette `--joy-at 3100 0x80` → frame 13000) **SCRAMBLAIT encore** (garbage plein écran).
> C'est le **résidu EL d'origine** (tricks fullscreen hi-res per-ligne, V2 res-switch / beam-sync), qui
> PRÉ-DATE le sync-driven (lequel l'avait juste enterré sous un deadlock pire). ⇒ le bloc RESTAURE l'état
> pré-sync-driven (intro propre, jeu scramble), il NE corrige PAS le scramble : c'est l'objet du § 7.
>
> ⚠️ Le dé-deadlock = le DISPATCH BLOC, PAS RAM_SLOT (EL identique avec/sans).

## 7. Enchanted Land en jeu : diagnostic du 2026-06-18 (résolu le 2026-07-02)

Avec la fondation bloc+PT, plus de deadlock ; EL boote, intro propre. Restait la corruption EN JEU (scroll), résolue
par le journal du 2026-07-02 (cause finale : saut STOP, 5ᵉ passe). Cette section garde les mesures et les réfutations
du 2026-06-17/18.

### Correctif `NEOST_VC_WAIT` 2→0

`NEOST_VC_WAIT` défaut 2→0 (`Shifter.cpp`, lecture `$FF8205/07/09`). Diff datation à
l'oracle EL en jeu (poll fullscreen) : le wait-state +2 par-lecture **double-comptait** le +2 que
`NEOST_RAM_SLOT` (défaut-ON) fournit déjà → les boucles de poll dérivaient de **+4 cyc/itér** :
`$ee78` (sync-scroll) 24 vs Hatari **20** ; `$3700` (double lecture) 40 vs **36**. Avec VC_WAIT=0 :
**les deux = Hatari exactement**, étalons **byte-identiques** (spec512/overscan_top/scroll/glue 19-0),
et **EL en jeu passe de garbage scramblé à paysage rocheux NET**. L'ancien commentaire « +2 requis »
datait d'avant RAM_SLOT défaut-ON. Restait un résidu de corruption (bande droite).

### Symptômes et cibles de l'oracle

Résidu = 2 symptômes, root-causés contre l'oracle Hatari EL en jeu — pas la géométrie par-ligne, mais la phase
CPU↔faisceau du beam-sync d'EL :

1. **Ligne du haut qui clignote** : le trick top-border (toggle `$FF820A` 60/50 Hz, PAS la res) rate
   **~6/40 trames** (~15 % ; la première ligne affichée, `glueStartHBL_`, bascule 34↔63). MÉCANISME : EL pose 60 Hz (ligne 32, arme 34)
   → 50 Hz (L33, *annule* → 63) → 60 Hz (L33 cyc~464, *ré-arme* → 34). Le ré-arme DOIT tomber sur L33 (cyc < 512).
   Quand la phase dérive tard, il glisse sur L34 cyc~8 → condition `line==Top_Pos-1` fausse → trick perdu.
2. **Scroll qui saute** : la boucle de sync-scroll d'EL (`pc=$3700`, poll `$FF8209` tous les ~36 cyc,
   `addr`+18 o/poll) sort à des points variables → 32-52 % px changent/trame (joueur immobile).

**Oracle Hatari (cmd-fifo+SPACE, 601 trames de jeu) : top-border retiré 601/601 = 100 % STABLE** — le flicker est un
bug NeoST. Capture pilotée directement : 1ʳᵉ ligne non-noire = 64/64/64 (3 screenshots), `detect remove top` = 76
(≈1×/trame) [⚠ un oracle « remove-top=0 » était FAUX] ; capture 832×588 → ligne 64 = ligne 32 en coords NeoST (×2) =
les trames « ouvertes » de NeoST. Cibles mesurées (trace `video_sync`) : l'écriture 60 Hz tombe cyc
**~444 (440/444/448), jitter ±8** chez Hatari (marge 68 à la frontière). NeoST : exécution brute cyc **~464 (+20),
jitter ±26** (436-488, queue à ~504) ; PUIS `kSyncWriteOffsetCyc=+16` → la GLUE voit **480** (vs 444 Hatari, +36).
Marge à la frontière (512) = 32 < jitter → franchit ~15 %. **Avec le jitter de Hatari (±8) même à 480 :
488 < 512 → stable.** Donc c'est le JITTER (×3) le tueur, pas la moyenne.

### Faits mesurés sur la datation (2026-06-18)

Outils : `Cpu68k::cyclesIntoInstr()` + `NEOST_WRITE_DIAG` (classe `Shifter`, aujourd'hui dans `VideoGlue.cpp`).

1. **`liveFrameClock` au `write8` est DÉJÀ LIVE** : `cyclesIntoInstr` (cycles écoulés DANS l'instr au
   callback) = **into=2..16 selon l'instruction** (clr.b $820a into=14, move.b #imm into=10, move.b
   dn,(an) into=2), PAS 0. Donc fcRaw capture DÉJÀ la position sous-instruction `P`. Le calcul faithful
   Hatari-CE (`currcycle+4` = FIN d'accès) = **fcRaw + 2, CONSTANT pour TOUTES les instructions** (la
   position variable est déjà dans fcRaw). ⚠ `clr.b (xxx).w` = **16 cyc** (pas 12 comme supposé) → into=14
   → fcRaw+2 = instr_start+16 = fin = Hatari clr-family ; move.b #imm into=10 → fcRaw+2 = instr_start+12 =
   length−4 = Hatari move-family. **Le +2 reproduit Hatari pour les deux familles — il n'y a PAS d'offset
   par-instruction à porter.**
2. **Le faithful (+2) corrigeait le JEU mais cassait le LOADER.** Re-arm clr.b L33 : fcRaw 432-508 (mesuré,
   n=130) → +2 = max 510 **< 512** ⇒ **0/130 fail**. MAIS net+2 (= `SYNC_OFF=-14`) rend l'**intro NOIRE**
   (capture vérifiée, EL reste à l'intro, dominante bleue). Le `+16` était load-bearing via le couplage
   **écriture→glue VDE→lecture videoCounter→sync loader** (PAS la datation). Borne MESURÉE : offset écriture **≥ +14**
   (intro noire à +12 ; +14 → intro OK + jeu **36/40** ; +16 → 34/40 ; +10/+12 → intro cassée). (`+14` au lieu de
   `+16` = +2 trames marginal mais risque l'étalon `overscan_top` ; non shippé.)
3. **Le re-arm vit dans un STABILISATEUR NOP-SLIDE AUTO-MODIFIANT, pas un handler HBL.** Dump runtime
   (2 dumps même trame 0x36c0/0x36e0 DIFFÈRENT de 2 octets = auto-modif confirmée) : `move.w #$60,d2` →
   boucle `move.b (a0),d0 / cmp.b #$40 / bgt / dbf d6` (poll `$8209` via a0, ≤8×) → `sub.w d0,d2 / lsl /
   écriture dans un nop-slide` = stabilisateur ST classique qui LIT le faisceau et corrige sa propre
   position. **Le jitter (sd≈18, spread 76, 432-508, série QUASI-ALÉATOIRE) = le stabilisateur NE
   VERROUILLE PAS** (Hatari ±8) — il est NOURRI par un videoCounter inexact.
4. **DISCREPANCE READ source-groundée (+10) :** Hatari `Video_CalculateAddress` (video.c:1396) =
   `Video_GetCyclesSinceVbl_OnReadAccess() − 8` = `[since_vbl + (currcycle+4)] − 8`. En repère Moira
   (read8 tire à `access_start+2` après le `SYNC(2)` de tête) ⇒ Hatari date l'adresse à **`beamClock − 6`**.
   NeoST `videoCounter()` = **`beamClock + 4`** (kVideoCounterReadOffsetCyc d'alors) → **+10 cyc trop tard**. Mais
   le ramener vers le faithful (−6) EMPIRAIT le jeu (VC_OFF=−4 → 0/40) : le `+4` était jointement calibré avec
   le `+16` write.
5. **Les hacks write/read étaient JOINTEMENT CALIBRÉS, pas séparables.** Le write est hard-borné **≥+14
   INDÉPENDAMMENT du read** (testé write+2 × read{−6,−2,+2} → intro NOIRE dans les 3 → le loader casse par
   le write seul, le read ne le sauve pas). Read `VC_OFF` CHAOTIQUE (+2→38/40, +4→4/40, +6→0/40 ; balayage
   antérieur : VC_OFF best=+6→**2/40**, jamais 0). `RAM_SLOT_PHASE` sans effet (mean→475) ; `IPLFETCH` sd→107 PIRE ; `IACK=0` casse
   EL (40/40 fails : le bloc E-clock@IACK est nécessaire mais insuffisant). `RAM_SLOT` pèse **+37 sur la MOYENNE**
   (468 vs 431 sans) mais **+4 sur le jitter** (sd 18.5 vs 14.6).

⇒ Conclusion d'alors : **refonte coordonnée** — converger ENSEMBLE write (+2), read (−6), alignement bus RAM_SLOT et
le résidu de phase ~+24 (re-arm NeoST 468 vs Hatari 444). Chaque pièce SEULE casse. Plan au § 8, exécution au journal
du 2026-07-02.

### Hypothèses réfutées

- **Datation d'écriture PAR-INSTRUCTION** (« le `+16` fixe sur-date différemment selon l'instruction ») : fausse, faits
  1 et 2.
- **Réduire `kSyncWriteOffsetCyc=+16` seul** (`NEOST_SYNC_OFF<0`) : CASSE la progression d'EL (reste à l'intro) —
  l'offset alimentait la glue live que les reads `$FF8209` consultent (load-bearing, pas redondant comme VC_WAIT).
- **Géométrie par-ligne** : au banc, dérive fixe-vs-variable EL = −8..−24 cyc seulement, négligeable ; `NEOST_V2`
  EMPIRE → 9 fails.
- **Offset statique** : balayés VC_OFF/LEAD/ECLOCK_PHASE/SYNC_OFF/IACK + 2D : **MIN = 2 fails, jamais 0**,
  comportement chaotique = instabilité de feedback.
- **Branche Glue manquante** : `updateGlueState` (`VideoGlue.cpp`) est un PORT FIDÈLE de `Video_Update_Glue_State`
  (video.c:2244-2438) — constantes identiques, branches right-border freq=60 (video.c:2782-2800) et res hi-res
  fin-de-ligne (2683-2800) présentes ; glue-selftest 19/19. Les bordures G/D d'EL S'OUVRENT (terrain rendu bord-à-bord), les écrans
  statiques (logo, crédits) sont PROPRES, la corruption est spécifique au SCROLL ACTIF. `endVideoLine`
  (`VideoCounter.cpp`) avance déjà `vc_.lineBase` du stride réel via `glueLineBytes`. ⚠ NE PAS ajouter de branche Glue.
- **Largeur d'affichage RIGHT_OFF** : artefact de bbox (§ 3).

### Recettes : en jeu, oracle, banc respulse

```sh
./build/neost-headless roms/tos102fr.img --disk "disks/st/Enchanted Land (1990)(Thalion).st" \
    --machine st --mem 512k --keys-at 3500 " " --frames 4200 --shot-every 1 /tmp/el_
```

- **CLÉ : PAS de `--fastfdc`** — il casse le loader EL (→ écran noir, ce qui faisait croire l'ancienne
  recette `--joy-at 3100 0x80` « périmée »). **SPACE démarre EL** (clavier, = joystick 0 px diff) ;
  l'intro propre est à ~3000, le jeu à ~4000 (terrain rocheux + crédits). Corruption objectivée le 2026-06-18 :
  **32-52 % des pixels changent trame-à-trame** (joueur immobile). Intro byte-propre = Hatari.
- **Oracle EL en jeu** : EL démarre à la **touche SPACE** (pas seulement au feu joystick) → injectable dans Hatari via
  `--cmd-fifo` + `hatari-event keypress 57`. ⚠ `--cmd-fifo` désactive le fast-forward → run TEMPS RÉEL (~72 s pour
  atteindre l'intro vbl ~3600, puis SPACE ; ~95 s avec `--trace cpu_disasm,cpu_video_cycles,video_sync`) ;
  `--avirecord --avi-vcodec png` capture la scène. Hatari rend alors le **niveau PROPRE** (paysage rocheux + crédits).
- **Banc `tools/make_respulse_test.py`** : handler HBL faisant `res=02`/`res=00` en fin de ligne par ligne (mécanisme
  fullscreen d'EL) ; **boote dans NeoST ET Hatari SANS input**. Résultat du 2026-06-17 : screenshot NeoST≠Hatari
  **40-49 %**. Rapide, mais **proxy imparfait** (Hatari n'y retire les bordures que par intermittence) : l'oracle EL
  réel est la cible.

### Overscan vertical au banc respulse (état du 2026-06-17)

Hatari rend les lignes 2..273 (haut+bas retirés), NeoST 29..228 (`start=63 end=263` inchangé). La dérive MOYENNE
correspond (+78) mais la PHASE ABSOLUE par-ligne différait : pour que le retrait HAUT TIENNE, la paire
`res=02`/`res=00` doit STRADDLE une frontière de ligne (sinon le `res=00` 50 Hz RÉAJOUTE la bordure haute sur la même
ligne précoce). Hatari culmine cyc **500-508** → `res=00` déborde sur la ligne suivante (straddle) ; NeoST culminait
**476-492** et gardait la paire sur la même ligne (ordonnancement HBL grille-fixe `N*cpl+508` → positions QUANTIFIÉES
qui ratent [496,508]). La dérive de Hatari **ALTERNE 76/80** (écritures res alignées sur la grille bus 4 cyc) ; NeoST
était steady +78 (écritures IO `$8260` = FAST). Un offset constant ne ferme pas l'écart (`RAM_SLOT_PHASE`/`IACK_LEAD`
balayés : ne bougent que le bas 228→259, jamais le haut).

---

## 8. Plan de la refonte beam-sync du 2026-06-18 (exécuté)

**Thèse unifiante (établie 2026-06-18).** Le clignotement EL, l'overscan vertical EL, et le jitter de titre
LX sont le MÊME bug : la phase CPU↔faisceau de NeoST diffère de WinUAE d'un petit résidu (**~+24 cyc sur le
re-arm EL : 468 vs Hatari 444**). Les « hacks » de datation (`kSyncWriteOffsetCyc=+16`, read offset `+4`,
`NEOST_VC_WAIT`, le couple `RAM_SLOT`+`IACK`) sont des rustines **localement calibrées AUTOUR de ce résidu**.
Preuve qu'ils sont co-calibrés et inséparables : bouger UNE pièce vers sa valeur fidèle casse autre chose
(write+2 → loader noir ; read−6 → jeu pire ; RAM_SLOT=0 → overscan perdu). ⇒ **la convergence doit être
COORDONNÉE** : tout fidéliser ENSEMBLE, puis retirer les rustines, puis recalibrer à l'oracle.

**Cibles fidèles, source-groundées (portées ensemble) :**
| # | Quantité | NeoST au 2026-06-18 | Fidèle Hatari (source) | Écart | Porté le |
|---|---|---|---|---|---|
| 1 | **Datation read videoCounter** | `beamClock + 4` (Shifter `kVideoCounterReadOffsetCyc`) | `beamClock − 6` = `Video_CalculateAddress` (video.c:1396) = `[sinceVbl + currcycle+4] − 8`, repère Moira read8 = `access_start+2` | **+10** | 2026-07-03 (−6 ; étape −14 le 2026-07-02) |
| 2 | **Datation write freq/res** | `+16` (Shifter `kSyncWriteOffsetCyc`) | `+2` = `fcRaw+2` (fcRaw LIVE capte déjà la pos sous-instr ; `Cycles_GetInternalCycleOnWriteAccess` CE = `currcycle+4`) | **+14** (⚠ borné ≥+14 par le loader tant que 1+3 pas faits) | 2026-07-03 (+2 ; étape −6 le 2026-07-02) |
| 3 | **Alignement bus RAM_SLOT** | `chipWait8` appelé APRÈS le `SYNC(2)` de tête (align au MILIEU de l'accès) ; +37 sur la moyenne du re-arm | `wait_cpu_cycle_read/write` (custom.c) align AVANT les 4 cyc d'accès | à quantifier (suspect : sur-compte le résidu +24) | 2026-07-02 (`slot=(c+bias−2)&3`, biais de +2) |
| 4 | **Résidu de phase** | re-arm @ 468 | @ 444 | **+24** | 2026-07-02 (attribué : quatre biais) ; re-arm mesuré 438/442/446 le 2026-07-09 |

L'ordre d'attaque (attribuer le +24, puis read, puis write, puis retirer les rustines) a été suivi : journal du
2026-07-02.

**Métrique de feedback (le tableau de bord de la refonte) :**
- Flicker EL : `NEOST_GLUE_STAT=1 … --keys-at 3500 " " --frames 4080 | grep -oE "start=[0-9]+ end=" | tail -40` → viser **40× start=34, 0× start=63** (34/6 au 2026-06-18).
- Jitter du re-arm : `NEOST_WRITE_DIAG=1 … | grep "val=00" | grep "pc=0036ee" | grep "line=33"` → cyc
  432-508 (sd≈18) au 2026-06-18 ; cible Hatari ±8 (≈440-448). C'est le verrou : tant que sd>10, le stabilisateur rate
  ~10 %.

**⛔ Impasses RÉFUTÉES — NE PAS refaire** (toutes mesurées) : datation write PAR-INSTRUCTION (fidèle = `+2`
CONSTANT, pas par-instruction) ; tuning d'offset write OU read SEUL (chaotique/borné/casse loader-étalons) ;
`RAM_SLOT_PHASE` (sans effet sur le +37) ; `NEOST_IPLFETCH` (jitter sd→107, PIRE) ; `IACK=0` (casse EL) ;
géométrie par-ligne / `NEOST_V2` (pire) ; ajouter une branche Glue (`updateGlueState` = port fidèle) ; modèle de
dispatch sync-driven (§ 6).
