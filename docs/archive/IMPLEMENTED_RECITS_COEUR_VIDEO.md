# Récits retirés de docs/IMPLEMENTED.md — cœur et vidéo (2026-06 à 2026-10)

Dossier clos. Texte d'origine des puces de `docs/IMPLEMENTED.md` réduites à leur état final le 2027-01-01 :
tâtonnements, calages successifs, validations d'époque. Les valeurs en vigueur sont dans
[IMPLEMENTED](../IMPLEMENTED.md) et dans le code ; ce fichier ne fait foi que pour l'histoire. Les passages restés mot pour mot dans IMPLEMENTED ne sont pas répétés ici : un
renvoi les remplace. Les mentions
« 2 cœurs » et « Musashi » décrivent un cœur retiré depuis.

Document vivant qui renvoie ici : [docs/IMPLEMENTED.md](../IMPLEMENTED.md), d'où ce texte a été retiré lors du
nettoyage du 2027-01-01.

## Retrait de Musashi et sélecteur de cœur

- **Cœur Musashi RETIRÉ — Moira seul cœur 68000.** L'ancien cœur Musashi (rapide mais
  **non cycle-exact**) n'apportait plus rien face à Moira (cycle-exact) et doublait chaque
  chemin du wrapper `Cpu68k`. Suppression : sous-module `extern/Musashi` (`git rm`,
  `.gitmodules`), sources `m68k*.c`/étape `m68kmake` (CMake), tous les `#if NEOST_HAS_MUSASHI`
  de `Cpu68k`/`Tracer`/`Blitter`, sélecteur de cœur du GUI et de l'UI WASM. Moira devient
  **requis** (CMake faute s'il manque). Désassemblage du `Tracer` et du `--disasm` headless
  reporté sur `moira::disassemble` (`Syntax::MUSASHI` → format de trace inchangé). **Rétro-compat
  conservée** : `--cpu`/`cpu=`/`?cpu=` n'acceptent plus que `moira`, mais une ancienne valeur
  `musashi`/`uae` est tolérée — on AVERTIT puis on bascule sur Moira (`Cpu68k::parseCore`).
  Boot EmuTOS 192 → bureau GEM et diagnostics inchangés.
- **Sélecteur de cœur CPU** (`--cpu`, `neost.cfg` `cpu=`, WASM `?cpu=`) : ne vaut plus que
  `moira` depuis le retrait de Musashi (ci-dessus) — une ancienne valeur avertit et bascule.
  Moira (cycle-exact, VENDORISÉ dans `extern/moira`) boote EmuTOS pixel-identique et délivre
  les IRQ.
- **Moira en mode cycle-exact** : puce en vigueur dans [IMPLEMENTED § Cœur Moira](../IMPLEMENTED.md#cœur-moira). À l'origine le
  réglage était dans `MoiraConfig.h` (`MOIRA_PRECISE_TIMING = true`, `MOIRA_MIMIC_MUSASHI = false`), « c'est l'apport de
  Moira sur Musashi », et le rapport série du diag ST était octet-identique à Musashi.

## Ordonnanceur et quantum sous la ligne

- **Ordonnanceur d'événements daté** (`Scheduler`, idée `cycInt.c`) : la trame est
  pilotée par les échéances (vidéo, timers MFP, FDC, son DMA…) à horloge CONTINUE.
- **Quantum CPU « sous la ligne »** (port du modèle Hatari `cycInt` + cœur cycle-exact
  Moira). Deux mécanismes :
  - **Horloge live** (`Scheduler::liveNow` = `Cycles_GetClockCounterImmediate`) : un
    timer programmé en plein bloc CPU est daté à l'instant RÉEL de l'écriture (et non
    au début du quantum), précis à la sous-instruction sous Moira.
  - **Préemption du timeslice** (`Cpu68k::endTimeslice`) : quand une écriture matérielle
    arme un événement plus proche que la cible du bloc, le CPU rend la main à la
    frontière d'instruction suivante (drapeau Moira) et la boucle
    re-planifie. Latence d'IRQ timer ramenée de **~47 000 cyc** (un timer court armé
    juste avant un `STOP` était sauté par l'optimisation STOP) à **~130 cyc** (1 instr),
    sans changer le boot (EmuTOS/TOS pixel-identiques, histogramme d'IRQ inchangé).
    Métrique exposée par le headless (`timer IRQ retard max` / `préemptions`).

## Dispatch en bloc et convergence Moira-WinUAE

⚠ `NEOST_SYNC_DISPATCH`, décrit ci-dessous comme un opt-in, a été supprimé le 2026-08-28 (`tools/env_locks.json`).
Les datations « read −14 / write −6 » ont été remplacées depuis (lecture −6, écriture +2, `core/ShifterInternal.hpp`).
Les trois « Reste » (corruption EL en jeu, overscan vertical, lock à 72 %) sont soldés par la 5ᵉ passe ci-dessous.

- **Dispatch d'événements BLOC (réfute le sync-driven) — Enchanted Land DÉ-DEADLOCKÉ.** Le modèle
  « sync-driven » (dispatch des events HBL/VBL/Timer-B EN COURS d'instruction depuis `Moira::sync()`,
  do_cycles WinUAE) deadlockait EL (boucle beam-sync `$EE78` jamais servie → écran noir dès la trame
  ~1200) SANS corriger le jitter (falsifié). Retour au **dispatch BLOC** (CPU borné à l'événement
  suivant + dispatch à la frontière via `runTo`, pré-sync-driven) **par DÉFAUT**, en gardant
  PT=true → intro/écrans statiques d'EL propres. Sync-driven en opt-in `NEOST_SYNC_DISPATCH` (reproduit
  le deadlock, A/B). Validé : étalons 19/0, LX inchangé. Reste la corruption EL EN JEU (scroll), chantier
  vidéo V3 (cf. [`docs/MOIRA_WINUAE_CONVERGENCE.md`](../MOIRA_WINUAE_CONVERGENCE.md)).
- **Convergence cycle Moira↔WinUAE — beam-sync (DÉFAUT ON depuis 2026-06-17).** Harnais différentiel
  (`NEOST_TRACE_CYC` colonne cycle absolue dans le `Tracer` + `tools/trace_diff.py --periods`) :
  compare les cycles/boucle des deux cœurs. `NEOST_RAM_SLOT` (align créneau bus 4 cyc sur la RAM CHIP16,
  port `wait_cpu_cycle`) + reorder DIV (`SYNC(idle)` avant prefetch ; perdu à la vendorisation,
  rétabli le 2026-10-20 et gardé par la sonde temporelle `cpu_div_ram`) → **14/14 boucles
  d'instructions = WinUAE** au différentiel (bancs `tools/make_cycle_bench.py`). **PERCÉE** : `NEOST_RAM_SLOT`
  + `NEOST_IACK` (E-clock @ IACK) ENSEMBLE font tomber la dérive du faisceau sur Hatari (+78/ligne) et
  DÉCLENCHENT l'overscan beam-sync d'Enchanted Land (banc `tools/make_respulse_test.py` vs oracle
  `--trace video_res`) — séparément, aucun des deux ne suffit. **Désormais défaut ON** (`=0` pour
  désactiver) ; zone active byte-identique Hatari, `overscan_top` re-baseliné (56 px en bordure overscan
  seule). Reste l'overscan VERTICAL (phase absolue par-ligne). Détail/limites → doc maître.
- **Refonte beam-sync COORDONNÉE (2026-07-02) — le résidu de phase +24 ATTRIBUÉ et CORRIGÉ.**
  Oracle Hatari 2.6.1-devel bâti dans `extern/hatari/build` (Ubuntu). Quatre biais mesurés et
  retirés ENSEMBLE : **(1)** IACK sur-compté +8 (E-clock+bloc appliqués PAR-DESSUS les SYNC stock
  de Moira) → hooks `iackSyncBefore/After` AU point d'IACK réel (`MoiraExceptions_cpp.h` vendorisé,
  `NEOST_IACK_AT` défaut ON) — fait émerger le motif mod-20 des positions d'IRQ = Hatari ; **(2)**
  `chipWait8` alignait le point-MILIEU de l'accès au lieu du DÉBUT (WinUAE) → fin d'accès ≡0 mod 4
  = Hatari ; **(3)** origine d'horloge trame +8 vs coordonnées ligne Hatari → datations calibrées à
  l'oracle : read `$FF8205/07/09` **−14** (banc poll + variante `lsr#3` : l'ancien +4 était faux de
  +8 octets, invisibles en palette), write freq/res **−6** (calibrateur loader EL beam-syncé =
  Hatari EXACT) — **rustines +16/+4 retirées** ; **(4)** IRQ HBL à la frontière de ligne (512,
  `HBL_VIDEO_CYCLE_OFFSET=0`) au lieu de cpl−4. + 2 bugs structurels débusqués par l'oracle :
  **commit du compteur vidéo à DE_end** (une impulsion 60 Hz datée 376 arrivait APRÈS → `$8209`
  figé → **loader EL bloqué à jamais**) → commit PARESSEUX en tête de `renderLine` (≙ Video_EndHBL) ;
  **`Video_RestartVideoCounter` porté** (ligne 310/260 cycle 56, event `VC_RESTART`) : la base est
  relue à CET instant (après le handler VBL du jeu) — sans quoi le stabilisateur beam-sync d'EL
  lisait l'ancien buffer double-buffer toute la trame. **Validé** : poll-bench 180/180 byte-identique
  Hatari (2 variantes), loader EL réparé, bordure haute EL stable (38-40/40), **Lethal Xcess titre
  0,00 % de churn** (était ~1,5 %), étalons 19/0 + TOUS OK (`overscan_top` re-baseliné : l'ancienne
  référence était fausse de 24 px, vérifié pixel-à-pixel contre Hatari). Reste (pièce vidéo) : le
  moteur fullscreen d'EL verrouille à 72 % avec ses impulsions freq à −16 vs oracle → micro-sauts
  de scroll résiduels (cf. doc maître, bloc 2026-07-02).
- **Saut STOP : double comptage du quantum CORRIGÉ (5ᵉ passe, 2026-07-02) — lock moteur EL
  100 %.** Dans le chemin STOP de `Cpu68k::run` (modèle bloc), `setClock(jumpTo)` +
  `syncTo(jumpTo)` avançaient `sched.now_`, mais le retour `ran` (et `cyclesRunInQuantum`)
  mesuraient toujours depuis l'ANCIEN début de quantum → le `runTo(now+ran)` de Machine
  recomptait le saut : `sched.now()`/`liveNow()` prenait une avance **δ = 4..26 cyc** sur
  l'horloge CPU, stable jusqu'au STOP suivant. Toute la datation vidéo (beamClock, lectures
  `$8209`, écritures freq/res) était décalée de δ vs les créneaux bus — impossible sur le vrai
  matériel. Quand δ ≡ 2 (mod 4), le calibrateur beam-sync d'Enchanted Land déverrouillait
  (corrélation mesurée 546/546 lock à phase ≡0 vs 69/69 unlock à ≡2). Fix : **rebase de
  `quantumStartBus_/Clock_` après le saut**. Le taux de lock du moteur fullscreen passe de
  46,9 % à **100,0 %** (12402/12402 écritures freq à la position Hatari-exacte) — micro-sauts
  de scroll éliminés. Résout aussi deux mystères de la 4ᵉ passe (mêmes causes) : le **commit
  VBL ne casse plus le loader EL** → `NEOST_RAISE_COMMIT` **défaut 3 = HBL+VBL** (modèle
  fidèle Hatari CE complet), et `NEOST_IPLFETCH=1` ne casse plus le loader (reste opt-in).
  + **Broche MFP exacte portée** (`NEOST_MFP_EXACT`, défaut 3) : anti-datation du tic Timer B
  event-count (≙ `MFP_TimerB_EventCount` avec `Delayed_Cycles` — le délai de 4 cyc court
  depuis l'échéance TIMER_B servie, pas la frontière de bloc) + prise à la frontière courante
  quand le délai est déjà écoulé (≙ `MFP_ProcessIRQ`) — fidèle, non nécessaire au lock (A/B).
  Diagnostics gated ajoutés : `NEOST_FRAME_DIAG`, `NEOST_BUS_DIAG=<page-pc>`, champ `into=`
  dans `NEOST_VC_TRACE`. **Validé** : étalons 19/0 TOUS OK aux défauts finaux, loader EL OK,
  LX titre 0,00 % churn, SHO titre/menus propres (période HBL régulière, pas de double-prise).

## Généalogie des formats d'état v21 à v51

- **Sauvegardes v51** (2026-10-18) (`kStateVersion`) : intervalles « Shifter arrêté » et ligne du dernier
  changement de résolution Shifter, `lastMouseMode_`/`joysticksEnabled_` IKBD, repère
  `capW` des événements son DMA, bouchon RS-232 retiré de l'état, v51 ;
  résolution côté Shifter (`$FF8261`, res 3) et
  échantillon IPL différé Moira (`iplDeferred`, CPU3) v50 ; crédit de recouvrement CPU/blitter v49,
  handles GEMDOS HD v48 ; progression TX ACIA et réception SCI partielles v47 ;
  ajoutées à l’initialisation du diviseur ACIA clavier v46. États antérieurs
  refusés explicitement. Cible et secteur ACSI ajoutés en v45 ;
  ajoutés à l’overrun USART MFP en attente de lecture UDR v44 ;
  ajouté au compteur Mediach FDC et aux fins de phases en indices VBL réels
  v43, eux-mêmes ajoutés à l’octet scratch son DMA $FF8920 v42 et à la
  seconde phase de changement de média FDC v41, elle-même ajoutée
  à la séquence BREAK MFP et à l’éligibilité de trame écho/RX SCC v40,
  elles-mêmes ajoutées aux fronts BREAK SCC et à la phase de reprise IKBD v39,
  à la retenue du diviseur RTC et à la phase de reprise BREAK MIDI v38,
  à la parité du TSR SCC et à la banque RTC indépendante v37,
  à la phase/pulse Zero Count SCC et aux délais UE MFP v36,
  aux fractions SCC étendues au BRG v35 et aux bornes de longues
  suspensions BREAK ; fractions TX/RX SCC v34 ajoutées à la
  suspension TSR SCC pendant BREAK v33, à
  l’indicateur TX engagé SCC et à l’octet SCI IKBD v32, à la
  largeur RX MFP en vol et au format TSR SCC v31, au
  diviseur matériel exact USART v30, à la
  sortie physique RTS SCC v29, aux
  TDR/TSR USART TX et SERIAL_TX v28, aux
  RDR/OVRN MIDI et phase USART MFP v27, aux
  TDR/TSR MIDI et échéances v26, aux
  TDR/TSR clavier et FIFO RX SCC v25, aux
  événements TX/RX SCC, file RX et autosend IKBD v24,
  à la période/échéance du monitoring v23, au délai IKBD
  et miroir Blitter v22, aux échéances ACSI/SCC et période BRG v21. Les anciens formats sont refusés
  explicitement ; le VBlank est reconstruit sans champ ajouté.
- **Save-states v51** (2026-10-20) et deux durcissements : géométrie Shifter liée à `frameMode_`, cache
  DTA GEMDOS vide refusé quand un lecteur est monté.

## Commit de scanline et ancre verticale (2026-07-12)

Le membre `liveStartHBL_` cité ci-dessous s'appelle aujourd'hui `glue_.liveStartHBL` (`src/core/VideoGlue.cpp`).

- **Ancre verticale du commit de scanline = fenêtre Glue LIVE — Lethal Xcess (STX) EN JEU
  réparé (2026-07-12)** : régression du commit au HBL ci-dessous. `commitScanline` /
  `endVideoLine` calaient la scanline committée sur `liveStartHBL_` (VDE_On **sticky** :
  passe à 34 sur TOUTE bascule 60 Hz avant la ligne 63 — même une paire 60/50 qui
  n'ouvre PAS réellement le haut, Hatari exigeant que le 60 Hz couvre la comparaison
  de fin de ligne 33). La calibration du loader de Lethal Xcess émet une telle paire à
  la ligne 32 de CHAQUE trame puis relit $FF8209 à la ligne 262 pour vérifier si son
  overscan a pris : le commit sur l'ancre sticky faisait avancer le compteur vidéo à
  travers les 29 lignes de bordure haute (160 octets chacune, `glueLineBytes` ignorant
  la fenêtre VERTICALE) → le poll lisait base+228 lignes au lieu de base+199 → le jeu
  croyait le haut ouvert → **écran en jeu déchiré** (HUD dupliqué mi-écran, bandes
  décalées, palettes croisées) puis chargements en échec. Fix : `commitAnchor()` =
  `max(liveStartHBL_, glueStartHBL_)` sur trame à écritures freq/res (la machine Glue
  LIVE, port fidèle de `nStartHBL`, fait foi), **latché au 1ᵉʳ commit** de la trame
  (une re-fermeture tardive ne ré-indexe pas `lineSnap_`/`vc_.lineY` en cours de trame
  — verrou Cuddly conservé) ; reset à `beginFrame` ; sérialisé (save-states → **v6**).
  Un vrai retrait haut (EL) donne 34 des deux côtés → chemin EL inchangé. Validation :
  in-game LX pixel-identique au commit pré-régression sur toutes les trames sondées
  (22000–25900, mêmes entrées), flux de lectures $FF8209 byte-identique sur 2 900
  trames (~3 M lectures), oracle Hatari en jeu conforme (Xvfb + xdotool, disque B
  monté — le jeu ne démarre qu'avec le disque 2 : titre → SPACE → music select → FEU
  → briefing → FEU tenu) ; suite `run_all --tier full` verte, sprites EL en jeu
  toujours présents (100/100 trames), `--save-state-test` déterministe. Diag ajouté :
  `NEOST_VC_TRACE=1` trace chaque lecture du compteur vidéo (fc/ligne/valeur).
- **Commit de scanline au HBL — sprites d'Enchanted Land EN JEU réparés (2026-07-12)** :
  `Shifter::commitScanline`, appelé depuis `Machine::onHbl` = port de l'appel
  `Video_EndHBL` du handler HBL d'Hatari (video.c:3337). La capture par-ligne au
  faisceau (`lineSnap_`) se fait désormais à la fin de la ligne MÊME (~cycle 512),
  plus au RENDER (cycle 376) de la ligne active suivante : ce commit paresseux datait
  la capture ~380 cycles trop tard — et en overscan HAUT, la grille RENDER restant
  ancrée sur `dispStartLine=63` alors que l'affichage démarre à 34, les captures
  traînaient de **29 lignes entières** (~15 000 cycles). Le moteur d'EL efface ses
  sprites logiciels en CHASSANT le faisceau (buffer UNIQUE, effacement trame paire /
  retracé trame impaire — mesuré aux dumps RAM `--dump-at`) : les lignes du sprite
  étaient capturées APRÈS l'effacement → **sprite invisible ou tronqué selon sa
  position verticale** (héros absent pendant les sauts, mèche de quelques lignes
  seule visible). Étendu au-delà de `curAH_` aux lignes affichées par la machine
  Glue LIVE (bordure basse retirée : sans capture, la bande basse retombait sur la
  RAM de fin de trame — même artefact pour un sprite en bas d'écran). Oracle Hatari
  (crack Hotline, Xvfb + xdotool + `--joystick 1`, machine à états sur la fenêtre
  live) : à l'arrêt le héros est affiché à CHAQUE trame (130-135 px) — NeoST
  post-fix idem après le transitoire de verrouillage du moteur (~50 trames au
  démarrage du jeu, alternance 1/2 puis stable, même famille que le stabilisateur
  beam-sync d'EL). Repro : `--joy-script` feu → SPACE au titre → sauts `U` ; suite
  `run_all --tier full` verte (étalons pixel, oracle, cycle-bench inchangés).

## Wakestate WS3, branche STE, longueurs de ligne, lecture du compteur

Références corrigées depuis d'après `src/core/VideoGlue.hpp` : video.c:624 et video.h:91-95 @ f0736b24. Le
wait-state de lecture du compteur est rendu par `NEOST_RAM_SLOT` ; `NEOST_VC_WAIT` vaut 0 par défaut. La
« datation des écritures freq/res +16 cycles » de la puce « Sync-scroll » a été retirée le 2026-07-02.

- **Canal « longueurs de ligne par-ligne » ACTIVÉ par défaut (2026-07-08)** : le port
  `HBL_Pos/nCyclesPerLine` (chaque « Freq_match » de la Glue fixe la position de l'IRQ HBL et
  la longueur — 224/508/512 — de la ligne courante, cumul `lineCarry_` pour les suivantes)
  était complet mais gated opt-in `NEOST_LINELEN`. Débloqué par le tranchage WS3 (les
  positions Hbl_Pos de la table sont désormais résolues), validé : étalons TOUS OK, Cuddly-ST
  190/250 vs oracle (identique au canal OFF), A/B interne EL/spec512 0 px, cloche STE
  bit-identique. `NEOST_LINELEN=0` pour désactiver (A/B). LX à re-vérifier au premier disque.
  Prérequis pratique de V2 (lignes hi-res 224 par-ligne).
- **V1 — branche STE de la Glue portée (2026-07-08)** : la machine Glue n'appliquait que le
  chemin STF sur toutes les machines. La phase 1 (freq avant DE_start) est désormais PAR
  MACHINE (`glue::Timing` : table STF WS3 / table STE), port de la branche STE de
  `Video_Update_Glue_State` (video.c:2458-2670) — le GST MCU du STE teste les positions de
  PRELOAD du MMU (36/40 : le shifter charge 16 cyc avant DE), `Line_Set_Pal` 56, HSync
  −52/−12, RemoveBorder 500, et n'a PAS le latch res à −1 cyc du GLUE STF (video.c:2237-2242).
  Nouveau trick : **LEFT_OFF_2_STE** (retour lo-res PILE au cycle 4 → retrait gauche COURT,
  +20 octets, DE_start 16, écran décalé de 8 px). Selftest : 3 cas STE ajoutés (22/22 sur
  STE, 19/19 sur ST). **Validé** : étalons TOUS OK, chemin ST strictement inchangé
  (Cuddly-ST 0 px vs oracle) ; le menu Cuddly lancé sur machine STE **casse désormais comme
  le vrai STE** (couleurs faussées, hachures, scroller corrompu) — **196/250 trames
  pixel-identiques à l'oracle Hatari-STE** (le reste = glissements de phase du clignotement
  bistable de la casse, sensible au cycle de la touche). Avant : NeoST-STE rendait le menu
  « parfait » (timings STF partout), divergence documentée du 2026-07-03 résorbée.
- **Wakeup state STF TRANCHÉ : WS3 complet (2026-07-08)** — fin de l'« hybride WS1/WS3 »
  (positions Glue WS1 + HBL 508 + VBL 64) documenté dans `docs/HATARI_DIVERGENCES.md`. NeoST
  adopte le défaut de l'oracle (`VIDEO_TIMING_DEFAULT = WS3`, video.c:626), qui partage avec le
  STE l'IRQ HBL à cpl : positions horizontales de la Glue **+1** (`glue::kWsInc` — fenêtres de
  tricks, DE stockés, RemoveBorder 503, HSync −49/−9, canal Hbl_Pos 512/508/224), **IRQ HBL à la
  frontière de ligne** (`kHblOff` 0 ; 512 en 50 Hz comme l'oracle ET comme le STE), VBL 64
  (inchangé). Découverte structurante dans le code Hatari : compteur vidéo
  (`Video_CalculateAddress`), `spec512.c`, copie écran et Timer B par défaut utilisent les
  constantes **FIXES** `LINE_START/END_CYCLE_*` (includes/video.h:91-96) HORS table wakestate → les
  ancres de rendu NeoST (56/376) restent fixes, les DE stockés (table WS, ≙ `ShifterLines`)
  sont re-normalisés −inc au rendu, et les datations read −6 / write +2 / spec512 −25 sont
  **inchangées** (fidèles-théoriques, WS-indépendantes — zéro recalibration). `NEOST_WS=1..4`
  pour A/B (WS1 = HBL cpl−4 + VBL 60). **Validé** : glue-selftest 19/19, étalons TOUS OK,
  boot STF 50 Hz **0 px** vs oracle, menu Cuddly **pixel-identique à la baseline** (190/250
  trames à 0 px vs oracle Hatari fifo-piloté, le résidu = phase d'anim des drapeaux due à la
  latence de touche oracle, identique baseline), flicker spec512 inchangé, son STE : cloche
  bit-identique (fetch FIFO suit le HBL déplacé, 0,003 % sur l'étalon DMA — voulu). Débloque
  V1/V2 (la branche STE d'Hatari se portera telle quelle) et `NEOST_LINELEN`.
- **Wait-state de la lecture du compteur vidéo `$FF8205/07/09` (+2 cyc, valeur d'abord)** —
  `Shifter::read8` échantillonne la valeur du compteur AU CYCLE D'ACCÈS (façon Hatari
  `Cycles_GetCounterOnReadAccess`) PUIS retarde le CPU d'un wait-state FIXE de **+2 cyc bus**.
  Mesuré à l'oracle Hatari sur DEUX jeux qui pollent `$FF8209` en boucle serrée pour caler
  leurs effets raster : **Lethal Xcess** (`$14ef6 : move.b $8209,d0 / beq`) = 24 cyc/itér
  chez Hatari vs **22** sans wait ; **Enchanted Land** (`$ee78`, sync-scroll) = 20 vs **18**.
  L'**ordre** est crucial (valeur AVANT le wait) : retarder le CPU sans fausser la valeur lue
  → étalons spec512 & overscan_top `--max 0` **pixel-exact inchangés**. C'est un wait-state
  FIXE, ≠ l'align-4 variable des registres couleur/résolution (`syncCpuBus`) qui, lui,
  jitterait et casserait EL. **Effet** : Lethal Xcess (STX) ne deadlocke plus sa calibration
  fullscreen (l'avance compteur atteint enfin `0xbe`=190, `$14ef6` ~94k iters ≈ Hatari) et
  **démarre** (écran-titre) ; Enchanted Land atteint son jeu au lieu de se bloquer. Diag :
  `NEOST_VC_TRACE=1` (= format `--trace video_addr` de Hatari), override `NEOST_VC_WAIT`.
  *Reste* (séparé) : le rendu cycle-exact des splits per-ligne (« beam-sync » : l'image saute
  trame à trame en jeu — commun à Lethal Xcess en jeu / Enchanted Land / Cuddly Demos), cf.
  TODO §Bordures.
- **Sync-scroll / bordures EN JEU (Enchanted Land)** — chaîne complète :
  `videoCounter` consulte la machine Glue **LIVE** (VDE_On/Off + fenêtre DE réelle,
  re-fermeture comprise — l'ancien « sticky » mentait aux calibrations) ; tics
  **Timer B pilotés par la Glue live** (par scanline, un retrait haut/bas en cours de
  trame ajoute ses tics comme `Video_AddInterruptTimerB`) ; **datation des écritures
  freq/res +16 cycles** (accès bus daté en fin d'instruction comme Hatari CE —
  calibré oracle : impulsions du jeu verrouillées à L63 c376→384) ; ancre **prefetch
  STE** (MMU −16 cyc / +8 octets, port `Video_CalculateAddress`). Résultat :
  Enchanted Land en jeu passe de 0 à 5800+/12000 trames avec tricks détectés,
  **bordures gauche/droite ouvertes** (haut partiel — stabilité haut/bas = chantier
  wait states). Étalons inchangés (spec512, overscan_top, scrolls, glue 19/19).

## Spectrum 512 : calages successifs

Le seuil « > 512 écritures » décrit ci-dessous vaut 1 aujourd'hui (`kSpec512Threshold`, `src/core/Shifter.cpp`).

- **Spectrum 512, palette intra-ligne** (port `spec512.c` + alignement bus `m68000.c` ; description en vigueur :
  [IMPLEMENTED § Spectrum 512 et palette](../IMPLEMENTED.md#spectrum-512-et-palette)). À l'origine, une trame qui
  réécrit la palette **> 512 fois** (image Spectrum 512, ≈ 48 couleurs × 200 lignes) déclenchait en fin de trame
  (`finishFrame`) le re-rendu à palette roulante. Quatre correctifs ont rendu le résultat **100 % pixel-identique à
  l'oracle Hatari** (0 px de diff sur les 4 images du diaporama, flicker éliminé) :
  - **Alignement bus 4 cyc du shifter** (port `M68000_SyncCpuBus`) : inchangé, dans
    [IMPLEMENTED § Spectrum 512 et palette](../IMPLEMENTED.md#spectrum-512-et-palette).
  - **Offset pixel↔couleur** `kSpec512AlignCyc` (définition en vigueur dans IMPLEMENTED, même section) : affiné
    de −24 à −23 une fois le flicker corrigé, puis à **−25** (2026-07-03), qui reproduit la quantification par
    cellules de 4 cycles de `spec512.c` (l'ancien −23 laissait encore des px sur 6 des 10 images du diaporama étalon).
  - **Fusion octet→mot** de `recordColorWrite` : inchangée, dans
    [IMPLEMENTED § Spectrum 512 et palette](../IMPLEMENTED.md#spectrum-512-et-palette).
  - **Datation de la LECTURE du compteur `$FF8205/07/09`** (`kVideoCounterReadOffsetCyc`, −2 à l'origine, **−6** aujourd'hui — `core/ShifterInternal.hpp`, récit dans `VideoCounter.cpp`,
    port `Video_CalculateAddress`) — pendant côté **lecture** de `kSpec512AlignCyc`. Hatari date
    la lecture du compteur vidéo PLUS TÔT que le cycle de bus brut (`−8` « magic » + offset
    read-access de `cycles.c`) ; NeoST échantillonnait au cycle de lecture brut de Moira → **2 cyc
    trop tard**, tombant **pile sur la frontière de cellule-mot** de la quantification
    `(X−lineStart)>>1 &~1`. Les démos spec512 à **auto-synchro** (lecture `$FF8209` puis saut dans
    un nop-slide calculé) atterrissaient alors ±4 cyc **une trame sur deux** → image STATIQUE
    clignotant à 25 Hz (~1418 px/trame, ~110 paires/diaporama). `−2` recentre la lecture dans la
    cellule. Calé sur l'oracle Hatari (`TRACE_VIDEO_COLOR`) : 1ʳᵉ écriture palette ligne 64 datée
    **cyc=80 stable** (sans correction, NeoST oscillait 76↔80). **Flicker plein-diaporama : 0** ;
    STE_Test Timing (« MFP, Glue, Video ») **Pass**, rapport série byte-identique. Vérif :
    `tools/spec512_flicker_check.sh`, oracle `tools/hatari_oracle.sh`.
  - **Étalon — 100 % PIXEL-IDENTIQUE à l'oracle Hatari** : slideshow
    `disks/etalons/spectrum_512_auto_diapo.st` (auto sous TOS 1.00) → les **4** images spec512
    (**BEE512** l'abeille, **sun** dégradé, **PLANET** sci-fi, **cougar** photo) diffent à
    **0 px** vs Hatari (zone active 320×200, `compare -metric AE`). Méthode : diff pixel par
    image figée (les 9552 écritures palette/trame matchent Hatari écriture-par-écriture, Δcyc
    constant absorbé par `kSpec512AlignCyc`). À l'ancien `−24` il restait 122/54/210/319 px
    (frontières décalées d'1 px). Gaté par le seuil → **zéro régression** (EmuTOS/jeux normaux
    byte-inchangés ; tos104us, Enchanted Land vérifiés). Outils : `--shot-every N PREFIX`,
    `--screenshot`, `NEOST_SPEC512_TRACE`, `NEOST_VC_OFF` (sweep oracle ; l'ancien
    `NEOST_ALIGN_OFF` a disparu — l'alignement est figé dans `kSpec512AlignCyc`),
    `NEOST_DISASM=addr,len` (headless).

## Bordures : phases du portage

- **Bordures overscan VISIBLES** (Phase 1 — basse rés couleur) : le Shifter rend désormais
  un buffer **416×276** (dimensions visibles Hatari : 48+320+48 px × 29+200+47 lignes,
  `conv_st.h` `NUM_VISIBLE_*`), l'écran actif 320×200 **centré** (offset 48,29), bordures =
  couleur registre 0. La **timeline d'événements est INCHANGÉE** (Machine itère sur
  `activeHeight()` ; faible risque) → IRQ/timers/diag byte-identiques, contenu actif
  byte-identique (décodage inchangé, juste recadré). Médium/mono sans bordure pour l'instant.
  **Fenêtre GUI « Atari ST Screen »** redimensionnée selon la résolution courante (bordures
  incluses), aspect pixel ST respecté (basse rés ×2/×2 → 832×552).
- **Timeline alignée sur VDE_On** (port `VIDEO_START_HBL_*`) : l'affichage actif commence
  désormais à la scanline **63** (50 Hz) / 34 (60/71 Hz) au lieu de la ligne 0 — la trame
  modélise les vraies bordures haut/bas, le HBL est émis à **chaque** scanline (313/263/501,
  comme le matériel), et `videoCounter`/le replay spec512 suivent l'offset. Prérequis du
  retrait de bordures (les manipulations 50/60 Hz se font DANS les bordures) et correction du
  décalage `dLine` spec512. **Non-régression vérifiée** : EmuTOS (fr/us/STE, 2 cœurs)
  byte-identique, histogramme IRQ inchangé (373/166/97 = Timer C/D/VBL), STE_Test Z et
  Arkanoid inchangés.
- **Retrait de bordures — MACHINE GLUE complète** (port fidèle de `Video_Update_Glue_State` +
  `Video_StartHBL` + section verticale, `video.c`, chemin STF) : rejouée **hors-ligne** en fin
  de trame sur les écritures freq/res datées (`replayGlue`/`updateGlueState`/`startHBL`) → la
  timeline live reste inchangée (zéro régression). Calcule par scanline `DisplayStartCycle/
  EndCycle/BorderMask/PixelShift` (port `SHIFTER_LINE`) et les bordures haut/bas
  (`nStartHBL`/`nEndHBL` + `V_OVERSCAN_*`). Tricks portés : LEFT_OFF, LEFT_PLUS_2, RIGHT_MINUS_2,
  RIGHT_OFF, STOP_MIDDLE, NO_DE, BLANK, NO_SYNC + retrait HAUT/BAS. Rendu fenêtré
  `renderGlueFrame()` : fenêtre d'affichage par ligne + **adresse vidéo ACCUMULÉE**
  (`Video_CalculateAddress`) + palette roulante (raster + spec512). **Validé par oracle Hatari**
  (`--trace video_border_v`) sur des programmes de test overscan faits-main
  (`tools/make_overscan_test.py`, bootsecteurs hand-assemblés) : **retrait HAUT** (bordure haute
  → contenu, « detect remove top ») et **retrait BAS** (« detect remove bottom ») reproduits au
  pixel comme Hatari, avec **zéro régression** (EmuTOS/diags/Arkanoid byte-identiques, titre
  Cuddly inchangé). Trace de debug `NEOST_BORDER_TRACE=1` pour le diff oracle.
- **Bordures GAUCHE/DROITE validées** + `DisplayPixelShift` au rendu : auto-test déterministe
  `neost-headless --glue-selftest` (`Shifter::glueSelfTest`, **19/19**) qui injecte des écritures
  freq/res à des cycles EXACTS et vérifie l'état contre les valeurs Hatari — LEFT_OFF (DE_start=4),
  RIGHT_OFF (DE_end=462), RIGHT_MINUS_2, STOP_MIDDLE, retraits haut/bas, écran normal. Test 68k
  end-to-end L/D (`tools/make_overscan_lr.py`, impulsion hi-res par ligne) : NeoST ET Hatari
  ouvrent les bordures latérales (oracle `video_border_h` : « detect remove left/right »). Le rendu
  applique `DisplayPixelShift` (décalage 4 px du retrait gauche ; no-op si 0 → écrans normaux
  — ⚠ depuis le 2026-11-18, le retrait gauche standard se rend à `shEff = 0` dans le repère d'A40 ;
  le −4 en faisait sortir toute image plein écran 4 px à gauche, cf. CASE_STUDIES)
  inchangés). Raffinements restants (WS3, med-res overscan, blank lines, pixel-perfect L/D,
  scrolling Cuddly) → cf. TODO §Bordures.
- **Compteur vidéo `$FF8205/07/09` : VDE_On LIVE (retrait bordure HAUTE)** — port du
  comportement `nStartHBL` de Hatari (`Video_Update_Glue_State`). Le compteur d'adresse
  vidéo n'avance qu'à partir de la 1ʳᵉ ligne **affichée** (VDE_On) ; une bascule 60 Hz
  pendant la **bordure haute** ouvre le haut de l'écran → VDE_On passe de 63 (50 Hz) à
  34, et `$FF8209` commence donc à monter dès la ligne 34. Suivi en **live** par
  `updateLiveStartHBL` (membre `liveStartHBL_`, lu par `videoCounter`), verrouillé pour
  la trame (la décision matérielle est latchée au passage de ligne). Corrige le **flicker
  « à mort » du menu fullscreen de The Cuddly Demo** : sa boucle d'auto-synchro sonde
  `$FF8209` pour se caler au faisceau ; sans VDE_On live le compteur ne montait qu'à la
  ligne 63 et la régulation `$1D10` (entrée de la boucle) divergeait (oscillation −5
  lignes/trame → géométrie fullscreen qui changeait chaque trame). Le menu STATIQUE est
  désormais **stable** et conforme aux briques d'Hatari (briques brunes, robot, échelles,
  fissures bleues). **Zéro régression** : un écran 50 Hz ordinaire ne fait aucune bascule
  freq → `liveStartHBL_` reste 63 (compteur inchangé) ; glue self-test 19/19, spec512
  pixel-identique, EmuTOS/TOS boot OK. Scrolling robot + scroller bordure basse → cf. TODO.
- **Machine Glue LIVE → compteur vidéo par-ligne — DÉBLOQUE ENCHANTED LAND** (Thalion
  1990, qui passait « LOADING » puis écran noir à jamais). La machine Glue STF complète
  (`startHBL` + `updateGlueState`, port `Video_Update_Glue_State`) tourne désormais
  **au fil de la trame** via un curseur incrémental (`liveGlueCatchUp` : startHBL des
  lignes atteintes + consommation chronologique des écritures freq/res — exactement la
  boucle de `replayGlue`, qui ré-écrase tout en fin de trame → live et replay donnent
  le même résultat par construction). `videoCounter()` lit alors la **fenêtre DE réelle
  de la ligne courante** (`displayStartCycle/EndCycle`) au lieu des constantes de la
  géométrie de trame — port fidèle de `Video_CalculateAddress`, qui lit
  `ShifterLines[HBL]`. Pourquoi c'est indispensable : le loader d'Enchanted Land embarque
  une **routine de calibration fullscreen** ($EE76-$EFCC) qui se cale au faisceau
  (poll `$FF8209` 0→≠0 + compensation de gigue `lsr.w d2,d2` + saut calculé dans un tapis
  de NOPs), puis émet une **impulsion 60→50 Hz dos à dos** ($820A=0 puis =2, 8 cyc d'écart)
  en balayant la position cycle par cycle, et **mesure sur `$FF8209`** si l'impulsion a
  raccourci la ligne (-2 octets : comparateur HDE_Off 60 Hz = cycle 372 < 376) — deux
  lectures consécutives + un test « compteur figé / fini à `…9E` au lieu de `…A0` ».
  Sans l'effet live, la calibration scanne à l'infini → noir. Avec : logo Thalion +
  pluie **conformes à l'oracle Hatari** (trames 1300-9000), puis **JEU JOUABLE** après
  une touche (écran de gameplay complet, 2 cœurs Musashi ET Moira). Trame sans écriture
  freq/res → chemin historique strictement inchangé. **Zéro régression** : glue
  self-test 19/19, étalons `run_etalons` TOUS OK (boot STE, spec512 diapo, overscan top),
  overscan L/D (`make_overscan_lr`) ouvre toujours les bordures, menu Cuddly stable.

## Lignes masquées avant le 2026-12-26

- **VBlank couleur** et **Lignes masquées sans écriture palette** (2026-10-18) : les deux puces sont en vigueur dans
  [IMPLEMENTED § Bordures et GLUE](../IMPLEMENTED.md#bordures-et-glue). Avant le 2026-12-26, le masquage se faisait à la
  palette 0, et la seconde puce finissait par : « La couleur physique du blanking reste à mesurer (palette 0 comme
  Hatari). »
