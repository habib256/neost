# Ce qui est implémenté — par sous-système

(c) 2026 VERHILLE Arnaud. **L'inventaire de ce que NeoST sait faire**, puce par puce, avec
les pièges refermés en chemin et les références Hatari correspondantes. C'est ici qu'on
vient répondre à « NeoST gère-t-il X ? » : repérer la section par `grep -n '^#'`, y lire l'état,
puis suivre le lien vers le document du sous-système pour le modèle, ses sources et ses bancs.

Pour *quand* une chose est arrivée → [`../CHANGELOG.md`](../CHANGELOG.md).
Pour ce qui reste → [`../TODO.md`](../TODO.md).

**Une section par puce ou par sous-système**, dans l'ordre du fichier : Cœur & boot · Types de machine & mémoire ·
TT030 · Falcon030 (VIDEL, DSP, Crossbar, IDE, SCSI, CD-ROM) · Vidéo (Shifter) · Interruptions (MFP 68901) ·
Clavier, souris, joystick (ACIA 6850 / IKBD HD6301) · Disquette (FDC WD1772 + DMA) · Disque dur GEMDOS (émulation
HD façon Hatari) · Audio · Bus, bus error & cartouches de diagnostic · Blitter · Mega ST / Mega STE — RTC, SCU, cache,
SCC · FPU MC68881 · Ports, cartouches et clés · Réseau — extensions NeoST (INACTIVES par défaut) · Frontend & outillage ·
Logiciels et ROM validés de bout en bout. Chaque section est rangée par sujet sous ses sous-titres `###` ;
une nouveauté s'ajoute **à la fin du sous-titre de son sujet**, date entre parenthèses après le titre —
jamais dans un bloc « compléments » en tête.

## Cœur & boot

### Cœur Moira

- **Moira, seul cœur 68000, cycle-exact** : vendorisé dans `extern/moira` et requis par CMake. `--cpu`, `cpu=` et
  WASM `?cpu=` n'acceptent que `moira` ; une ancienne valeur `musashi` ou `uae` avertit puis bascule
  (`Cpu68k::parseCore`). Le `Tracer` et `NEOST_DISASM=addr,len` (headless) désassemblent par `moira::disassemble`
  (`Syntax::MUSASHI`, format de trace inchangé). [Le CPU (Moira, cycle-exact)](../DEV.md#le-cpu-moira-cycle-exact) ;
  retrait de Musashi : [texte d'origine](archive/IMPLEMENTED_RECITS_COEUR_VIDEO.md#retrait-de-musashi-et-sélecteur-de-cœur).
- `Bus` (memory map ST) + wrapper `Cpu68k` (Moira) + `Shifter` (vidéo).
- Lib `neost_core` sans dépendance GUI ; frontends `neost` (fenêtré), `neost-headless`,
  `neost-web` (WebAssembly), le cœur libretro `neost_libretro` et l'APK Android — plus `neost_net` pour les
  backends réseau.
- Boot 68000 : overlay ROM en `$0-$7` (SSP/PC), refermé après reset. TOS auto-détecté
  (192 Ko → `$FC0000`, sinon `$E00000`).
- **68000 confronté à un STE réel** (2026-12-28) : tables de Dio rejouées par `tests/dio_ste_logic.cpp`, 957 durées et phases,
  1 719 erreurs d'adresse et de bus (PC, IR et code), dont 1 658 durées concordantes ([A], [résultats](ATARI_FORUM_MESURES.md#résultats-de-neost-sur-les-tables-de-dio)). Corrigés : durée de
  l'erreur d'adresse, PC empilé par TAS, délai de l'erreur de bus.
- **Erreur d'adresse 68000 émulée** (`MOIRA_EMULATE_ADDRESS_ERROR = true`, appliqué
  comme PRECISE_TIMING sur la copie générée de MoiraConfig.h) : un accès word/long
  à adresse IMPAIRE déclenche l'exception 3, comme Hatari (`exception3_*`). Des
  cracks s'en servent délibérément — le cracktro TDA de **Rick Dangerous** installe
  son handler et provoque des accès impairs : sans l'exception, Moira « réussissait »
  l'accès et le PC partait à $0 (écran de points rouges) ; désormais cracktro →
  trainer (y/n) → **écran-titre du jeu**. Étalons et jeux déjà validés inchangés.
- **Moira en mode cycle-exact** (`MOIRA_PRECISE_TIMING=true`, posée comme `MOIRA_EMULATE_ADDRESS_ERROR` par
  `CMakeLists.txt`) : l'IPL est
  échantillonné à la frontière de cycle exacte (sync avant chaque accès) au lieu de
  fin d'instruction. Corrige les **labels d'icônes EmuTOS 192** (« DISK A »/« DISQUE A »/
  « TRASH ») qui ne se traçaient pas sous Moira : une IRQ Timer C prise au mauvais cycle
  (`$FD7B22`) détournait le flux du blit texte VDI avant le redessin des labels. Bureau,
  diag ST et STX (Stunt Car Racer) inchangés.
- **Reconfiguration à chaud** : modèle / RAM / cœur / ROM changeables depuis le menu
  sans relancer (`Machine::reconfigure`, hard reset avec les nouveaux paramètres).
- **CPU** (2026-10-20) : DIVU/DIVS font leurs cycles internes avant le préfetch (68000), comme Hatari
  CE ; sonde temporelle `cpu_div_ram` exacte au cycle.
- **CPU** (2026-10-20) : ANDI/ORI/EORI #,SR/#,CCR et MOVE to CCR rechargent les deux mots de préfetch
  après l'écriture de SR/CCR (microcode). Une bus error levée hors instruction (accès
  hôte) abandonne l'accès sans exception.
- **68000** (2026-11-03) : ordre des accès et durée de STOP alignés sur fx68k, Hatari et le microcode (MOVEM.L, ADD/SUB.L,
  ADDX/SUBX.L, DBcc, JSR, trame de groupe 0, reset). Tableau → `docs/FX68K_BENCH.md`.

### Ordonnanceur et quantum

- **Ordonnanceur d'événements daté et quantum « sous la ligne »** (`Scheduler`, idée `cycInt.c`, port du modèle
  Hatari `cycInt`) : la trame est pilotée par les échéances (vidéo, timers MFP, FDC, son DMA…) à horloge continue ;
  horloge live `Scheduler::liveNow` (≙ `Cycles_GetClockCounterImmediate`) et préemption du timeslice
  `Cpu68k::endTimeslice`. [Modèle d'horloge](../DEV.md#modèle-dhorloge-machinerunframe). Latence d'IRQ timer ramenée de
  **~47 000 cyc** (un timer court armé juste avant un `STOP` était sauté par l'optimisation STOP) à **~130 cyc**
  (1 instr) ; métrique exposée par le headless (`timer IRQ retard max` / `préemptions`).
- **Dispatch d'événements en bloc, modèle unique** : le CPU est borné à l'événement suivant et le dispatch se fait à
  la frontière (`runTo`). Le modèle « sync-driven » (dispatch en cours d'instruction depuis `Moira::sync()`, do_cycles
  WinUAE) deadlockait Enchanted Land (boucle beam-sync `$EE78` jamais servie) et a été supprimé le 2026-08-28 :
  `NEOST_SYNC_DISPATCH` n'existe plus. [Verrous du cœur : verdicts](HATARI_DIVERGENCES.md#verrous-du-cœur--verdicts)
- **Convergence de cycle Moira↔WinUAE et beam-sync** (défaut ON depuis le 2026-06-17, refonte du 2026-07-02) :
  - `NEOST_RAM_SLOT` (créneau bus de 4 cycles sur la RAM CHIP16, port `wait_cpu_cycle`) et `NEOST_IACK` (E-clock à
    l'IACK) sont actifs ensemble par défaut (`=0` pour désactiver) : séparément, aucun des deux ne fait tomber la
    dérive du faisceau face à Hatari (+78/ligne). Avec le réordonnancement de DIV (`SYNC(idle)` avant le préfetch,
    rétabli le 2026-10-20, sonde `cpu_div_ram`) : **14/14 boucles d'instructions = WinUAE** au différentiel
    (`tools/make_cycle_bench.py`, `tools/trace_diff.py --periods`, colonne `NEOST_TRACE_CYC` du `Tracer`).
  - IACK daté au point réel (hooks `iackSyncBefore/After`, `MoiraExceptions_cpp.h` vendorisé, `NEOST_IACK_AT`
    défaut ON) ; `chipWait8` aligne le début de l'accès (fin d'accès ≡ 0 mod 4, comme Hatari).
  - IRQ HBL à la frontière de ligne (512 à 50 Hz, `HBL_VIDEO_CYCLE_OFFSET=0`) ; commit paresseux du compteur vidéo en
    tête de `renderLine` (≙ `Video_EndHBL`) ; `Video_RestartVideoCounter` porté (ligne 310/260, cycle 56, événement
    `VC_RESTART`) : la base est relue après le handler VBL du jeu. Porté le 2026-07-02 : événement
    `Scheduler::VC_RESTART` (callback et planification dans `src/core/Machine.cpp`). Le couplage à la géométrie par
    ligne (V3) pour les bascules 50/60 Hz en cours de trame est levé depuis la clôture de V3 (2026-09-01, attribution
    à la grille réelle par défaut). Étalon : ULM Dark Side of the Spoon.
  - Saut STOP : `quantumStartBus_/Clock_` sont rebasés après le saut (l'horloge de l'ordonnanceur prenait 4 à 26
    cycles d'avance sur celle du CPU jusqu'au STOP suivant). Le taux de lock du moteur fullscreen d'Enchanted Land
    passe de 46,9 % à **100,0 %** (12402/12402 écritures freq à la position d'Hatari).
  - `NEOST_RAISE_COMMIT` défaut 3 (HBL + VBL) ; `NEOST_MFP_EXACT` défaut 3 (anti-datation du tic Timer B event-count,
    ≙ `MFP_TimerB_EventCount` avec `Delayed_Cycles`, et prise à la frontière courante quand le délai est écoulé,
    ≙ `MFP_ProcessIRQ`) ; `NEOST_IPLFETCH` reste opt-in.
  - Diagnostics : `NEOST_FRAME_DIAG`, `NEOST_BUS_DIAG=<page-pc>`, champ `into=` de `NEOST_VC_TRACE`.
  - Validé : poll-bench 180/180 à l'octet contre Hatari (2 variantes, banc `tools/make_respulse_test.py` contre
    l'oracle `--trace video_res`), loader et bordure haute d'Enchanted Land, Lethal Xcess titre 0,00 % de churn
    (~1,5 % avant), `overscan_top` re-baseliné (l'ancienne référence était fausse de 24 px, vérifié au pixel contre
    Hatari).
  - Datations en vigueur : [Spectrum 512 et palette](#spectrum-512-et-palette). Journal du chantier :
    [convergence Moira↔WinUAE](MOIRA_WINUAE_CONVERGENCE.md) ; [texte d'origine](archive/IMPLEMENTED_RECITS_COEUR_VIDEO.md#dispatch-en-bloc-et-convergence-moira-winuae).
- **Attente STOP sur la grille du 68000** (2026-11-12) : le saut d'horloge garde la grille de 2 cycles ;
  une échéance impaire est servie au cycle pair suivant (`NEOST_STOP_PHASE`, garde
  `run_closure_intro_guard.py`). Corrige les trames isolées du grand logo de Closure.
- **Réveil STOP avec HBL préarmée** (2026-11-15) : le dispatch HBL committe le niveau d’interruption d’un CPU arrêté même si
  la broche a déjà été levée par le préarmement. Il ne réarme pas une IRQ déjà acquittée ([F] règle tirée du cas shforstv,
  sans pièce matérielle citée ; à trancher par le réveil d'un STOP relevé sur le banc fx68k + GSTMCU de
  [STCPU_BENCH.md](STCPU_BENCH.md), `tools/run_stcpu_bench.py`). Dix assertions gardent
  l’indépendance à un événement sans effet avant HBL ; le banc CPU + GSTMCU garde ses verdicts à 50 et 60 Hz. Cas corrigé :
  shforstv STE, retrait gauche raté puis forêt noire. Voir
  [shforstv STE : réveil STOP après une HBL préarmée (2026-11-15)](CASE_STUDIES.md#shforstv-ste--réveil-stop-après-une-hbl-préarmée-2026-11-15)

### Attentes de bus

- **Wait states d'accès aux périphériques 8 bits** (PSG / MFP / ACIA) — port fidèle de
  Hatari (`psg.c`, `mfp.c`, `acia.c`). Sur le vrai 68000 chaque accès à une de ces puces
  « lentes » coûte des cycles de bus supplémentaires ; le `Bus` les injecte AVANT de router
  vers la puce, via le même mécanisme que l'alignement shifter (`Cpu68k::add{Psg,Mfp,Acia}-
  WaitCycles` → `addBusWaitCycles` → l'horloge Moira avance) :
  - **YM2149 PSG** : **4 cyc** au PREMIER accès de l'instruction (port `PSG_WaitState` ; la
    détection « 1er accès » réutilise `instrStartClock_` figé avant chaque `execute()`, comme
    le test `PrevClock != CyclesGlobalClockCounter` de Hatari). Le surcoût movem `+4/4ᵉ accès`
    est omis (aucun logiciel réel n'accède au PSG via movem). [D] Hatari psg.c:470-500 @ 36a8acf0, qui dit ses durées
    relevées sur STF. Écart avec le code : sur 68000, `Cpu68k::addPsgWaitCycles` compte aujourd'hui un cycle par accès,
    puis le réalignement du créneau de la RAM ([B] ST-4081, ST4081S.PDF sha256 935c4dd9, f. 8 : /DTACK du YM passe par deux bascules à 8 MHz, P8015 et P8016) ; les quatre cycles par
    instruction et le surcoût de `movem` ne valent plus que pour le TT ([F], à trancher par une suite de
    `move.b` vers `$FF8800` chronométrée au Timer A).
  - **MFP 68901** : **4 cyc** à CHAQUE accès registre (lecture ou écriture ; `M68000_WaitState(4)`, [D] Hatari
    mfp.c:2149 @ 36a8acf0 pour la lecture de GPIP, un appel par registre). Écart avec le code : `Cpu68k::addMfpWaitCycles` compte trois cycles pour un accès parti sur un
    front de CLK4 et quatre sinon ([A] Dio, STFM, analyseur logique, Atari-Forum p=255994 :
    [relevé](ATARI_FORUM_MESURES.md#attente-du-mfp-sur-stfm) ; [F] départ décalé, STE et Mega STE non relevés, à trancher par la même capture
    sur un accès depuis la ROM).
  - **ACIA 6850** (clavier + MIDI) : **6 cyc** par accès ([D] Hatari acia.c:540-562 @ 36a8acf0, « measured for an 8 MHz
    68000 ») **+ synchro E-Clock** (0,8 MHz = CPU/10 ;
    `10 − clock%10`, motif `[0 8 6 4 2]`, port `M68000_WaitEClock`) à chaque accès sur 68000 à 8 MHz ([B] M68000UM Rev. 8, annexe B),
    en horloges du processeur sur Mega STE (E = 1,6 MHz à 16 MHz). TT : E libre à 1 MHz ; Falcon : CPUCLKB/8, 2 MHz
    (2026-12-27, `Cpu68k::addAciaWaitCycles`).
    Sur STE (2026-11-11) et Mega STE (2026-12-28), un octet impair `$FFFC01-07` est un cycle de la puce (écriture sur le
    registre pair, lecture `$FF`) et l'attente vaut pour toute la zone `$FFFC00-$FFFDFF` ([D] GST MCU).
  Non-régression vérifiée : boot EmuTOS/TOS propre, **glue self-test 19/19** (géométrie bordures
  inchangée), **Spec512 stable** (diaporama : mêmes paires de flicker, mêmes magnitudes —
  une transition de diapo décalée d'1 trame, effet attendu du temps CPU réel passé à scruter
  MFP/PSG). NB : le timing absolu CPU↔vidéo se décale légèrement (le boot et les setups passent
  désormais le coût réel des accès périphériques), ce qui a demandé de **re-calibrer** la disquette
  de démo overscan gauche/droite `make_overscan_lr.py` (PAD1 20→12, rendu L+D plein PLUS propre
  qu'avant).

### Format des états sauvegardés

- **Format des états** : version courante dans `kStateVersion` (`src/core/Machine.cpp`, dont le commentaire porte
  l'histoire par version) ; les formats antérieurs sont refusés explicitement. Durcissements du 2026-10-20 :
  géométrie Shifter liée à `frameMode_`, cache DTA GEMDOS vide refusé quand un lecteur est monté. Reprise, retour
  arrière et états autonomes : [États sauvegardés](#états-sauvegardés) ;
  [généalogie des formats v21 à v51](archive/IMPLEMENTED_RECITS_COEUR_VIDEO.md#généalogie-des-formats-détat-v21-à-v51).

## Types de machine & mémoire

- **Zone RAM « void » : on relit le dernier mot du bus de données** (port Hatari
  `VoidMem_bget/wget` → `regs.db`). Une lecture dans une banque absente / au-delà
  de la config MMU (< `$400000`) renvoyait 0 ; rien ne pilote le bus sur le vrai
  matériel → il garde sa dernière valeur ([A] rapporté, sans relevé publié : Hatari cpu/memory.c:904-908 @ 36a8acf0,
  « tested on real STF » ; [F] sur STE, le mot lu par le Shifter pourrait aussi compter, à trancher par la lecture
  d'une banque vide sur un STE). `Bus::cpuDb` est latché par les
  overrides mémoire de NeostMoira (mot = valeur, octet = dupliqué sur les deux
  voies, comme UAE `cpu_prefetch.h`) ; un accès mot void relit exactement
  `cpuDb` (octet fort à l'adresse paire), un accès octet l'octet faible
  (`VoidMem_bget`). Les fetches vidéo/blitter/DMA ne polluent PAS le latch
  (registre du CPU, pas du bus). Validé : sondage RAM EmuTOS intact
  (`phystop` exact pour 256k/512k/1m/2m/4m) et boots 60/50 Hz byte-identiques.
- **Profils** ST / Mega ST / STE / Mega STE / [TT030](#tt030) /
  [Falcon030](#falcon030-videl-dsp-crossbar-ide-scsi-cd-rom) (`MachineType`), choisis avant le boot
  (menu GUI, WASM `?machine=`, `--machine`). Matériel optionnel **gaté au modèle** :
  son DMA `$FF8900` et joypad `$FF9200` STE+, RTC Mega+, etc.
- **ST-RAM 256 Ko → 4 Mo** sur ST, Mega ST, STE et Mega STE (TT et Falcon : leurs sections), configurable (`--mem`, `neost.cfg`, menu, WASM `?mem=`) :
  256k, 512k, 1m, 2m, **2176k** (2 Mo + 128 Ko), **2560k** (alias `2.5m`, 2 Mo + 512 Ko,
  2026-10-20), 4m ; `$FF8001` posé en cohérence (`memConfigForBytes`, $08/$09 pour les
  banques mixtes comme Hatari) et deux banques découpées par `ramBanks`. EmuTOS détecte la
  `phystop` exacte par sondage. phystop des banques mixtes = Hatari : ST/Mega ST sous TOS
  1.02/1.04/EmuTOS 192 → $220000/$280000 ; STE/Mega STE sous TOS 2.06 → $400000 (banque 1
  calquée sur la banque 0 : config non reconnue sans SIMMFIX, comme le rapportent les
  témoignages STE) ; EmuTOS 256 → taille exacte.
- **Bascule machine selon la version TOS** (`Machine::adjustMachineForTos`, port Hatari
  `TOS_CheckSysConfig`) : un TOS **≤ 1.04** (TOS 1.0x ; EmuTOS 192 Ko se présente en
  « Atari ST » 1.4) ne gère ni STE ni Mega STE → bascule en **mode ST** avec avertissement,
  avant la construction. Le Mega ST (TOS 1.0x natif) est conservé. Évite l'écran noir
  d'etos192 sur MegaSTE (SCU non programmé). Pour le STE/Mega STE : EmuTOS 256 Ko ou TOS 1.62/2.06.
- **Machines, chasses du 2026-11-12** : adresse de la ROM lue dans son en-tête ; TOS TT/Falcon refusés ; `.STC`.
  Récit : [archive du CHANGELOG 0.6](archive/CHANGELOG_0.6.md), « Deux chasses aux bugs, neuf lots de correction ».

## TT030

### TT030 : machine, vidéo, bus et systèmes

- **TT030** (2026-11-28). Six résolutions, moniteurs VGA et ECL, palette en cours de ligne et compteur vidéo. Le 68030, son ATC, ses caches et le 68882 se restaurent avec la machine. TOS 3.06 UK et DE et le rejeu des interruptions invitées sont exercés par le palier complet. [Configuration et validations](TT_BRINGUP.md)
- **Horloge unique du TT** (2026-12-04) : 32,215905 MHz quelle que soit la région du TOS ([B] schéma C301762-001 f. 2) ; cadences de ligne et de trame : [TT-high (ECL), duochrome, fréquences de balayage et quartz](TT_BRINGUP.md#tt-high-ecl-duochrome-fréquences-de-balayage-et-quartz).
- **TAI du MFP-ST sur TT** (2026-12-04) : derrière le 74LS164 U309 (montée au 8ᵉ front de CLK2, descente immédiate, [B] schéma C301762-001 f. 3).
- **TT-RAM** : de 4 à 1024 Mio par pas de 4 au headless, dans `neost.cfg`, la page Memory du GUI et libretro (cartes tierces, [D] Hatari ; grammaire commune `parseTtRamMiB`, 2026-12-05), et depuis le même jour dans le menu Android (`tt_fast_ram=` de `machine.cfg`) et la page web (`?ttram=`, plafonnée à 256 Mio par le tas wasm de 2 Gio, [F]).
- **TT-medium et TT-low** (2026-11-28). Le profil TT affiche les modes couleur natifs 640 × 480 à quatre plans et 320 × 480 à huit plans. TOS 3.06 UK atteint le bureau GEM dans chacun des deux modes. [Recette et comparaisons](TT_BRINGUP.md)
- **CIIN du 68030 sur TT** (2026-12-04). E/S, cartouche et VME jamais servis par le cache de données. [Preuves](TT_BRINGUP.md#son-dma-et-cache-des-es)
- **Cycles de bus du 68030 sur TT** (2026-12-04). La ST-RAM attend son créneau de 250 ns ([B] manuels TT), 500 ns par accès en suite, et sert la seconde moitié de ses 64 bits depuis les verrous du MCU ; ROM en 14 horloges, TT-RAM en 8 (2026-12-26, [F] ajustés sur GEMBench 6) ; E/S en 4 ([F]). [Modèle](TT_BRINGUP.md#cycles-de-bus-du-68030)
- **Systèmes réels sur TT et Falcon** (2026-12-04). HDDRIVER 13.02 démo monte C: (TT SCSI, Falcon SCSI et IDE) ; FreeMiNT 1.19 avec protection mémoire jusqu'à XaAES ; NetBSD 11.1/atari jusqu'au shell de l'installeur sur TT, jusqu'au root device sur Falcon. Fautes de prefetch du 68030 sur la cible d'un RTE, RTR, RTS, RTD, JMP, JSR, BRA, BSR, Bcc, DBcc ou d'un gestionnaire d'exception prises après l'instruction ([C] NetBSD ; JSR, BSR, RTD et gestionnaires depuis le 2026-12-05), adresse de l'étage B toujours posée dans la trame $B, FC pour le mot en PC + 2 ([B] MC68030 UM § 8.2). Désassembleur et `--trace` à l'adresse logique (PMMU), `--regs030`. [Résultats](TT_BRINGUP.md#systèmes-et-pilotes-réels)
- **MC68881 sur demande** (2026-12-04). `--fpu 68881` sur TT et Falcon ; MC68882 par défaut. Cadre FSAVE de 24 ou 56 octets. [Source](TT_BRINGUP.md#coprocesseur)
- **Frontends du TT** (2026-12-04). NVRAM dans libretro, lecteur DD ou HD dans l'interface, `neost.cfg` et libretro. [Détail](TT_BRINGUP.md#lecteur-de-disquette-dd-ou-hd)

### TT030 : périphériques (MFP, SCC, SCSI, son, ports série)

- **Périphériques TT** (2026-11-28). Deux MFP, SCC, SCU, calendrier MC146818A et NVRAM sur pile. Le NCR5380 amorce une image SCSI AHDI et transfère des secteurs en TT-RAM. Le SCC échange des trames SDLC entre deux invités ; sa voie B prend /RTxCB sur la sortie du Timer C du MFP-TT et /TRxCB sur BCLK ([B] schéma C301762-001 f. 9, 2026-12-05). Le contrôleur AJAX lit les disquettes HD et le profil historique accepte les disquettes DD. Depuis le 2026-12-26, le 5380 suit son Design Manual ([B] NCR, mars 1986) : perte de BSY verrouillée au niveau, arbitrage qui attend le bus libre, parité impaire des données, PHASE MATCH permanent. Le MC146818A gère les trois diviseurs, les 16 réglages périodiques et l’annulation du transfert par SET (2026-12-29). [Preuves et bancs](TT_BRINGUP.md)
- **Son DMA du TT** (2026-12-04). Cadencé par le quartz maître : 50 337 Hz et ses divisions par 2, 4 et 8. [Preuves](TT_BRINGUP.md#son-dma-et-cache-des-es)
- **Haut-parleur interne du TT** (2026-12-04). Sortie mono choisissable (`--tt-output speaker`, libretro, page Sound du GUI et clé `tt_output=`), coupée quand PA6 du PSG vaut 1 (XSPKON actif bas, [B] schéma C301762-001 f. 3 et 8, [C] TOS 3.06 le laisse à 0 ; polarité corrigée le 2026-12-05). [Source](TT_BRINGUP.md#son-dma-et-cache-des-es)
- **DMAC SCSI du TT** (2026-12-04). b et z effacés à la lecture, DMA coupé sur erreur de bus et en fin de compte. [Banc](TT_BRINGUP.md#registre-de-contrôle-du-dmac-et-cibles-multiples)
- **Ring Indicator du TT** (2026-12-04). GPIP3 du second MFP, actif bas, par `Machine::setModem2RingIndicator`. [Source](TT_BRINGUP.md#ports-série-serial-1-serial-2-et-modem-2)
- **Cible SCSI-2 du TT** (2026-12-04). START STOP UNIT, VERIFY(10), MODE SENSE 03h et 3Fh, MESSAGE REJECT des messages étendus. [Détail](TT_BRINGUP.md#commandes-et-messages-de-la-cible)
- **Sept cibles SCSI** (2026-12-04). Headless, `neost.cfg`, interface et libretro (liste `.m3u`). [Détail](TT_BRINGUP.md#registre-de-contrôle-du-dmac-et-cibles-multiples)
- **Ports série du TT** (2026-12-04). Captures de Serial 1 et Serial 2, modem Hayes sur Serial 1 ou sur Modem 2 (DCD, DTR, appel entrant sur RI). [Banc](TT_BRINGUP.md#ports-série-serial-1-serial-2-et-modem-2)

## Falcon030 (VIDEL, DSP, Crossbar, IDE, SCSI, CD-ROM)

### Falcon030 : machine, 68030 et variantes de processeur

- **Falcon030** (2026-11-28). Profil 68030, ST-RAM de 1, 4 ou 14 Mio, straps et contrôle de bus. Quatre balayages de lectures MMIO confrontés aux relevés matériels. NVRAM conservée dans la configuration de bureau, RTC et VIDEL. GPIP2 = IRQ de l'ACIA MIDI, blitter à 16 MHz selon le bit 2 de `$FF8007` (2026-12-04, [B]). TOS 4.02 et 4.04 atteignent le bureau GEM sans disque et réagissent à la souris. [Configuration et relevés](FALCON_BRINGUP.md)
- **Cycles de bus du 68030 du Falcon** (2026-12-04 au 2026-12-28) : port de 16 bits, ST-RAM, ROM et E/S comptées en horloges, tableaux du 68030 dans Moira (`Moira::moveCache030`), durées du 68881/68882 (`src/io/FpuTiming.hpp`), partage de la ST-RAM selon la loi relevée au Saleae sur un Falcon (`src/core/FalconRam.hpp`), recouvrement de deux instructions en cache après une écriture (`src/core/Overlap030.hpp`). Juges du fer : GEMBench 6 (`tools/run_gembench.py`), CoreMark (`tools/run_coremark.py`), NemBench (`disks/etalons/nembench/`), boucle de calibrage d'Entracte forgée dans `tools/run_bus030_bench.py`. [Modèle, durées, grades et banc](FALCON_BRINGUP.md#cycles-de-bus-du-68030)
- **Falcon de série, port DSP 16 bits** (2026-12-11). DSPBench 3.0b atteint 2,337 Mo/s en émission depuis la ST-RAM et 2,748 Mo/s en réception. Depuis le 30 décembre, 2,278 et 2,735 Mo/s : le recalage du 29 perdait un mot dans Warum. Le banc d’intégrité vérifie chaque mot reçu. [État livré](FALCON_BRINGUP.md#port-hôte-vu-du-68030) ; [mesures datées](archive/PERFORMANCE_PORT_DSP_2026-12.md#flux-séquentiel-de-mots-vers-le-dsp)
- **DFB1 pour Falcon030** (2026-12-11). Profil 68030 à 50 MHz, SDRAM locale de 64 ou 128 Mio, port DSP de 8 bits et bus carte mère séparé. Sélection dans le menu des modèles ou par `--falcon-cpu dfb1`. EmuTOS 512 Kio détecte la mémoire de la carte. [Configuration et limites](FALCON_BRINGUP.md#falcon030-avec-dfb1-à-50-mhz)
- **Falcon030 + 68040 générique** (2026-12-05) : `--falcon-cpu 68040|68lc040`, `--falcon-cpu-mhz 16|32`, `falcon_cpu=` et `falcon_cpu_mhz=` de `neost.cfg` (GUI sans contrôle). Processeur nu, **pas une carte réelle** (ni Afterburner040 ni CT60) : 68040 de Moira (non cycle-exact), DSACK 32 bits et découpe vers le bus de 16 bits ([B] M68040UM § 7.2, durées [F]), espace de 32 bits avec RAM rapide en `$01000000` (`--tt-ram`) et image `$FFxxxxxx`, access error format `$7` reprise par relance, MMU 040, FPU intégrée (FSIN au vecteur 11), caches absents (cohérence parfaite, [F]), état v88. EmuTOS 512k démarre jusqu'au bureau (`_CPU` 40, `_FPU` `$00080000`, RAM rapide dans `ramtop` et `Mxalloc`, même jarre qu'Hatari `--cpulevel 4`) ; TOS 4.04 s'arrête sur son premier `PMOVE`. Juge : `tools/run_falcon040.py`. [Guide et limites](FALCON_BRINGUP.md#falcon-à-68040-générique)

### Falcon030 : VIDEL

- **Falcon030, VIDEL** (2026-12-04, `core/Videl.cpp`) :
  - En ST haute sur moniteur monochrome, première demande mémoire 104 horloges de 16 MHz avant DE ([A] [mesure sur 28 603 lignes](BUS_FALCON_MESURES.md#dates-de-vreq-par-rapport-à-ras0-et-à-de), 2026-12-28).
  - Puce par instance (`core/Videl.cpp`) sur toute la plage `$FF8200-$FF82FF` et la palette `$FF9800` : base et compteur vidéo lisible et inscriptible, `$FF820A`, LOF, LWD, palette ST 12 bits (octet répliqué, [B] MC68030 UM table 7-5), `$FF8260` qui recharge LWD et VMD, défilement fin `$FF8264/65`, SPSHIFT, HHT…HEE, VFT…VSS, VCO, VMD, HHC et VFC suivant le faisceau.
  - Image en 1, 2, 4, 8 plans, 16 bits RGB565 et overlay ; moniteurs VGA, RGB, TV et mono ; cycles par ligne, lignes par trame, HBL, Timer B (DE) et VBL tirés des registres et de l'horloge (25,175 MHz ou quartz du bus) ; balayage ligne à ligne, palette rejouée au pixel pendant le DE, registres latchés au début de chaque ligne.
  - VBL à VSS, base prise à la première rafale de la trame (2026-12-30) ; VSS ne donne que la VBL et HSS n'a pas d'effet [F].
  - Faits (liste reprise du TODO) : la puce, sa cadence, ses bordures peintes au pixel daté (haute et basse comprises), le moniteur mono, la banque, l'overlay, la synchro externe et la grille ligne à ligne (HHT, HDB, HBE, HBB, LWD, horloge et largeur de pixel pris au début de chaque ligne, registres verticaux comparés au compteur à chaque ligne) ([guide](FALCON_BRINGUP.md#videl), `run_falcon_video.py`).
  - [Registres, retards, bordures, sources et grades](FALCON_BRINGUP.md#videl)
  - Selftest par table sur les modes de TOS 4.04 (`tests/videl_logic.cpp`) ; banc `tools/run_falcon_video.py` (modes posés par Setscreen, image comparée à la vérité terrain) ; [écarts avec Hatari](HATARI_DIVERGENCES.md).

### Falcon030 : états sauvegardés et frontends

- **Falcon030, sauvegardes d'état** (2026-12-04) :
  - Sauvegarde, reprise, retour arrière et états autonomes libretro du Falcon ; formats ST, STE, Mega STE et TT inchangés.
  - En-tête : moniteur, coprocesseur, identité des disques IDE et SCSI ; un écart est refusé avant toute restauration.
  - Sections `falcon-dsp`, `falcon-bus` ($FF8007, DS1287, VIDEL avec sa trame verrouillée et son image), `crossbar`, `falcon-ide`, `falcon-scsi` ; toutes les sources du Scheduler (DSP, XBAR, IDE, SCSI_F).
  - Lignes GPIP5/7 re-dérivées au chargement, sans front (GPIP3, port DSP vide, reste à 1) ; calques IDE dans les états autonomes ; retour arrière refusé avec un disque IDE ou SCSI monté.
  - Juges : `tools/run_falcon_state.py` (empreintes après reprise identiques à l'exécution continue ; reprises au pas près dans une commande IDE, un DMA SCSI, un DMA son, le DSP en exécution), `--state-test-steps` et `--state-test-when` du headless, `neost-fuzz-state` (étage Falcon), selftest.
  - [Détail](FALCON_BRINGUP.md#sauvegardes-détat)
- **Falcon030, interfaces** (2026-12-04) : GUI (coprocesseur et modèle, moniteur, IDE maître et esclave, SCSI, clés `falcon_monitor=`, `fpu_model=`, `ide=`, `ide2=` relues par `--from-cfg`) ; cœur libretro (machine Falcon030, moniteur, coprocesseur, sortie écoutée, NVRAM en SAVE_RAM, disque dur sur le 5380, `.ide` au port IDE, disques multiples par liste `.m3u`). [Détail](FALCON_BRINGUP.md#options-et-réglages-par-frontend-headless-gui-libretro-android-web)

### Falcon030 : IDE, DS1287 et NVRAM

- **Falcon030, port IDE et horloge** (2026-12-04) :
  - IDE `$F00000-$F0003F` : maître et esclave ATA sur images brutes (`--ide`, `--ide2`), d'après le brouillon ATA-1 X3T10/791D rév. 4c [B]. IDENTIFY, READ/WRITE SECTORS et MULTIPLE, SET MULTIPLE, VERIFY, SEEK, RECALIBRATE, INITIALIZE, DIAGNOSTIC, READ/WRITE BUFFER, [veille temporisée et SLEEP](FALCON_BRINGUP.md#veille-du-disque-ide), SET FEATURES ; SRST, nIEN ; esclave absent selon la méthode 1 d'ATA-2/3.
  - Câblage [B] du schéma rév. A : registre sur A4-A2, CS1 sur A5, registres 8 bits aux adresses impaires, données en cycles 16 bits sans croisement (le support est retourné par paires vu du 68030), INTRQ en ET avec le FDC sur GPIP5, RESET- tenu par IOA7 du PSG.
  - TOS 4.04 amorce le secteur racine du maître ; EmuTOS 512k monte C: et lance son dossier AUTO (`tools/run_falcon_ide.py`).
  - DS1287 : registre C (PF, AF, UF, IRQF) par scrutation, alarmes avec code indifférent, DSE au premier dimanche d'avril [B] DS12887 ; copie interne et copie utilisateur (SET fige la seconde, le décompte continue, l'heure écrite sous SET passe au retour de SET), première mise à jour 500 ms après DV = 010 [B] DS12887 p. 7-8 ; IRQ non câblée et RESET à la mise sous tension seulement [B] schéma feuille 2.
  - Images IDE au format du 68030 reconnues à leur table AHDI, mots retournés à l'accès ; ordre imposable (`--ide-order`, page Hard disks du GUI et clés `ide_order=`/`ide2_order=`, option libretro `neost_ide_order`) ; partitions IDE comptées pour le GEMDOS hôte. NVRAM de mise sous tension à `$0082` (ST basse : le mode de TOS 4.04 après un reset de NVRAM, [C]) ; bureau de `--auto` en ST basse comme celui du TOS sans `NEWDESK.INF` ; seconde du DS1287 sur l'horloge exacte du bus.
  - Sortie son écoutée au choix (casque, moniteur, haut-parleur coupé par XSPKON ; headless `--falcon-output`, page Sound du GUI et clé `falcon_output=` relue par `--from-cfg`).
- **IDE du Falcon, modes de transfert** (2026-12-29). Le disque et le CD acceptent le mode par défaut et PIO 0 à 2. ABRT pour les autres paramètres. La cartouche de `tools/run_cdrom.py` vérifie la reprise en mode par défaut après deux refus sur le maître et l’esclave. [Détails et sources](FALCON_BRINGUP.md#disque-ide).
- **IDE du Falcon, resets** (2026-12-04) : le reset logiciel efface la traduction et le mode MULTIPLE, sauf SET FEATURES 66h pour ce dernier ([B] ATA-1 § 8.1 et § 9.23) ; un maître seul reste occupé 450 ms après RESET- ([B] ATA-1 § 6.3.4).

### Falcon030 : SCSI

- **Falcon030, SCSI** (2026-12-04) :
  - Le 53C80 sert de port disque dur par le DMA ST en mode HDC ; sept cibles sur images brutes (`--scsi [N:]IMG` en headless). TOS 4.04 amorce le secteur racine de la cible 0 ; EmuTOS 512k monte C: et lance son dossier AUTO (`tools/run_falcon_scsi.py`). Section d'état `falcon-scsi` (5380 et protocole), identité des médias dans l'en-tête.
  - Modèle complet, sources et grades : [Disque SCSI](FALCON_BRINGUP.md#disque-scsi).
  - Statut `$FF8606` : bits 15-5 nuls, FIFO non vide, sens ; bit 5 du mode : vidage de la FIFO incomplète ([B] SDMA.TXT l. 542-581).
  - DMA par l'adresse et le compteur du DMA disquette, sur 14 bits ([B] SDMA.TXT l. 500-512), débit plafonné à 2 Mo/s ([B] SG § 2.3.1). IRQ de phase vers GPIP5 en ET avec le FDC et l'IDE, EOP inactif, reset par XRESET. Adresse de fin +16 quand DATA IN est coupée ([D] Hatari).
  - `$FF860E/F` relisible, bit 3 à 0 : TOS 4 et EmuTOS y bouclent avant un DMA SCSI ou une écriture disquette ([C]).
  - GPIP1 et GPIP2 ne suivent plus DCD et CTS ([B] SG § 2.3.3.2 : ACK de l'imprimante, « MIDI »). Repos haut, [F].

### Lecteur de CD-ROM, TT et Falcon

- **Lecteur de CD-ROM, TT et Falcon** (2026-12-04) :
  - Jeu de commandes MMC commun (`io/CdRom`) sur image ISO 9660 en lecture seule et feuilles `.cue` (`io/CdImage`) ; ATAPI sur l'IDE du Falcon (`--ide-cd ID=ISO`) ; cible SCSI de type 5 sur le 5380 du TT et du Falcon (`--scsi-cd ID=ISO`) ; Audio CD (`--cd-audio`, `cd_audio=`) ; changement de CD à chaud (2026-12-06).
  - Setters `Machine::connectIdeCdRom`, `changeIdeCdRom`, `connectScsiCdRom`, `changeScsiCdRom`, `disconnectScsiCdRom`. Page Hard disks du GUI, clés `ide_cd=`, `ide2_cd=`, `scsi_cd=ID:ISO` relues par `--from-cfg`, contenu `.iso` ou `.cue` du cœur libretro, menus Android et web.
  - Juges : `tools/run_cdrom.py`, `tests/cdrom_logic.cpp` ; pilotes réels MetaDOS 2.3 + `FALCON.BOS` (Falcon) et MetaDOS 2.60 + `CDARGEN.BOS` (TT).
  - Commandes, sources et grades : [Lecteur de CD-ROM](FALCON_BRINGUP.md#lecteur-de-cd-rom), [Audio CD](FALCON_BRINGUP.md#audio-cd), [côté TT](TT_BRINGUP.md#lecteur-de-cd-rom).
  - READ et READ CD à cheval sur deux modes, SET CD SPEED et dernier secteur audio incomplet d'une `.cue` (2026-12-26) :
    règles, sources et grade dans [Lecteur de CD-ROM](FALCON_BRINGUP.md#lecteur-de-cd-rom).
  - Niveaux du CD sur Falcon (2026-12-27) : ×0,088 par l'entrée micro, ×0,471 par la nappe interne ([B] Toolkit Falcon030 v1.1, Hardware.31 et .33 ; détail dans `docs/FALCON_BRINGUP.md`).

### Falcon030 : socle matériel, interruptions, disquette

- **Falcon030, socle matériel** (2026-12-04) :
  - Interruptions : niveaux 6 (MFP et HREQ du DSP), 5 (SCC), 4 et 2 du COMBO ([B] Service Guide § 2.1.5.2). À l'IACK de niveau 6, le MFP passe avant le DSP (2026-12-05 : [B] schéma rév. L f. 3 et 13, IEI du MFP à la masse, IEO vers le GAL U44 qui produit HACK ; [B] MC68901 § 2.1.4.3-2.1.4.4 ; [C] relevé JEDEC de U44 : HACK = /XMFPINT · /XIACK · /XIEO_MFP). [Détail](FALCON_BRINGUP.md#socle-matériel--interruptions-combel-décodage-horloges)
  - Entrées du MFP : GPIP3 = DSPINT du port DSP (J9 broche 22, rappel R148 : 1 sans appareil), et non la HREQ ([B] schéma rév. L f. 3, 9, 14, 2026-12-05) ; FDC, IDE et SCSI sur GPIP5, SNDINT sur GPIP7, SOUNDINT sur TAI ([B] § 2.3.3.2).
  - SCC 8530 branché sur le Falcon, PCLK à 8,000 MHz (CLK8 du SDMA, oscillateur U37 / 4, [B] schéma rév. L f. 10, 7, 14 et § 2.1.6 ; 2026-12-05, état v82).
  - Table MMIO avec masque de profils.
  - `$FF8007` à 8 MHz au reset ([B] DevDoc Hardware.10), bit de démarrage à chaud conservé au reset à chaud.
  - `$FF8006` donne le moniteur mono, RGB, VGA ou TV (`--monitor`). MC68882 optionnelle (`--fpu`, cookie `_FPU`).
  - Disquette : lecture octet du DMA sans bus error ([A] relevés `fal_*_b`), densité HD par `$FF860E`, horloge FCCLK à 8,000 MHz en DD (U37 / 4, [B] schéma rév. L f. 7, 8, 14 et § 2.1.6 ; convertie vers l'horloge du bus depuis le 2026-12-05).
  - [Détail](FALCON_BRINGUP.md#socle-matériel--interruptions-combel-décodage-horloges)

### Falcon030 : DSP56001

- **Falcon030, DSP56001** (2026-12-04) :
  - DSP56001 dans la machine :
    - port hôte `$FFA200-$FFA207`, port de 8 bits pour le 68030 (DSACK0, [B] schéma feuilles 11 et 13), quatre horloges par octet ([B] MC68030 UM § 7.2.8 + [F] une attente) et DSP rattrapé à la fin du cycle de chaque octet ; rafales sans poignée de main vérifiées (cas 5 de `run_falcon_dsp.py`, sous TOS 4.04 ou EmuTOS 512 Kio) ;
    - reset par IOA4 du PSG ([B] schéma feuille 2), oscillateur propre de 32 MHz ;
    - saut exact des boucles d'attente ;
    - TOS 4.04 y charge son noyau au démarrage ; appels `Dsp_*` vérifiés depuis des programmes AUTO (`run_falcon_dsp.py`) : [XBIOS de TOS 4.04](FALCON_BRINGUP.md#xbios-de-tos-404-run_falcon_dsppy). [Modèle](FALCON_BRINGUP.md#dsp56001-dans-la-machine)
  - [Port hôte du DSP](DSP56001_HI.md) (2026-12-29). INIT sélectif, TRDY, indicateurs DMA vus des deux côtés et conservation des données pour les quatre resets.
  - Port hôte du DSP, Falcon030 à 16 MHz (2026-12-11). DSPBench 3.0b atteint 4,222 Mo/s depuis registre et 2,337 Mo/s depuis la ST-RAM sur 16 bits. Le banc de rafale contrôle chacun des 200 mots renvoyés dans l’ordre. [État livré](FALCON_BRINGUP.md#port-hôte-vu-du-68030) ; [validation datée](archive/PERFORMANCE_PORT_DSP_2026-12.md#correction-des-écritures-vers-le-dsp-du-falcon-de-série)
  - DSP56001, périphériques (2026-12-04) : [SCI du DSP, modes et limites](DSP56001_SCI.md) ([B] UM § 11.2 ; broches non reliées sur le Falcon, [B] Toolkit Hardware.26), états d'attente du BCR (E/S externes Y:$FFC0-$FFFF comprises, 2026-12-05), mode réseau du SSI à huit créneaux. `Dsp_GetWordSize`, `Dsp_GetProgAbility`, `Dsp_Hf0`-`Dsp_Hf3`, `Dsp_HStat`, `Dsp_TriggerHC`, `Dsp_BlkWords`, `Dsp_BlkBytes`, `Dsp_DoBlock`, `Dsp_MultBlocks` vérifiés sous TOS 4.04 (cas 4 de `run_falcon_dsp.py`).
  - Faits (liste reprise du TODO) : le DSP exécute le code chargé par TOS ; le chargeur `.LOD`, `Dsp_ExecProg`, `Dsp_SetVectors` sous charge, les flux, les blocs typés, les indicateurs HF0-HF3, `Dsp_TriggerHC` et le SSI relié au DAC par `devconnect` sont vérifiés sous TOS 4.04 (`run_falcon_dsp.py`, `run_falcon_sound.py`) ; le SCI, le BCR, l'ADC vers la matrice et le mode réseau à huit créneaux sont modélisés ([guide](FALCON_BRINGUP.md#dsp56001-dans-la-machine)).

### Falcon030 : Crossbar, codec et son

- **Falcon030, Crossbar et codec** (2026-12-04) :
  - PSG sur CLK2 = 32 MHz / 16 (2026-12-05, [B] Service Guide § 2.1.6) : grille de 250 000 Hz, indépendante du quartz vidéo, pour la sortie et pour l'ADC ; Hatari reste sur le quartz vidéo (+4,6 cents).
  - ADC du codec vers la matrice (2026-12-04) : PSG daté (sonde `PsgAdcTap`) ou micro selon `$FF8938`, gain `$FF8939`, saturation dans `$FF893C` ; enregistrement du PSG par `devconnect` vérifié sous TOS 4.04 (cas 4 de `run_falcon_sound.py`). Micro injectable (`--falcon-mic`), horloge externe (`--falcon-ext-clock`).
  - Horloge externe du Crossbar : prédiviseur dans l'octet `$FF8934` (valeurs 1 à 11, banc `testExternalPrescale`) ; codes 12 à 15 non tranchés ([F]). Modèle et sources : [guide du Falcon030](FALCON_BRINGUP.md).
  - Crossbar câblé : MMIO `$FF8900-$FF8943`, `Scheduler::XBAR`, SSI du DSP, son par `Crossbar::render` dans les frontends. Une rampe 16 bits du DMA son est vérifiée dans `--sound-dump`, de même qu'une rampe du DSP par le SSI, reliée au DAC par `devconnect` sous TOS 4.04 (`run_falcon_sound.py`), en mode normal et en mode réseau. L'émission du SSI se charge au début de son créneau et le DSP ne dépasse jamais un créneau non servi (EPlay 1.69 : MP3 et WAV sur le DSP égaux à l'oracle Hatari). Handshake DMA → DSP au niveau de PC4 (un mot par créneau tant qu'il est tenu, Lockup) ; à 32 MHz, mots décalés de deux bits dès que la liaison est établie, premier mot absorbé (2026-12-05, [C] Lockup : sa musique IMA ADPCM décodée sans saturation) ; créneau du SSI désactivé par TSR lu à zéro (STD tiré à la masse, [B]) ; drapeaux d'erreur du SSI (2026-12-05, [B] UM § 11.3.2.3.5-8, § 11.3.6, § 8.2.5) : débordement ROE (mot perdu, RX gardé), sous-alimentation TUE (mot précédent réémis, sauf à la demande), vecteurs avec exception P:$000E et P:$0012, effacement par SSISR puis RX ou TX/TSR, demandes d'interruption en niveau (TIE ou RIE avec TDE ou RDF déjà posé : interruption sans attendre un créneau), TE = 0 ou RE = 0 sans transfert, RE pris au début du mot reçu en flux continu, rien d'émis à la demande sans donnée ([B] UM § 11.3.2.2.13, § 11.3.7.4.1), reset individuel par PCC (bits 3-8) et horloge interne du SSI quand la matrice est débranchée (SCKD, PSR, PM, WL, DC, SCD2 ; [B] UM § 11.3.5, tableau 11-9) ; octets pairs `$FF8902-$FF8912` lus `$00`. Entrée « Audio In » mêlée au PSG avant le codec, sur option (`--falcon-audio-in`, [B] Service Guide ; absente du schéma rév. A).

## Vidéo (Shifter)

### Bordures et GLUE

- **HSYNC manqué, droite ouverte** (2026-12-30) : DE prolongé sur une ligne noire, 460 octets sur deux lignes, une ligne de plus en bas.
  [A] rapporté sur STF, [D] sur STE. → `docs/ATARI_FORUM_MESURES.md`
- **Ligne de 14 octets** (2026-12-30) : gauche ouverte en haute résolution, basse rendue entre 32 et 54, ligne noire de 14 octets.
  [A] rapporté sur deux STF, [D] sur STE. Banc `tools/check_ljbk_lines.py`. → `docs/ATARI_FORUM_MESURES.md`
- **GLUE live, annulation tardive de bordure** (2026-11-15) : une ligne suivante
  préparée par Timer B est réinitialisée si le hi/lo précédent invalide son départ.
  Corrige la perte de 44 octets par ligne de synchronisation dans le défilement de
  shforstv. Régression sans ROM dans `glueSelfTest`, comparaison du compteur live
  et du rejeu. → [shforstv STF : ligne suivante invalidée après Timer B](CASE_STUDIES.md#shforstv-stf--ligne-suivante-invalidée-après-timer-b).
- **Bordures : machine Glue live et rejeu de fin de trame** (port de `Video_Update_Glue_State` + `Video_StartHBL` +
  section verticale de `video.c`) :
  - La machine Glue (`startHBL` + `updateGlueState`) tourne au fil de la trame par un curseur incrémental
    (`liveGlueCatchUp` : startHBL des lignes atteintes, consommation chronologique des écritures freq/res) et se
    rejoue en fin de trame (`replayGlue`) : même boucle, même résultat par construction. Elle calcule par scanline
    `DisplayStartCycle/EndCycle/BorderMask/PixelShift` (port `SHIFTER_LINE`) et les bordures haut/bas
    (`nStartHBL`/`nEndHBL` + `V_OVERSCAN_*`). Une trame sans écriture freq/res garde le chemin ordinaire.
  - Tricks portés : LEFT_OFF, LEFT_PLUS_2, RIGHT_MINUS_2, RIGHT_OFF, STOP_MIDDLE, NO_DE, BLANK, NO_SYNC, retraits
    haut et bas ; résolution et STE : puces suivantes.
  - Rendu fenêtré `renderGlueFrame()` : fenêtre d'affichage par ligne, adresse vidéo accumulée
    (`Video_CalculateAddress`), palette roulante (raster + spec512), `DisplayPixelShift` (décalage de 4 px du retrait
    gauche ; ⚠ depuis le 2026-11-18, le retrait gauche standard se rend à `shEff = 0` dans le repère d'A40 ; le −4
    en faisait sortir toute image plein écran 4 px à gauche, cf. CASE_STUDIES).
  - Compteur vidéo : `videoCounter()` lit la fenêtre DE réelle de la ligne courante (`displayStartCycle/EndCycle`,
    ≙ `ShifterLines[HBL]`) et n'avance qu'à partir de la première ligne affichée ; une bascule 60 Hz pendant la
    bordure haute fait passer VDE_On de 63 à 34 (`updateLiveStartHBL`, `glue_.liveStartHBL`, verrouillé pour la
    trame). Les tics du Timer B suivent la Glue live, ligne par ligne (≙ `Video_AddInterruptTimerB`).
  - Auto-test `neost-headless --glue-selftest` (`Shifter::glueSelfTest`) : écritures freq/res injectées à des cycles
    exacts, état comparé aux valeurs d'Hatari — LEFT_OFF (DE_start=4), RIGHT_OFF (DE_end=462), RIGHT_MINUS_2,
    STOP_MIDDLE, retraits haut/bas, écran normal.
  - Validé par l'oracle Hatari (`--trace video_border_v`, `video_border_h`) sur des secteurs de boot faits main
    (`tools/make_overscan_test.py`, `tools/make_overscan_lr.py`) ; trace `NEOST_BORDER_TRACE=1` pour le diff.
  - Logiciels débloqués : menu fullscreen de The Cuddly Demo (sa boucle d'auto-synchro sonde `$FF8209`, régulation
    `$1D10`) ; Enchanted Land (Thalion 1990), dont la routine de calibration fullscreen ($EE76-$EFCC) émet une
    impulsion 60→50 Hz ($820A=0 puis =2, 8 cyc d'écart) et mesure sur `$FF8209` si la ligne a raccourci de 2 octets
    (comparateur HDE_Off 60 Hz = cycle 372 < 376).
  - [Phases du portage et validations d'origine](archive/IMPLEMENTED_RECITS_COEUR_VIDEO.md#bordures--phases-du-portage).
- **Adresse vidéo accumulée par OCTETS FIXES selon les drapeaux de bordure**
  (`renderGlueFrame`, port des `BORDERBYTES_*` de `Video_CopyScreenLineColor`,
  includes/video.h:111-115) au lieu de `(DE_end−DE_start)/2` : une ligne RIGHT_OFF lit 204
  octets (160+44, bord réel cycle 464) alors que la fenêtre s'arrête à 462 —
  l'ancien calcul perdait 1 octet PAR LIGNE et le décor des écrans overscan
  dérivait cumulativement (loader TDA de Rick Dangerous : bandes de garbage
  empirant vers le bas, maintenant net). Étalons (glue selftest 19/19,
  overscan_top, spec512, scrolls STE) inchangés.
- **V2 — tricks par changement de RÉSOLUTION portés (2026-07-08)** : `updateGlueRes`
  (post-traitement de chaque écriture $FF8260 après la machine Glue commune) = port de
  `Video_WriteToGlueRes` ([D] video.c:1625-1880 @ 36a8acf0). Détections : **overscan MED-RES** — retrait
  gauche hi/lo suivi d'une bascule MED aux cycles 20/36 (No Cooper) ou 28 (PYM) → la ligne
  overscan est en MOYENNE résolution (masque `OVERSCAN_MED_RES` + décalage source en octets
  dans les bits 20-23) ; **hi→med tôt** → `LEFT_OFF_MED` (+26 octets) ; **variante STE**
  `LEFT_OFF_2_STE_MED` (+20 o, −16 px) ; **stab med** (hi/med/lo@16) ; **scrolls « hardware »
  droite 13/9/5/1 px** (deux familles de fenêtres). Rendu **multi-résolution PAR LIGNE**
  (≙ `Video_StoreResolution`) : les lignes med d'une trame basse rés se décodent en 2 plans,
  base de décodage décalée de (2−champ) **octets** — piège débusqué : le stride overscan
  (186 o) n'est pas multiple de 4, l'appariement des mots de plans dépend de l'origine OCTET,
  un décalage d'index pixel « rayait » le logo une ligne sur deux — émission = MOYENNE des
  2 px med par colonne (même réduction 2× que l'oracle → les DEUX phases med comptent),
  calage émission −4 px med calibré à l'oracle. **VALIDÉ : écran greetings No Cooper
  PIXEL-IDENTIQUE (0 px) à l'oracle Hatari** — nouvel étalon `nocooper_greetings` RÉFÉRENCÉ
  SUR L'ORACLE (`tests/reference/nocooper_greetings.png`, max_diff 0, recette 5 espaces datés
  — support liste `keys_at` ajouté au runner). Selftest : 4 scénarios V2 (31 ST / 34 STE).
  Étalons TOUS OK, spectrum/Cuddly byte-identiques. L'« écart 891 px » de l'écran principal
  était un artefact de phase de touche (0 px à sa phase, texte scrollé 2 px/trame). Restes (hack TEMP
  DOLB d'Hatari, med 640 natif en trame mixte) : « V2, restes » des [écarts Hatari § 2](HATARI_DIVERGENCES.md#2-vidéo-glue-mmu-shifter--shiftercpp-videogluecpp-videocountercpp--videoc-spec512c) ;
  alias $FF8261 porté le 2026-10-20 (« Résolution côté Shifter », plus bas).
- **Hardscroll 4 px LO/MED/LO de Paulo Simoes** (2026-11-12, `VideoGlue::detectPhaseScroll`) :
  détection d'Hatari (`video.c:1772-1803 @ f0736b24`, même ligne exigée), loi du modèle du
  Shifter (`shifter_video.v @ 4a6db7cc`) : une bascule moyenne de D cycles recule la phase de
  D px modulo 16 et tourne les plans de D/2 octets, cumulatif jusqu'à la fin de la trame,
  compteur vidéo intact. [D] modèle, écart assumé avec Hatari (+13/+9/+5/+1 px). Banc fx68k +
  GSTMCU au pixel hors lignes de bascule ; étalon `rtl_lomedlo`, référence simulée. Stimulus du banc : moyenne au
  cycle 84 pendant 8 à 20 cycles ; la phase du Shifter recule de D px modulo 16, plans tournés d'autant, à partir de
  la bascule et jusqu'à la fin de la trame. Toutes les lignes concordent, sauf les lignes de bascule, où le modèle
  sort des pixels moyenne résolution pendant la fenêtre. Hatari rend l'image 13 px plus à droite. Cas rejoué sur
  fx68k + GSTMCU par `tools/run_stcpu_raster.py`, verdicts dans `tests/reference/stcpu_raster_cases.json` (2026-11-12).
- **État de réveil du STF : WS3 par défaut** (2026-07-08, fin de l'« hybride WS1/WS3 ») — NeoST adopte le défaut de
  l'oracle (`VIDEO_TIMING_DEFAULT = WS3`, video.c:624 @ f0736b24), qui partage avec le STE l'IRQ HBL à cpl : positions
  horizontales de la Glue **+1** (`glue::kWsInc`, `src/core/VideoGlue.hpp` — fenêtres de tricks, DE stockés, RemoveBorder 503, HSync −49/−9,
  canal Hbl_Pos 512/508/224), **IRQ HBL à la frontière de ligne** (`kHblOff` 0 ; 512 en 50 Hz comme l'oracle et comme
  le STE), VBL 64. Chez Hatari, le compteur vidéo (`Video_CalculateAddress`), `spec512.c`, la copie écran et le
  Timer B par défaut utilisent les constantes **fixes** `LINE_START/END_CYCLE_*` (includes/video.h:91-95 @ f0736b24)
  hors table wakestate : les ancres de rendu de NeoST (56/376) restent fixes, les DE stockés (table WS,
  ≙ `ShifterLines`) sont re-normalisés −inc au rendu, et les datations lecture −6 / écriture +2 / spec512 −25 ne
  dépendent pas de l'état de réveil. WS1 = HBL cpl−4 + VBL 60. Réglage (`--wakestate`, `wakestate=`, `NEOST_WS=1..4`)
  et priorités : [Modèle d'horloge](../DEV.md#modèle-dhorloge-machinerunframe). Validé : glue-selftest 19/19, boot
  STF 50 Hz à **0 px** de l'oracle, menu Cuddly 190/250 trames à 0 px (résidu = phase d'animation des drapeaux due à
  la latence de touche de l'oracle), flicker spec512 inchangé, cloche STE bit-identique (le fetch FIFO suit le HBL
  déplacé, 0,003 % sur l'étalon DMA — voulu). [Texte d'origine](archive/IMPLEMENTED_RECITS_COEUR_VIDEO.md#wakestate-ws3-branche-ste-longueurs-de-ligne-lecture-du-compteur).
- **Branche STE de la Glue** (V1, 2026-07-08) : la phase 1 (freq avant DE_start) est par machine (`glue::Timing` :
  table STF WS3 / table STE), port de la branche STE de `Video_Update_Glue_State` ([D] video.c:2461-2673 @ 36a8acf0) — le GST MCU du
  STE teste les positions de PRELOAD du MMU (36/40 : le shifter charge 16 cyc avant DE), `Line_Set_Pal` 56, HSync
  −52/−12, RemoveBorder 500, et n'a pas le latch res à −1 cyc du GLUE STF ([D] video.c:2240-2243 @ 36a8acf0). Trick
  **LEFT_OFF_2_STE** (retour lo-res pile au cycle 4 → retrait gauche court, +20 octets, DE_start 16, écran décalé
  de 8 px). Selftest : 3 cas STE (22/22 sur STE, 19/19 sur ST). Chemin ST inchangé (Cuddly-ST 0 px vs oracle) ; le
  menu Cuddly lancé sur STE casse comme sur le vrai STE (couleurs faussées, hachures, scroller corrompu) :
  **196/250 trames pixel-identiques à l'oracle Hatari-STE**, le reste = glissements de phase du clignotement bistable
  de la casse, sensible au cycle de la touche.
- **Longueurs de ligne par ligne** (défaut depuis le 2026-07-08) : port `HBL_Pos/nCyclesPerLine` — chaque
  « Freq_match » de la Glue fixe la position de l'IRQ HBL et la longueur (224/508/512) de la ligne courante, cumul
  `lineCarry_` pour les suivantes. `NEOST_LINELEN=0` pour désactiver (A/B). Validé : Cuddly-ST 190/250 vs oracle
  (identique au canal OFF), A/B interne EL/spec512 0 px, cloche STE bit-identique.
- **Latch couleur de bordure GAUCHE = registre 0 de la ligne PRÉCÉDENTE (2026-07-09)** :
  résidu du beam-sync EL — la bordure gauche de la ligne N prend la couleur `palette[0]`
  telle qu'elle était en fin de ligne N−1 (la droite garde la couleur courante). Aligné
  sur le matériel (le Shifter latche la couleur de fond au bord gauche avant le 1er accès
  vidéo de la ligne) : [F], seul l'oracle Hatari le montre (bord gauche de N = aire active de N−1, `Shifter.cpp`) ;
  à trancher par la capture RVB d'un vrai ST dont le registre 0 change vers le cycle 508. Invisible aux étalons croppés sur l'aire active ; validé contre oracle
  frais (`make_poll_test` aire active byte-exacte des deux côtés). Complète le beam-sync EL
  (poll `$8209` byte-identique NeoST↔Hatari).
- **VBlank couleur** (2026-10-18) : comparateurs de fin de ligne 50/60 Hz et remise à ON au
  VSYNC ; masquage (noir depuis le 2026-12-26, ci-dessous) et suppression de l’avancement de base vidéo.
  Les deux étalons générés `vblank_on/off` correspondent à l’oracle Hatari.
- **Lignes masquées sans écriture palette** (2026-10-18) : le rendu final applique NO_DE,
  BLANK et STOP_MIDDLE même sans extension de bordure. Compteur vidéo et
  cadrage adaptatif conservent leurs décisions propres. Huit sondes générées
  `blankline_*` couvrent ST/STE et la fenêtre de préchargement différente.
- **Couleur des lignes masquées** (2026-12-26) : BLANK et VBLANK sortent noirs quelle que soit la palette
  (`lineBlank`, `core/Shifter.cpp`) ; auparavant palette 0, comme Hatari. Sources et écart : « Couleur des lignes
  masquées » des [écarts Hatari § 2](HATARI_DIVERGENCES.md#2-vidéo-glue-mmu-shifter--shiftercpp-videogluecpp-videocountercpp--videoc-spec512c) ; sondes :
  [Sondes `blankline_*`](TEST_SOFTWARE.md#sondes-blankline_--lignes-masquées-blank--no_de--stop).
- **NO_SYNC/SYNC_HIGH** (2026-10-18) : ligne suivante sans DE ni avance RAM, Timer B inhibé
  sur cette ligne, fin d'affichage décalée ; annulation précoce supprimant les
  masques et l'extension. Huit sondes de boot ST/STE et 52 contrôles Glue
  supplémentaires couvrent le modèle comparatif, sans changer l'exécution.
  Comportement électrique à mesurer sur Atari : [TODO § 3.1](../TODO.md#31-glue-mmu-shifter--vidéo-et-bus).
- **GLUE du STE** (2026-11-04) : confrontée au modèle GSTMCU, impulsion par impulsion, à chaque phase de la ligne : 2546 sur 2560 en accord à 50 Hz, 2518 sur 2560 sur un écran entier à 60 Hz. → `docs/GLUE_SWEEP.md`

### Compteur vidéo `$FF8205/07/09`

- **Compteur d'adresse vidéo cycle-exact** (`$FF8205/07/09`, port `Video_CalculateAddress`
  Hatari : 2 cycles/octet, LineStart 56@50Hz).
- **Compteur vidéo sur 22 bits (B15, 2026-10-20)** : `kVideoAddrMask` = $3FFFFF sur
  ST/Mega ST/STE/Mega STE (≙ `DMA_MaskAddressHigh` $3F d'Hatari) — repli à l'avance de
  ligne, au restart, en lecture/écriture `$FF8205/07/09`, à la capture par ligne et sur
  chaque mot fetché : une ligne qui chevauche $3FFFFF reprend en $000000.
- **Lecture du compteur vidéo : valeur d'abord, +2 cycles ensuite** — `Shifter::read8` échantillonne la valeur au
  cycle d'accès (façon Hatari `Cycles_GetCounterOnReadAccess`), puis le CPU perd 2 cycles de bus. Mesuré à l'oracle
  Hatari sur deux jeux qui scrutent `$FF8209` en boucle serrée pour caler leurs effets raster : **Lethal Xcess**
  (`$14ef6 : move.b $8209,d0 / beq`) = 24 cyc/itér chez Hatari contre **22** sans attente ; **Enchanted Land**
  (`$ee78`, sync-scroll) = 20 contre **18**. Ce retard est rendu par `NEOST_RAM_SLOT` (défaut ON) : `NEOST_VC_WAIT`
  vaut 0 par défaut et le compterait deux fois (commentaire de `Shifter::read8`). Retard fixe, distinct de l'alignement
  variable sur 4 cycles des registres couleur et résolution (`syncCpuBus`). Effet : Lethal Xcess (STX) ne bloque plus
  sa calibration fullscreen (l'avance du compteur atteint `0xbe` = 190, `$14ef6` ~94k itérations ≈ Hatari) et démarre ;
  Enchanted Land atteint son jeu. Diag : `NEOST_VC_TRACE=1` (= format `--trace video_addr` d'Hatari).
- **Commit de scanline au HBL** (2026-07-12) : `Shifter::commitScanline`, appelé depuis `Machine::onHbl` = port de
  l'appel `Video_EndHBL` du handler HBL d'Hatari ([D] video.c:3340 @ 36a8acf0). La capture par ligne au faisceau (`lineSnap_`) se
  fait à la fin de la ligne même (~cycle 512), étendue aux lignes affichées par la machine Glue live (bordure basse
  retirée). Répare les sprites d'Enchanted Land en jeu, que le moteur efface en chassant le faisceau.
- **Ancre verticale du commit = fenêtre Glue live** (2026-07-12) : `commitAnchor()` prend le plus grand de
  `glue_.liveStartHBL` (sticky) et du départ de la machine Glue live sur une trame à écritures freq/res ; latché au
  premier commit de la trame, remis à `beginFrame`, sérialisé. Répare Lethal Xcess (STX) en jeu, dont le loader émet
  une paire 60/50 Hz à la ligne 32 de chaque trame puis relit `$FF8209` à la ligne 262. Diag : `NEOST_VC_TRACE=1`
  trace chaque lecture du compteur vidéo (fc/ligne/valeur).
  [Récits et validations](archive/IMPLEMENTED_RECITS_COEUR_VIDEO.md#commit-de-scanline-et-ancre-verticale-2026-07-12).
- **CPU et faisceau sur STE** (2026-11-04) : compteur vidéo lu en boucle, en HBL et en VBL, à l'octet près contre fx68k + GSTMCU, sauf une lecture sur 48 544. HBL et VBL échantillonnées par la broche. → `docs/STCPU_BENCH.md`
- **Rechargement du compteur pendant VSYNC** (2026-11-15) : les écritures de base $FF8201/03 (et $FF820D sur STE) pendant
  le reload de fin de trame actualisent le compteur ; le début de trame retient la dernière base. Une écriture hors VSYNC ne
  modifie pas le compteur courant ([B] ST-4081, ST4081S.PDF sha256 935c4dd9, feuille 20 : FRAME = IVSYNC relu par PK005 ;
  feuille 15 : FRAME tient les entrées de chargement du compteur ; STF : [F], pas de schéma du GLUE, à trancher par une
  écriture de base pendant VSYNC sur un STF). Six assertions MMIO et la sonde GSTMCU `probe_video_load.py --reload` couvrent la
  distinction. Cas corrigé : shforstv STF, image corrompue unique à la reprise par Espace. Preuves et limites :
  [shforstv STF : flash après Espace, base relue pendant VSYNC](CASE_STUDIES.md#shforstv-stf--flash-après-espace-base-relue-pendant-vsync)

### Spectrum 512 et palette

- **Spectrum 512 — palette intra-ligne PIXEL-PERFECT vs Hatari** (port `spec512.c` + alignement
  bus `m68000.c`). Chaque écriture palette `$FF824x` est **datée au cycle live de Moira**
  (`recordColorWrite`) ; dès qu'une trame écrit la palette (`kSpec512Threshold` = 1, `core/Shifter.cpp` ; le seuil
  d'origine était de 512 écritures), la fin de trame (`finishFrame`) refait le rendu à **palette
  roulante** mise à jour AU CYCLE de chaque écriture → jusqu'à **512 couleurs/trame**. Quatre
  mécanismes donnent un résultat **pixel-identique à l'oracle Hatari** :
  - **Alignement bus 4 cyc du shifter** (port `M68000_SyncCpuBus`) : les registres couleur
    ($FF8240-5F), résolution ($FF8260) et scroll fin ($FF8264/65) ne s'accèdent que sur une
    frontière de 4 cycles → un accès non aligné gèle le CPU jusqu'à la frontière (0-3 cyc), ce
    qui **décale les accès suivants**. Désormais appliqué **EN LIVE** (`Shifter::syncCpuBus` →
    `Cpu68k::addBusWaitCycles` : le cœur Moira avance son horloge à chaque accès concerné) ; les
    écritures palette sont donc datées au cycle ALIGNÉ dès `recordColorWrite`, ce qui rend
    l'ancien recalage hors-ligne (`applyShifterBusAlignment`) **redondant (no-op)**. Sans cette
    contention, la boucle d'affichage (24× `move.l (a3)+,(ax)+` + `dbra` = **510 cyc/ligne** sous
    Moira 68000 pur) dérivait de **−2 cyc/ligne** ; avec, elle tient les 512 cyc/ligne du
    matériel. Spec512 reste **pixel-identique** (diaporama étalon byte-identique avant/après).
  - **Offset pixel↔couleur** `kSpec512AlignCyc = −25` (`core/Shifter.cpp`) : port du « +7 spans » de
    `Spec512_StartScanLine` (alignement pipeline shifter, `LineStartCycle + 28`) corrigé du
    décalage de datation de Moira (~4 cyc). Cale le front couleur sur le front pixel et reproduit la
    quantification par cellules de 4 cycles de `spec512.c`.
  - **Fusion octet→mot** de `recordColorWrite` : un `move.w` passe par le bus en 2 `write8`
    (gros-boutiste) ; on n'enregistre **qu'une écriture par mot** (valeur finale), comme Hatari.
  - **Datation de la LECTURE du compteur `$FF8205/07/09`** (`kVideoCounterReadOffsetCyc` = **−6**,
    `core/ShifterInternal.hpp`, récit dans `VideoCounter.cpp`, port `Video_CalculateAddress`) — pendant côté
    **lecture** de `kSpec512AlignCyc`. Hatari date la lecture du compteur vidéo PLUS TÔT que le cycle de bus brut
    (`−8` « magic » + offset read-access de `cycles.c`) ; au cycle de lecture brut de Moira, la lecture tombait
    **pile sur la frontière de cellule-mot** de la quantification `(X−lineStart)>>1 &~1`. Les démos spec512 à
    **auto-synchro** (lecture `$FF8209` puis saut dans un nop-slide calculé) atterrissaient alors ±4 cyc **une trame
    sur deux** → image STATIQUE clignotant à 25 Hz (~1418 px/trame, ~110 paires/diaporama). Calé sur l'oracle Hatari
    (`TRACE_VIDEO_COLOR`) : 1ʳᵉ écriture palette ligne 64 datée **cyc=80 stable** (sans correction, NeoST oscillait
    76↔80). **Flicker plein-diaporama : 0** ; STE_Test Timing (« MFP, Glue, Video ») **Pass**. Vérif :
    `tools/spec512_flicker_check.sh`, oracle `tools/hatari_oracle.sh`. Les écritures freq/res sont datées par
    `kSyncWriteOffsetCyc` = **+2** (même fichier, cf. `VideoGlue.cpp`).
  - **Étalon** : slideshow `disks/etalons/spectrum_512_auto_diapo.st` (auto sous TOS 1.00) → les **4** images
    spec512 (**BEE512** l'abeille, **sun** dégradé, **PLANET** sci-fi, **cougar** photo) diffèrent de **0 px** de
    Hatari (zone active 320×200, `compare -metric AE`) ; les 9552 écritures palette/trame concordent écriture par
    écriture, Δcyc constant absorbé par `kSpec512AlignCyc`. Outils : `--shot-every N PREFIX`, `--screenshot`,
    `NEOST_SPEC512_TRACE`, `NEOST_VC_OFF` (sweep oracle), `NEOST_DISASM=addr,len` (headless).
  - [Calages successifs (−24, −23, −25 ; −2 puis −6) et texte d'origine](archive/IMPLEMENTED_RECITS_COEUR_VIDEO.md#spectrum-512--calages-successifs).
- **spec512 — boot du diaporama étalon** : `spectrum_512_auto_diapo.st` (SPSLIDE8 dans `\AUTO\`)
  s'auto-lance sous **vrai TOS** (`tos100us/fr` + `--disk`), PAS sous EmuTOS (qui ne traite pas
  l'AUTO de la même façon). Les images Spectrum 512 s'affichent **nettes de haut en bas**
  (cf. ci-dessus, dérive corrigée). Nouveau flag headless `--disk FILE` (lecteur A explicite,
  plus besoin d'écraser `disks/diskA.st`).
- **Quirk palette — écriture octet miroir + masque** (port `Video_ColorReg_WriteWord`, [D] Hatari video.c:5483-5507
  @ 36a8acf0 ; octet recopié sur les deux moitiés du bus : [D] fx68k fx68k.sv:1783-1786 @ 0602ee46) :
  une écriture OCTET sur `$FF8240-$FF825F` duplique l'octet sur les DEUX moitiés du
  mot (le 68000 pose l'octet sur les deux moitiés du bus de données, le Shifter
  latche le mot : `move.b #$07,$FF8240` → couleur `$0707`, adresse paire ou impaire) ;
  la couleur est STOCKÉE masquée — `$777` (ST, 512 couleurs) / `$FFF` (STE, 4096) —
  donc RELUE masquée : des jeux écrivent `$FFFF` et relisent pour détecter le STE.
  Validé par mini-ROM (`$0707` ; `$FFFF`→`$0777` ST / `$0FFF` STE ; octet impair
  `$AB`→`$0323`/`$0BAB`) ; étalons byte-identiques (gate spec512).
- **Vidéo** (2026-10-20) : motif d'un visualiseur Spectrum 512 (48 couleurs par ligne, rafales
  `movem.l`) à 0 px de l'oracle, étalon `spec512_view`.
- **Spectrum 512** (2026-11-04) : 7 images sur ST et 6 sur STE, exactes à 0 pixel contre la formule du format, par le vrai visualiseur. → `tools/run_spec512_truth.py`

### Décodage, registres du Shifter et zones void

- Décodage planaire basse (320×200/16c), moyenne (640×200/4c), haute (640×400 mono) →
  texture OpenGL, conversion `$0RGB` → ARGB. Haute rés forcée blanc/noir.
- Détection moniteur via **GPIP bit7** (couleur basse rés / mono haute rés).
- Base écran relisible (`$FF8201/03`, octet bas STE `$FF820D`) — les diagnostics y lisent
  leur framebuffer. Registre sync `$FF820A` relisible (défaut $02 = 50 Hz PAL).
- **Busdisplay CPU** (2026-11-15) : les lectures vidéo de RAM absente consultent
  l’historique des mots CPU à la date de chaque LOAD, au lieu du mot de fin de
  ligne. Corrige les rayures d’Ika I Compofylla. Historique sérialisé, format
  d’état v68. Cadence 4 cycles ; phase DE+6 appuyée par le RTL GSTMCU, encore
  à mesurer sur ST réel ; autres maîtres du bus non suivis par cet historique.
  → [Ika : affichage du bus CPU](CASE_STUDIES.md#ika--affichage-du-bus-cpu).
- **Ports de LECTURE résolution `$FF8260/$FF8261` fidèles (2026-07-09)** : port
  `Video_Res_ReadByte` (video.c) — `$FF8260` relit les bits de résolution corrects (pas la
  valeur brute écrite), `$FF8261` est l'alias attendu. Les jeux/démos qui relisent le
  registre de résolution voient la même chose que sur matériel. Depuis le 2026-10-20 la
  valeur relue est celle du **Shifter**.
- **Résolution côté Shifter `$FF8261` et Shifter arrêté res 3 (2026-10-20)** —
  `Shifter::writeShifterRes`, port de `Video_WriteToShifterRes` : un `move.b` vers
  `$FF8261` change la résolution du Shifter seul (la Glue — timings, bordures — n'est pas
  touchée) ; un `move.w` vers `$FF8260` ignore l'octet bas côté Shifter. res 3 (Shifter
  arrêté) : stop posé au cycle-ligne ≥ 64, retour ≥ 72 et au plus 32 cycles après → lignes
  suivantes décalées de 0/4/8/12 px, compteur vidéo −0/−2/−4/−6 octets en fin de ligne
  (scroll hard Troed/Sync) ; une ligne restée arrêtée sort noire, bordures intactes.
  glue-selftest +36 vérifications ; aucun logiciel réel connu ne l'exerce. Incertitudes et
  non-modélisés : [écarts Hatari § 2, Vidéo](HATARI_DIVERGENCES.md#2-vidéo-glue-mmu-shifter--shiftercpp-videogluecpp-videocountercpp--videoc-spec512c).
- **Vidéo, Shifter arrêté (res 3)** (2026-10-20) : stop et retour exigés sur la même ligne, datation sur
  la grille réelle, ligne noire seulement si l'arrêt couvre toute la fenêtre DE.
- **Zones « void » du shifter fidèles par machine** (port `ioMemTabST.c`/`ioMemTabSTE.c`,
  handlers `IoMem_VoidRead`=0xFF / `IoMem_VoidRead_00`=0x00 ; [D] Hatari ioMemTabSTE.c:98-101, 121, 124,
  ioMemTabST.c:52-53, 72 et ioMem.c:876-906 @ 36a8acf0) : sur **STE/MegaSTE**,
  `$FF820B`, `$FF8262-63` et `$FF8266-7F` lisent **0x00** ; le reste (dont `$FF820C/0E`)
  lit **0xFF**. Sur **ST/MegaST**, TOUTES les zones void lisent **0xFF** (l'ancien
  fallback renvoyait 0x00 partout). Whitelist bus-error inchangée (déjà conforme).
  Validé : glue self-test 19/19, boots ST 192 / STE byte-stables.
- **Espace registres blitter `$FF8A3E/$FF8A3F` = zone void (2026-07-09)** : lit 0xFF,
  écritures ignorées (fin de la carte des registres du BLiTTER — port du comportement
  Hatari). Un accès parasite dans ce trou ne fait plus rien d'anormal.

### Registres et rendu STE

- **Registres STE** (gatés STE) : fine scroll `$FF8264/65`, line width `$FF820F`, base
  basse `$FF820D`, palette 4 bits/canal, relecture sync.
- **Rendu STE câblé** : `renderLine` décode en tampon d'index puis émet avec offset →
  **fine-scroll** horizontal 0-15 px (décalage gauche + groupe de 16 px lu en plus à droite,
  modèle prefetch `$FF8265`), **line-offset** `$FF820F` (stride ligne `bpl + lineWidth*2`,
  aussi dans le compteur `$FF8205/07/09`), **base-basse** `$FF820D` composée dans `videoBase`.
  Défaut (scroll 0 / line-width 0) byte-identique au boot.
- **Scroll fin STE — prefetch vs $FF8264 + avance compteur EXACTE** (port
  `Video_CopyScreenLineColor`/`Mono` + `Video_GetMMUStartCycle`), validé **pixel-identique
  à l'oracle Hatari** sur étalon synthétique :
  - **$FF8265 (prefetch)** : le compteur vidéo avance d'**1 mot PAR PLAN** par ligne
    (+8 octets en basse rés, +4 en moyenne, +2 en mono) — l'ancien pas uniforme (+2)
    désalignait les PLANS sur un remplissage contigu (couleurs parasites, lignes
    fantômes 1/4). Sur le motif de test, la dérive donne la DIAGONALE de 16 px/ligne
    du vrai matériel (`scrollCounterAdvance`, appliqué au compteur matérialisé, au
    stride analytique et au stride du compteur live `$FF8205/07/09`).
  - **$FF8264 (sans prefetch)** : désormais DISTINGUÉ — aucun mot supplémentaire lu,
    aucune avance compteur ; l'affichage démarre 16 px plus tard : les 16 premiers
    pixels sont couleur 0 et `dst[c] = source[c-16+scroll]` (memmove+memset d'Hatari,
    pré-transformé dans `decodeLineIndices` → les émetteurs, spec512 inclus, héritent).
  - **MMU start −16 cycles** gaté sur le prefetch seul (avant : sur tout scroll).
  - **Étalons permanents** : `tools/make_scroll_test.py` (motif 1 colonne/64 px sur
    remplissage contigu — rend visibles décalage ET pas du compteur) → disques générés
    `scroll_8265.st`/`scroll_8264.st`, références verrouillées à **0 px d'écart**
    (`etalons.json`), conformes à l'oracle Hatari ligne par ligne. Depuis le 2026-08-19 la
    référence EST l'oracle (`ref_kind: hatari`, PNG Hatari 832×552 commis, ROM EmuTOS) :
    NeoST y était déjà à 0 px, la self-capture n'ajoutait rien.
- **Mode STE 336 px (2026-10-18)** : `$FF8265>0` suivi de `$FF8264=0` dans les
  40 cycles de la même VBL ouvre 16 pixels à gauche et consomme 168 octets par
  ligne en basse résolution. Le compteur MMU, l'application différée en fin de
  ligne et le re-rendu palette suivent ce latch. Son état et sa séquence d'armement
  sont sauvegardés (depuis le format v20). Cinq étalons libres `scroll_336*` et l'auto-test
  Glue STE couvrent activation, annulation, délai, mi-écran et restauration (activation octet/mot, délai dépassé,
  annulation et activation mi-écran suivie d'une palette tardive ; 16 px de plus à gauche et 8 octets supplémentaires
  par ligne ; latch persistant, écriture différée, compteur vidéo et re-rendu par ligne portés). Obsession et
  Pacemaker n'ont pas été rejoués dans cette passe.
  **2026-11-12 : la fenêtre de 40 cycles est retirée.** NOSCROLL est un latch sans base de temps, ouvert par tout
  accès LDS à `$FF8264-5` ([B] ST-4081 feuilles 3 et 10) ; un octet en `$FF8264` ne touche que le décalage.
  Obsession et Pacemaker posent le latch 16 à 20 cycles après `$FF8265` : inchangés. `scroll_336_late` attend
  désormais 336 px.
- **STE : scroll fin écrit en plein DE** (2026-11-12) : `$FF8264/65` décale aussitôt le reste de
  la ligne courante, daté comme une écriture palette ; banc `--kind scroll` 60/64 (21 avant).
  `Shifter::scrollWrites_` sérialisé (format d'état v66, v67 après fusion).
- **STE, résolutions mêlées** (2026-11-03) : une trame qui démarre en moyenne résolution mais mêle des lignes basses est décodée ligne
  par ligne ; compteur vidéo écrit en bordure droite gardé en adresse absolue ; placement des lignes left+2, basses et
  moyennes. Fenêtre verticale réelle pour le compteur, `$FF820F` et le scroll ; accès du blitter aux registres vidéo sans
  l'attente du CPU. DHS Double Rez Trouble et More or Less Zero concordent avec Hatari, Sea of Colour et Drone s'affichent
  correctement. Étalons générés `doublerez_ste` et `doublerez_tall_ste`.
- **Synchro externe, bit 0 de `$FF820A`, sur STE** : NeoST mémorise et relit ce bit sur STE, d'après la
  feuille 10 du ST-4081 ([B]). Depuis le 2026-12-28, un bit tenu toute la trame y donne un écran noir
  (`tests/external_sync_logic.cpp`). Témoin : Steven Seagal, STE avec un moniteur CRT, « instant black
  display, reset necessary », grade [A] en une phrase
  ([atari-forum p=291746](https://www.atari-forum.com/viewtopic.php?p=291746) ;
  [relevé](HARDWARE_SOURCES.md#synchro-externe-ff820a-bit-0-sur-ste)).
- **Vidéo STE, chasses du 2026-11-12** : NOSCROLL suit tout accès LDS à `$FF8264-5`, sans fenêtre de temps ([B]
  ST-4081 f. 3/10) ; RESET remet `$FF820F`, la base vidéo et NOSCROLL ([B] f. 10/12), pas le
  son DMA ([B] f. 13) ; `$FF820A` relit le bit EXTS ([B] f. 10, contre MiSTery) ; ST sans
  wait state sur `$FF8264/65`. `scroll_336_late` passe en `rtl`. Format d'état v64.
  Récit : [archive du CHANGELOG 0.6](archive/CHANGELOG_0.6.md), « Deux chasses aux bugs, neuf lots de correction ».

### Géométries 50/60/71 Hz

- **Géométries vidéo 50/60/71 Hz** (port `video.h` : `CYCLES_PER_LINE_*`,
  `SCANLINES_PER_FRAME_*`, `LINE_START/END_CYCLE_*`). Plus de cadre PAL 313×512 figé :
  `Shifter::Geometry` dérive cycles/ligne, lignes/trame, lignes affichées et début/fin
  Display-Enable de la **résolution** (mono → 71 Hz, 501×224) et de **`$FF820A` bit1**
  (basse/moyenne → 50 Hz 313×512 ou 60 Hz 263×508), **verrouillée à `beginFrame`** (avec
  la fréquence). `Machine::runFrame` en découle (frameEnd, VBL, HBL à la frontière de ligne (`kHblOff` selon l'état de réveil), Timer B,
  rendu, durée VBL IKBD `lignes×cycles/cpuHz` = 19979/16656/13991 µs au quartz PAL). Le **mono décode ses
  400 lignes** par créneaux datés (fin du hack « lignes restantes »), et le compteur
  `$FF8205/07/09` suit la fréquence verrouillée (512/56 n'étaient plus figés → correct en
  60 Hz). Validé : **50 Hz byte-identique** (EmuTOS fr + TOS 1.02 ; IRQ inchangé) ;
  60 Hz / mono rendu **byte-identique** avec un **Timer C (200 Hz) remis à l'échelle** de la
  trame raccourcie (374→310→262 IRQ/100 trames) ; batteries Z des diagnostics STE/MegaSTE
  toujours Pass.
- **Bordures visibles et lignes de la trame** : le Shifter rend un buffer **416×276** en basse résolution couleur
  (dimensions visibles d'Hatari : 48+320+48 px × 29+200+47 lignes, `conv_st.h` `NUM_VISIBLE_*`), l'écran actif 320×200
  **centré** (offset 48,29), bordures à la couleur du registre 0 ; la fenêtre GUI « Atari ST Screen » suit la
  résolution courante, aspect pixel ST respecté (basse rés ×2/×2 → 832×552). L'affichage actif commence à la
  scanline **63** (50 Hz) ou 34 (60/71 Hz) (port `VIDEO_START_HBL_*`) et le HBL est émis à **chaque** scanline
  (313/263/501) ; histogramme IRQ de référence 373/166/97 (Timer C/D/VBL).
  [Phases du portage](archive/IMPLEMENTED_RECITS_COEUR_VIDEO.md#bordures--phases-du-portage).

## Interruptions (MFP 68901)

### Chaîne d'IRQ et IACK

- IER/IPR/IMR/ISR + registre vecteur, modes auto et software-EOI.
- **Bascule software→automatique (VR bit3 1→0) efface les in-service ISRA/ISRB**
  (port `MFP_VectorReg_WriteByte`) : sinon un in-service resté posé bloquerait pour
  toujours les IRQ de priorité inférieure. EmuTOS (mode software-EOI, bit3=1) inchangé ;
  corrige les handlers/replays qui rebasculent en EOI automatique en cours de route.
- **Chaîne IRQ fine du 68901** (port `mfp.c` : `MFP_UpdateIRQ` / `MFP_InputOnChannel` /
  `MFP_ProcessIACK`) — trois latences réelles du circuit désormais modélisées :
  - **Délai IRQ→CPU de 4 cycles** (`MFP_IRQ_DELAY_TO_CPU`, mfp.c:375) : le signal IRQ
    levé au cycle T n'est visible du 68000 qu'à T+4. Signal interne daté (`irq_`/
    `irqTime_`) + événement `Scheduler::MFP_IRQ` armé à T+4 qui recalcule l'IPL en mode
    **COMMIT** (`Cpu68k::updateIplNow` → `NeostMoira::commitIpl` : broche + `reg.ipl` +
    CHECK_IRQ) — à une frontière d'instruction, délai écoulé, l'exception part AVANT
    l'instruction suivante comme `MFP_ProcessIRQ`. Sans le commit, le délai s'ajoutait
    au pipeline IPL fidèle de Moira (poll à l'instruction suivante) → ~1 instruction de
    latence en trop, et le test « **T4 Video Counter** » des diagnostics échouait
    (régression détectée puis re-validée : T Pass sur les 3 batteries).
  - **Chronologie multi-IRQ** (`Pending_Time[]`, mfp.c:963-1120) : chaque requête
    pendante est datée (`pendingTime_`) ; les requêtes d'une même fenêtre sont servies
    dans l'ordre d'ARRIVÉE (gate `pendingTimeMin_`), pas seulement par priorité. Les
    timers servis en retard par l'ordonnanceur sont **antidatés** de leur échéance
    réelle (`raiseAt(due)`, port `Interrupt_Delayed_Cycles`) → le délai de 4 cycles
    court depuis l'expiration matérielle, pas depuis le dispatch de l'émulateur.
  - **Ré-évaluation du vecteur à l'IACK** (`MFP_ProcessIACK`, mfp.c:812-857) : `iack()`
    recalcule le signal au cycle de lecture du vecteur (sous Moira, cycle-exact, ~12
    cycles après le début de l'exception) — une IRQ plus prioritaire survenue
    entre-temps remplace le vecteur ; plus rien de pendant → -1 (spurious). Une requête
    sur un canal désactivé EFFACE désormais son bit pendant (port `MFP_InputOnChannel`).
  Les écritures IER/IPR/IMR/ISR/VR ré-évaluent le signal au cycle d'écriture (port
  `MFP_UpdateIRQ_All`). Validation : batteries Z des 3 diagnostics (ST/STE/MegaSTE)
  Pass, timer IRQ retard max 130-140 cyc, boot/étalons inchangés.
  NB : l'« offset fin d'instruction » (`CycInt_AddRelativeInterruptWithOffset`) est déjà
  couvert : en mode CE Hatari date à `clock + currcycle` (cycles.c:315-321) = exactement
  `Scheduler::liveNow()` sous Moira (sous-instruction).
- **Reset matériel du MFP** (`Mfp::reset`, port de `MFP_Reset` mfp.c:519-569, appelé par
  `Machine::reset/hardReset` AVANT `cpu.reset()` comme `reset.c:77`) : remet à zéro GPIP/AER/DDR,
  IER/IPR/IMR/ISR, VR, les timers (mode/recharge/compteurs/backing store) et annule les échéances
  Scheduler → plus d'**IRQ Timer A / GPIP7 fantôme** survivant à un reset à chaud (Ctrl+reset)
  qui pouvait faire s'emballer/parasiter une musique chip. PRÉSERVE le moniteur, le flag son DMA
  et le bouclage (propriétés posées avant le reset) ; les lignes d'entrée des autres puces sont
  reforcées à la lecture du GPIP.
- **IACK vectorisé** : vecteur lu à l'IACK via `readIrqVector` (`Cpu68k.cpp`), qui rend `IrqMode::USER`, `AUTO` ou
  `SPURIOUS` (sans ça, IRQ auto-vectorisées, vecteurs MFP inutilisés).
- **VBL niveau 4 tiré en fin de trame** (port `Video_InterruptHandler_VBL`) : l'IRQ VBL est
  générée `VBL_VIDEO_CYCLE_OFFSET` cycles après la dernière ligne (64 STF / 68 STE = sommet
  de la trame, début du vblank), et non plus à la ligne 201 (~112 lignes / 57000 cyc trop
  tôt). Le handler VBL du jeu (base écran, palette, sprites) s'applique donc à la trame qui
  va s'afficher, comme sur le matériel. Boot EmuTOS/TOS atteint son écran normalement.
- **MFP VR** : bits2..0 réservés lus zéro et ignorés en écriture, y compris
  après chargement d’une ancienne valeur brute. Base du vecteur et mode S
  conservés ([B] MC68901 Fig. 3-2 p. 3-2, MC68HC901 § 4.1.3 p. 4-3 ; [D] MAME mc68901.cpp:641, 510 @ ce391499d37d,
  `REGISTER_VR`).

### Timers

- **Quartz maître au choix et phase des timers** (2026-11-12) : `--quartz`, `quartz=`, page Machine ;
  `--mfp-phase-seed` ; les deux sont portés par l'en-tête des états. Valeurs, effets et conversion des horloges :
  [Modèle d'horloge](../DEV.md#modèle-dhorloge-machinerunframe).
- **Modèle recharge/compteur des timers fidèle à Hatari** (port des
  `MFP_TimerXCtrl/Data_WriteByte` + `MFP_ReadTimer_AB/CD`) : écrire TxDR pendant qu'un
  délai court ne touche NI le compteur NI l'échéance (seule la RECHARGE change, appliquée
  au prochain rechargement) ; réécrire la même valeur de TxCR ne redate pas le timer ;
  arrêter un délai FIGE le compteur courant (relisible, et le timer REPREND de là si
  relancé sans réécrire TxDR ; 01 reste 01, sans la recharge anticipée d'Hatari, refusée
  [B] et contredite par ST Connexion — `docs/HATARI_DIVERGENCES.md`) ; un décompte déjà
  engagé par le prescaler (dernière horloge des timers) a lieu malgré l'arrêt, [D] RTL
  MiSTery : une impulsion marche→arrêt de 12 cycles peut décompter (routine de sauvegarde
  du MFP de ST Connexion, Punish Your Machine, débloquée le 2026-12-05) ; démarrer part
  du COMPTEUR (continuation), pas de la recharge. Lecture du compteur vivant : repli
  modulo la période quand l'échéance vient d'expirer mais n'est pas encore dispatchée
  (`Scheduler::rawCyclesUntil`, reste négatif sous-instruction) — le matériel a déjà
  rechargé, l'écrêtage à 0 rendait la valeur de recharge illisible. Débloque **Captain
  Blood** (le player musical réécrit TADR en boucle et compare au compteur vivant —
  l'ancien modèle redémarrait le timer à chaque écriture → boucle infinie, écran noir).
- **Timer C 200 Hz** (tic système), **Timer B event-count** (Display Enable, lignes
  visibles ; nécessaire à TOS 1.x), **Timer B mode délai** (TBCR 1-7, daté sur
  l'ordonnanceur — corrige « T0 MFP timer »). VBL niveau 4 auto-vectorisé, latché.
- **Position du tic Timer B dérivée du Display-Enable** (port `Video_TimerB_GetDefaultPos`) :
  compte les **fins** de ligne (`DE_end+24`) ou les **débuts** (`DE_start+24`) selon l'AER
  bit3 du MFP (jeux/démos type *Seven Gates of Jambala*), positions selon résolution (71 Hz)
  et fréquence (50 Hz = 400, 60 Hz = 396) — au lieu du cycle 400 figé. Défaut 50 Hz/fin
  inchangé (boot pixel-identique).
  Écrire AER3 recale immédiatement le prochain front sur la grille Glue :
  anciens fronts déjà échus servis avant mutation à leur date, nouveau front
  strictement futur sur la ligne courante, sinon ligne suivante. Un début déjà
  compté peut être suivi de la fin de la même ligne ; aucun tic rétroactif si
  le nouveau début est passé. Qualification TBCR et masquage vertical conservés.
- **Timers A/C/D mode délai** datés par le MFP (`Scheduler`). Backing-store timer/USART.
- **Replanification périodique anti-dérive** (port `PendingCyclesOver`) : un timer en mode
  délai se relance ancré sur l'**échéance servie** (`Scheduler::firingDue`) + période, et non
  sur l'horloge courante → le dépassement dû à la latence d'IRQ est absorbé, pas accumulé.
  Sans dérive sur les longues durées (timers musique haute fréquence) ; boot et histogramme
  d'IRQ inchangés (correction sous-trame).
- **Lecture du compteur vivant** des registres de données Timer A/B/C/D (`$FFFA1F/21/23/25`,
  port `MFP_ReadTimer_AB/CD`) : en mode délai actif on reconstruit le compteur décompté
  (`ceil(cycles_MFP_restants / prescaler)` via `Scheduler::cyclesUntil`) au lieu de renvoyer
  la valeur de recharge — indispensable aux boucles de délai qui pollent le compteur. Test
  *Timing* (STE Field Service Diag) Pass, boot byte-identique.
- **MFP** (2026-10-20) : tables de vérité puce nue du mode délai pour les quatre timers (prescalers
  /4, /16, /64, /200, donnée 0 = 256), conversion MFP→CPU au 1/256ᵉ de cycle.
- **MFP, event-count** (2026-11-03) : d'après la fiche MC68901 § 5.1.3, les canaux de I4/I3 répondent à TAI/TBI sur le front de l'AER ([B] MC68901 Advance Information, Motorola, janv. 1984, § 5.1.3 p. 5-3 et 5-4).
- **MFP, modes pulse des timers A/B** (2026-11-03) (TxCR 9-15), d'après la fiche MC68901 § 5.1.2 ([B] MC68901 Advance Information, Motorola, janv. 1984, p. 5-2 et 5-3, PDF p. 27 et 28) : TAI ou TBI
  autorise le comptage au niveau du bit d'AER, le compteur est figé hors impulsion, TxDR le charge
  à ce moment-là, et les canaux de I4/I3 répondent à TAI/TBI sur le front opposé. TBI suit le DE
  réel de chaque ligne affichée. Table de vérité `tests/mfp_pulse_logic.cpp`, et test machine entière
  dans `tests/machine_timer_b_aer_logic.cpp`. Aucun logiciel réel connu ne l'exerce.
- **MFP, chasses du 2026-11-12** : un timer en délai ne se relit jamais `$00` ni un cran trop tôt ([B] MC68901
  § 5.1.1) ; premier front juste au-delà de 130 h émulées. Récit : [archive du CHANGELOG 0.6](archive/CHANGELOG_0.6.md).

### GPIP

- **Lecture GPIP** honore le registre de direction (DDR) et le latch CPU.
- **Repos GPIP d'après le matériel (2026-10-20)** : bit 6 (RI, récepteur MC1489 à entrée
  ouverte) = 1 et bit 3 (GPU_DONE) = 1 sans blitter (pull-up R4) → `$FFFA01` au repos
  **$F9** sur ST, **$F1** sur Mega ST/STE/Mega STE (Hatari : $B1, artefact de reset).
  [B] Schémas 520ST, 1040ST, Mega ST et STE (U207) : CTS, DCD et RI passent par des récepteurs 1489 ; R4, 4,7 k au +5 V,
  seule sur I3 (schéma 520ST). [A] rapporté, pour la valeur seule : exxos, exxosforum t=3992 p. 49, 18 avril 2022,
  rouvert le 2027-01-01, « at $FFFA01 I get "233" as expected » (`$E9`), avec une carte ST536 ; la page ne nomme pas le modèle de ST.
  [D] Hatari mfp.c:523 @ f0736b24 pose GPIP à 0. Détail : `Mfp::gpipInput`.
  Sources et réserves : `docs/HATARI_DIVERGENCES.md`, rubriques « Écarts voulus » de chaque sous-système.
- **IRQ GPIP front-déclenchées réévaluées à l'écriture AER** (`$FFFA03`, port
  `MFP_GPIP_Update_Interrupt`) : état = GPIP ^ AER ; basculer le front actif (AER) alors
  qu'une ligne d'entrée est déjà au niveau correspondant lève le canal — même sans
  transition de la ligne (cas réel des démos « M »/« Realtime » : `bset/bclr #0,$FFFA03`).
  Gaté IER comme `MFP_InputOnChannel`. Boot + histogramme d'IRQ inchangés (TOS n'arme pas
  de front actif au boot).
- Chaînage des lignes : **I3** blitter, **I4** ACIA (clavier+MIDI en OU câblé), **I5** FDC,
  **I7** son DMA XSINT (moniteur XOR XSINT).
- **GPIP7 et XSINT** : détection de front après composition moniteur, son DMA
  et bouton Multiface. Bouton maintenant la pin basse : aucune IRQ XSINT parasite ;
  DDR/AER et transitions après relâchement préservés.

### USART et RS-232

- **Port série RS-232 / USART MFP** : RSR/UDR, IRQ RxFull (12)/TxEmpty (10)/RxErr (11)/
  TxErr (9), lignes RTS→CTS (GPIP2)/DTR→DCD (GPIP1)/RI (GPIP6) via PSG port A.
- **USART RX cadencée selon UCR** : longueur de données, parité et stops
  déterminent la durée du caractère. Le reste fractionnaire conserve la cadence
  à long terme ; les callbacks tardifs ne réancrent pas le flux. Phase sauvegardée,
  reconfiguration effective au caractère suivant. Les mots RX hôtes de 5..8 bits
  sont alignés à droite, bits inutilisés à zéro ; largeur mémorisée au départ
  du caractère et sauvegardée. RE=0 efface RSR/BF/overrun et conserve les
  données ; UDR restitue le dernier octet RX même vide, indépendamment de TX.
  Les écritures RSR ne changent que RE/SS, plus F/S en mode synchrone ;
  les bits de statut matériel sont préservés.
  Les IRQ MFP pendantes restent acquittées séparément.
  **USART synchrone, mots alignés**. [B] Motorola MC68901, janvier 1984
  (`5441a092…`), § 6.1.2 et fig. 6-2, p. 6-2 à 6-3. En émission et en réception,
  ST=00 donne 5 à 8 bits de données et la parité éventuelle, sans start ni stop.
  CLK choisit /1 ou /16 avec le timer D. [B] SGS-Thomson MK68901, décembre 1988
  (`8a032fa1…`), p. 15-16. En recherche, le premier mot égal à SCR pose F/S
  et interrompt via RXERR (RXFULL à défaut), sans charger UDR. Ensuite M
  reflète le dernier mot transféré. Un mot filtré ne provoque ni BF ni OE.
  [F] NeoST conserve F/S après une donnée et filtre si SS=1, comme le décrit
  SGS pour SS. Motorola fig. 6-3 p. 6-5 inverse SS et indique aussi un effacement
  de F/S sur différence. Pour trancher, envoyer deux SCR puis deux données
  distinctes avec chaque valeur de SS et [relever RSR, IPRA et UDR](MFP_SYNC_MEASUREMENT.md) après chaque mot.
  Le transport par octets compare seulement les données.
  [B] MC68901 § 6.3 p. 6-6 et MK68901 p. 17-18. Quand le dernier mot sort
  sans successeur, le MFP répète SCR. Chaque remplissage reprend la valeur
  de SCR sans recréer BE ou UE. Une écriture UDR attend la fin du mot en vol.
  Le format 106 conserve ce mot pour les deux MFP du TT comme pour le MFP du ST.
  **Overrun RX différé** : octet plein conservé ; OE/RXERR publiés seulement
  après lecture UDR. Lecture RSR préalable sans effet sur l’erreur en attente ;
  après publication, réception bloquée jusqu’à lecture RSR ([B] MC68901 Fig. 6-3 p. 6-4, MC68HC901 § 7.2.2 p. 7-5 ;
  [D] MAME mc68901.cpp:1157-1192 @ ce391499d37d).
  Deux étapes préservées par les sauvegardes v44. RXFULL garde la date du stop
  même au dispatch tardif ; RXERR prend la date de l’accès UDR.
  **Bouclage interne TSR H/L=11** : les caractères TX achevés alimentent
  RX sans prise de test externe ; entrée SI/horloge RC hôte ignorées dans
  ce mode. Prise externe et boucle interne ne doublent pas les données ; RE
  reste honoré et SO reste observable par le sink. Mode déjà sérialisé dans
  TSR, sans nouveau champ. Modèle par octet, sans reconstruction des bits lors
  d’une commutation H/L en pleine trame (Motorola §2.10/§7.3.2, MAME).
- **USART TX cadencée** : TDR/TSR distincts, attente écrasable, Buffer Empty
  au chargement TSR, sortie/bouclage en fin de caractère. IRQ TXEMPTY et
  underrun/EOT distincts ; TE coupé laisse finir le caractère actif. Format UCR,
  phase fractionnaire et sauvegarde. END et auto-turnaround sont immédiats
  lors d’un arrêt au repos, différés à la fin du caractère en vol ; RX et TDR
  sont conservés. IRQ END seulement sur nouveau front ; le callback hôte d’octet n’a pas de timestamp.
  Le bit BREAK ne bloque que l’asynchrone (MC68901UM §7.3.2). En mode
  synchrone, il ne retient plus le TDR et ne supprime plus UE ; changer
  UCR libère le TDR si B devient inopérant. **BREAK asynchrone** : TXERR à
  chaque frontière de caractère lorsque UE et IPR TXERR le permettent, sans
  livrer d’octet au sink ni au récepteur. TSR et BE préexistants préservés,
  TDR retenu. TE coupé termine l’intervalle avant END/AT, sans stop de fin.
  Reprise activée après un stop modélisé d’une période TX, puis TDR ou UE si
  vide. La durée de ce stop est une déduction du manuel MC68HC901 p.7-8,
  avec ancrage MMIO ; la phase du premier front TC et l’onde restent abstraites ([F] ; [B] MC68901 § 6.3 p. 6-6 et
  MC68HC901 p. 7-8 nomment le « end-of-break stop bit » sans sa durée ; à trancher par une capture de SO).
- **Config effective de l'USART** (`Mfp::updateSerialConfig`, port de `rs232.c`
  `RS232_SetBaudRateFromTimerD` + `RS232_HandleUCR`) : bauds dérivés du Timer D
  (2.4576 MHz, sortie ÷2, UCR /1 ou /16 ; maximum 307200 bauds),
  sans arrondis tty hôte. TX/RX utilisent le rapport matériel exact, sans tronquer
  les débits non entiers ; la fraction survit aux changements de débit. Le débit
  exposé par `serialBaud()` reste entier et informatif. Format depuis l’UCR (taille bits 5-6, parité bits 1-2,
  stops bits 3-4). Recalculée à chaque écriture UCR/TDDR/TCDCR, exposée
  (`serialBaud()`/`serialUcr()`) et JOURNALISÉE au changement — au boot on voit
  EmuTOS/TOS négocier `9600 bauds, 8N1`. NeoST cadence les caractères
  TX et RX sur cette base dans les deux modes.
- Restes ouverts de l'USART (réacquisition en milieu de caractère, recherche SCR au bit près, parité du fil,
  premier front TC, synchro et forme d'onde BREAK) : [TODO § 3.2](../TODO.md#32-mfp-68901).

### USART et MFP : correspondance des manuels Motorola et de MAME avec le code

Lignes du modèle de l'USART et du MFP établies sur les manuels Motorola et sur MAME, sans fonction d'Hatari en regard
(retirées de la table de [HATARI_MAPPING.md](HATARI_MAPPING.md)). Écarts voulus : `docs/HATARI_DIVERGENCES.md` § 1,
« Écarts voulus — USART ».

| Référence | NeoST | Statut | Note |
|---|---|---|---|
| MC68HC901 §7.3.2/p.7-8, MAME mc68901 tx_clock | `Mfp::startSerialTx/advanceSerialTx/write8` | porté avec limites | B asynchrone seulement ; intervalles BREAK sans données, TXERR si UE/IPR libres, fin TE à la frontière sans stop. Reprise par stop d’une période TX déduit ; phase TC initiale et onde abstraites. Séquence v40. |
| MC68901UM §7.3.2, MAME `tx_clock` | `Mfp::finishSerialTx` | porté | END/AT immédiats au repos, différés en vol ; activation RE sans perdre RDR/TDR, IRQ sur nouveau front uniquement. |
| MC68901UM §7.2.2/7.3.2, MAME `REGISTER_RSR/REGISTER_TSR` | `Mfp::write8` | porté | RE/SS contrôlables, F/S en synchrone uniquement ; statuts matériels préservés. Droits TSR revérifiés. |
| Motorola MC68HC901UM §2.10/§7.3.2, MAME rc_w/tc_w | `Mfp::internalSerialLoopback/onSerialRxEvent/onSerialTxEvent` | porté au transport d’octets | TSR H/L=11 route TX→RX, ignore SI/RC hôte ; RE conservé, pas de double livraison avec la fixture. Commutation en pleine trame sans décodage bit. Archive v44 inchangée. |
| Motorola MC68HC901UM §7.2.2 p.7-5, MAME USART RX | `Mfp::onSerialRxEvent/read8` | corrigé selon primaire | RXFULL datée à l’échéance série ; overrun invisible avant UDR, OE/RXERR publiés à cette lecture puis réception bloquée jusqu’à RSR. Étape en attente sauvée v44. |
| Motorola MC68HC901UM §4.1.3, MAME REGISTER_VR | `Mfp::read8/write8` | corrigé selon primaire | VR bits2..0 réservés lus zéro et non mémorisés à l’écriture ; base vectorielle et S conservés. Lecture d’une ancienne archive brute aussi masquée, layout v44 inchangé. |

## Clavier, souris, joystick (ACIA 6850 / IKBD HD6301)

### IKBD HD6301

- **Clavier avec ROM, HD6301V1**. [B] Hitachi, Handbook 1989 (`dbee534e…`).
  Les [dix contrôles des registres](HD6301_REGISTRES.md) couvrent le contrôle
  de RAM, les accès au compteur au cycle E, la comparaison et P21, les erreurs
  de réception, les quatre diviseurs internes et le réveil série. Le format 107
  reprend une écriture du compteur interrompue entre ses deux octets. Il ajoute au bloc optionnel du clavier
  le contrôle de RAM, la valeur haute en attente, son indicateur de validité et l’inhibition du comparateur.
  À la reprise d'un ancien format, la RAM est activée sans écriture ni inhibition en attente.
- **Puces série, chasse aux P3 (2026-11-12)** — **`$19` selon la ROM** : anti-rebond $F681/$F186 (4/9 tics de
  1 ms), prédiviseur de 100 ms par axe chargé à l'appui → dixième = 101 ms, compteurs RX/TX/VX, bascule sans
  émission si TX=0, directions opposées ignorées ; évaluation aux tics OCF et aux changements de l'hôte.
  **Liaison CPU→IKBD** : formats CR4..2 émis bit à bit au /64, format relu à chaque bit ; erreur de trame selon
  le gestionnaire ROM $FF40 (WU, TIE coupé, commande avortée et paramètres jetés), réception ignorée jusqu'à
  dix « 1 », reprise au tic suivant ; BREAK ≥ ~205 ms → reset IKBD et `$F1`. /16 et /1 : repli d'un bit de 1024
  cycles. **USART MFP** : BREAK reçu en bouclage (mot nul + B, un seul mot par BREAK, IRQ de fin de BREAK).
  [B] MK68901 p. 16. Si OE est déjà visible, B se lève sans remplacer UDR.
  Le début et la fin passent par RXERR ou, si ce canal est désactivé, par RXFULL.
  **SCC** : un caractère nul dans la FIFO à la fin d'un BREAK bouclé.
- **Analyseur de commandes multi-octets** (table de longueurs + buffer d'accumulation).
- **Tampon de sortie IKBD borné à 1024 octets** (port `IKBD_OutputBuffer_CheckFreeCount`,
  SIZE_KEYBOARD_BUFFER) : chaque émetteur de paquet (souris/clavier/joystick) teste la place
  AVANT son 1er octet → paquet jeté ENTIER si plein (jamais de demi-paquet) ; `pushRx` borne
  en dernier ressort les octets isolés (réponses de commande, quirks). Reproduit la saturation
  du vrai HD6301 (vieux paquets perdus, pas de retard qui s'accumule) et borne la mémoire.
  [D] Hatari includes/ikbd.h:44 et ikbd.c:946-951 @ 36a8acf0. Écart : 1 024 est la taille d'Hatari, pas celle de la puce ;
  la ROM du HD6301V1 n'a que 21 octets ([C] `$F11B`, `$FD34`), appliqués par `Ikbd::rxFree`.
  Hors saturation : comportement strictement identique (boots pixel-identiques).
- Souris **relative** (paquets `$F8`|boutons + Δx/Δy) **et absolue** (`$09`/`$0D`/`$0E`).
  Port fidèle de `IKBD_SendRelMousePacket` : **seuil d'émission** (`$0B`), **échelle** absolue
  (`$0C`), **signe d'axe Y** (`$0F`/`$10`), drain des gros Δ en plusieurs paquets, et émission
  **sur changement de bouton SANS mouvement** (détection de front — boutons de jeu type Vroom).
  Défauts de reset (REL, seuils 1, axe Y haut) remis sur `$80,$01`.
- **MouseAction `$07`** (`IKBD_SendOnMouseAction`) : boutons remontés comme scancodes touche
  (`$74`/`$75`, bit2) et/ou position absolue reportée à l'appui/relâchement (bits 0/1) ;
  **mode curseur-clavier `$0A`** (`IKBD_SendCursorMousePacket`) : Δ souris converti en flèches
  (72/80/75/77) ; **DisableMouse `$12`** (mode OFF).
- **Horloge interne IKBD `$1B`/`$1C`** (`IKBD_UpdateClockOnVBL`) : 6 octets BCD avancés d'une
  seconde par trame cumulée, propagation/retenue + bissextile fidèles à la ROM HD6301. À la mise
  sous tension elle vaut zéro et reste arrêtée (mois 0) jusqu'au premier `$1B`, comme la ROM
  ($F000-$F009) et Hatari : plus d'heure de l'hôte (0.7.9 ; elle laissait `$39`, la barre
  d'espace, dans le RDR de l'ACIA quand EmuTOS lisait l'horloge à 39 s).
- **Joystick** : auto-report (`$14`), stop (`$15`), monitoring (`$17`) ;
  `$18` (feu échantillonné en continu) et `$19` (joystick 0 en touches fléchées, anti-rebond et
  répétitions de la ROM $FA21-$F87E, manche et feu pris au repos à l'entrée) ; `$99` rend l'état du mode.
  Interrogation `$16` → `$FD,joy0,joy1` (les DEUX ports bruts, sans couper le port 0 — comme
  `IKBD_Cmd_ReturnJoystick`).
- **Duplication feu joystick ↔ boutons souris** (`IKBD_DuplicateMouseFireButtons`) : sur le
  vrai IKBD ce sont les MÊMES lignes. Souris coupée → boutons souris émis comme feux
  joystick (`$FE`/`$FF` bit7) ; souris active → le feu du joystick 1 est RETIRÉ du paquet
  joystick et remonte comme **bouton droit** dans le paquet souris (Big Run, et le bouton
  de feu de _Magic Pockets_ qui restait muet).
- **`$14` coupe la souris** (comme `IKBD_Cmd_ReturnJoystickAuto`), avec les quirks de la
  **fenêtre de reset** portés d'Hatari : `$08`+`$14` (Barbarian), `$12`+`$14` (Hammerfist)
  et `$12`+`$1A` (`IKBD_CheckResetDisableBug`) ré-activent souris ET joystick ensemble
  — le port 0 reste alors branché en souris relative.
- **PAUSE OUTPUT `$13` / RESUME `$11`** : gèle la livraison IKBD → ACIA jusqu'à la
  prochaine commande valide ; ignoré pendant la fenêtre de reset (loader de Just Bugging).
- **Commandes de rapport `$87-$9A`** (`IKBD_Cmd_Report*`) : réponse `$F6` + 7 octets d'état
  (mode souris, seuils, échelle, axe Y, disponibilité souris/joystick…).
- **Position absolue interne mise à jour dans TOUS les modes souris**
  (`IKBD_UpdateInternalMousePosition`) + bornes/position remises aux défauts sur reset.
- **Réponses IKBD** (2026-10-18) : attente firmware globale, puis transmission série ; valeurs
  centrales déterministes des plages Hatari, quantifiées à 1024 cycles par bit.
  Horloge, joysticks, position absolue, rapports et réponse Froggies sont couverts.
  Le transit CPU→IKBD
  utilise TDR/TSR, avec TDRE au chargement TSR et commande reçue au bit de stop
  (/64 8N1). Le break suspend
  les départs en conservant le TDR ; le TSR engagé se termine normalement.
  Les départs TX ordinaires /64 8N1 et la reprise BREAK conservent la phase
  du dernier changement de diviseur CR. Un TDR en attente est recalé si ce
  diviseur change ; le TSR engagé garde son stop mémorisé.
  Les échéances TX franchies sont traitées avant les écritures MMIO ; un
  caractère engagé ne peut plus être annulé rétroactivement par BREAK.
  La ligne break physique et ses erreurs de trame restent hors modèle.
  PAUSE $13 retient les prochains départs SCI ; l’unique octet déjà engagé
  finit normalement. Boot ROM conserve cet octet, reset matériel l’annule.
  Le registre SCI et le RDR ACIA sont distincts des 1024 octets de la file
  firmware ; ils ne réduisent pas sa capacité. Les archives au-delà de cette
  capacité sont refusées avant le chargement de la file.
- **Monitoring joystick $17** (2026-10-18) : période demandée en centièmes de seconde,
  indépendante du VBL et de la vitesse CPU, avec sauvegarde de la phase.
- **Autosend IKBD** (2026-10-18) : scrutation toutes les 150000 cycles bus, indépendante du VBL ;
  reset répété préserve l’échéance. $17 remplace la cadence commune jusqu’au
  boot ROM ; MouseAction et position absolue précèdent le monitoring joystick.
- **IKBD** (2026-10-20) : `$09` remet à zéro la position absolue ; `$88` souris coupée rend 8 octets ;
  `$9A` distingue `$15` de `$1A` ; `$17` sous `$13` ne met rien en file. GPIP3 relâché au
  reset du blitter.
- **IKBD** (2026-10-22) : touche tenue au reset ; interruptions 1 ms dans l'échantillonnage `$18`.
- **IKBD d'après la ROM 6301** (2026-10-22) : port 0 partagé souris/joystick (`$14`, `$15`, `$17`, `$18`,
  `$19`), disponibilité `$92` = bit 7 de l'octet de mode, fin de surveillance `$17` sur
  commande souris. [C] ROM du HD6301V1 (désassemblage MiSTery ikbd/rom/IKBD.ASM @ a00deb5b) : `$FA47`, `$FA12` (`$18`),
  `$FA21` (`$19`), `$FBAF` (port 0 rendu à la souris), `$FC59-$FCFB` (rapports).
- **IKBD, seconde passe sur la ROM** (2026-10-22) : fenêtre de reset, tampon de 21 octets, PAUSE,
  souris absolue (`$09`, `$0D`, `$0E`), `$16`/`$1A`/`$94`, modes `$18` et `$19`. [C] même ROM : `$F11B` et `$FD34`
  (tampon), `$F9AF` (PAUSE), `$FACB`, `$FB39`, `$FB5F` (souris absolue), `$FA41` (`$1A`), `$FA12`, `$FA21`.
- Restes ouverts de la liaison série (phase SCI sortante, diviseurs /16 et /1 côté CPU→IKBD, PE/FE hors 8N1) :
  [TODO § 3.6](../TODO.md#36-clavier--ikbd-hd6301-acia-6850-midi).

### ACIA clavier

- ACIA clavier + file de scancodes ; mapping GLFW → scancodes ST. Ligne **GPIP4** câblée
  sur RDRF de l'ACIA. **Réponse de reset IKBD différée** (`$F1` ~502000 cyc après `$80,$01`).
- **IRQ clavier datée aux événements série** : transfert TDR→TSR et stop RX
  conservent leur cycle au GPIP4, même servis en retard ou rattrapés avant un
  accès CR/TDR. Délai MFP de quatre cycles, AER/DDR et OU câblé MIDI préservés.
  Accès CR/RDR datés au cycle CPU courant ; format des sauvegardes inchangé.
- **Livraison série IKBD → ACIA cadencée** (`Scheduler::IKBD_RX`, 10267 cycles par octet = 10 bits
  à 7812,5 bauds, la cadence du SCI d'Hatari ; [B] HD6301/HD6303 Series Handbook, Hitachi 1989, sha256 dbee534e…, table
  2-6-1 p. 153 : E÷128 à 4 MHz, 128 µs par bit ; quartz Y1 de 4 MHz : clavier Mega ST C100264 rév. 2 ; [D] Hatari
  ikbd.c:1035 @ f0736b24 compte 1 024 cycles par bit) : un octet de la file ne lève RDRF/IRQ qu'à
  son tour, le suivant ~1,28 ms plus tard indépendamment de la lecture du RDR. **Corrige les axes souris « tournés de
  90° » de _Vroom_** (TODO historique) : le jeu identifie les octets du paquet `$F8,Δx,Δy`
  à leur cadence d'arrivée, pas à l'en-tête — la livraison instantanée des 3 octets lui
  faisait prendre Δy pour Δx (haut/bas braquait, gauche/droite accélérait). Diagnostiqué en
  comparant le flux consommé (`NEOST_DEBUG_ACIA`) au comportement d'`IKBD_Send_Byte_Delay`/
  SCI ; validé en course headless (`--mouse-at`) : gauche/droite braquent, haut/bas non.
  Boots EmuTOS/TOS 1.04/2.06 + drag GEM pixel-identiques, diag ST inchangé.
- **RDR persistant** : relire `$FFFC02` sans nouvel octet renvoie le DERNIER octet reçu
  (cf. `acia.c:ACIA_Read_RDR`), plus `$00`.
- **Reset matériel clavier** : CR/SR/RDR, erreurs, TDR/TSR et causes IRQ ACIA
  conservés ; SCI sortant réinitialisé séparément, puis boot ROM. IRQ republiée
  après reset MFP. Transit CPU→SCI /64 8N1 reconstruit par bits après reset :
  horloge réancrée, détection start dans le fragment, données/stop et bits de
  repos, même lorsque la réception empiète sur le caractère suivant.
- **Overrun récepteur (bit OVRN, `$20` du SR)** — port de `acia.c` (`ACIA_Clock_RX`
  état STOP_BIT + `ACIA_Read_RDR`/`SR_Read`) : le SCI de l'IKBD livre EN CONTINU
  (10267 cycles par octet), que le CPU lise ou non — un octet qui arrive RDR plein est
  **PERDU** (RDR conserve l'ancien) et `rxOverrun_` reste pendant (la cause d'IRQ RX
  reste active, comme `RX_Overrun` dans `ACIA_UpdateIRQ`). Le bit **OVRN** ne se pose
  qu'à la **lecture de RDR** (pas au moment de la perte) où RDRF reste lu à 1 et l'IRQ tenue ; la lecture suivante de RDR acquitte
  ([B] HD6850, Hitachi U70, 1985, p. 514 ; depuis le 2026-12-26). Master reset ACIA (`CR` bits 0-1 = 11) efface RDRF/OVRN sans
  toucher la file IKBD (elle vit côté 6301). Avant : NeoST RETENAIT l'octet suivant
  jusqu'à la lecture de RDR (flow-control irréaliste ; ancien item « SR n'expose pas
  overrun » du TODO, soldé par cette entrée). FE/PE restent à 0 : la liaison émulée ne produit ni erreur de trame ni
  de parité ; DCD/CTS à la masse sur l'ST.
- **Initialisation ACIA clavier** (2026-10-18) : sorties firmware ignorées avant programmation
  effective du diviseur, y compris leur délai global ; état conservé aux resets
  et sauvegardé.
- **ACIA/IKBD, chasses du 2026-11-12** : octet écrit sous master reset jeté ; statut IKBD rattrapé avant lecture.
  Récit : [archive du CHANGELOG 0.6](archive/CHANGELOG_0.6.md).

### MIDI

- **ACIA MIDI — réception 6850** : un seul RDR pour un caractère achevé.
  Le suivant est perdu si RDRF est encore armé ; l’overrun devient visible à la
  lecture de RDR, puis la lecture suivante l’acquitte. RDR conserve le dernier caractère reçu,
  même à vide ou après master reset ; le reset efface RDRF et les erreurs.
  File hôte et registre à décalage ne créent pas de deuxième caractère lisible.
- **Émission ACIA MIDI cadencée** (`$FFFC04/06`) : un TDR et un TSR,
  TDRE au chargement du TSR (256 cycles si libre), sortie du caractère au stop
  (2560 cycles en /16 8N1). Un TDR occupé est écrasé par une écriture prématurée ;
  le TSR reste intact. IRQ TX sous TIE, scrutation sans TIE. Puits hôte/réseau
  datés à l’échéance série et bouclage différé. Phase et octets sauvegardés.
  TX respecte les huit formats CR2..4 (7/8 données, parité, 1/2 stops) et les
  diviseurs /1, /16, /64 (16/256/1024 cycles par bit). Les [changements de format](MC6850_MIDI.md)
  touchent les bits à venir. Le format v111 garde D7 ouvert aux changements de largeur et
  conserve PE avec le caractère reçu.
  BREAK retient le TDR, laisse finir le TSR et reprend au front sélectionné.
  Ce front conserve l’ancrage du dernier changement de diviseur CR, même
  après restauration. Changer le diviseur pendant le TSR recadence les fronts
  restants sans rejouer les bits émis. Le chargement TDR au repos
  suit désormais le prochain front de la phase CR, sans moteur de bits physiques.
  Source RX hôte toujours à 31250 bauds 8N1 (erreurs physiques et BREAK externe :
  [TODO § 3.6](../TODO.md#36-clavier--ikbd-hd6301-acia-6850-midi)). RX suit un seul RDR
  avec overrun différé et acquittement à la seconde lecture de RDR.
- **IRQ MIDI datées** : chargement TDR→TSR, fin RX hôte et retour de
  bouclage conservent leur échéance série jusqu’au front GPIP4 du MFP, même
  si le callback est servi en retard. Détecteur AER/DDR, ligne partagée clavier
  et délai de quatre cycles inchangés ; CR et RDR restent datés de l’accès.
- **MIDI** (`MidiAcia`, `$FFFC04/06`) : IRQ canal 6 (RX/TX), TDRE cadencé à 31250 bauds ; fiche de bouclage OUT→IN **optionnelle** (`--loopback`, menu Machine, `midi_loopback=`), **débranchée par défaut** depuis le 2026-08-21 (Cubase/MROS + Thru = larsen sinon).
  Validé par l'étalon `tools/run_midi_sequencer.py` (2026-08-23) : Cubase Lite importe un SMF et le joue, `--midi-dump` journalise le MIDI OUT daté au cycle, `tools/midi_compare.py` confronte notes/vélocités/durées/pédale/tempo au fichier (pente 1,001, gigue σ ≈ 1 ms).

### Joypads STE

- **Joypads STE COMPLETS + DIP MegaSTE** (`$FF9200-$FF9223`, port fidèle `joy.c` /
  `ioMemTabSTE.c`) : le stub « valeurs au repos » est remplacé par un vrai module
  `StePads` (`src/io/StePads.hpp`, membre `Bus::stePads`) — **multiplexage** par le
  latch de sélection `$FF9202` (nibble bas = pad A, haut = pad B, ligne active à 0),
  **boutons feu** `$FF9201` (feu A pad A → bit1, pad B → bit3), **directions** lues en
  `$FF9202` (`~dir`, nibble par pad), paddles `$FF9211-17` au neutre `0x24`, lightpen
  `$FF9220/22` à `0x0000`. **DIP MegaSTE** octet haut de `$FF9200` = `0xBF` (logique
  inversée : switch 7 ON → lecteur HD 1.44 monté, switch 8 OFF → son DMA actif, fidèle
  `IoMemTabMegaSTE_DIPSwitches_Read`) ; STE simple → `0xFF`. Depuis le
  2026-11-11, **rien n'est branché par défaut** sur les DB15 (lignes au repos, comme un STE
  sans joypad et comme Hatari) ; `--ste-pads`, `ste_pads=1` ou la page Joystick y recopient
  l'état des joysticks ST (pad A = port 1 « jeux », pad B = port 0). Validé : glue self-test 19/19, boots STE/MegaSTE propres,
  `--joy 0x88` maintenu sans faute parasite.
- **Joypads STE — finitions** (port `joy.c`) : **bus error sur accès OCTET** de
  `$FF9200` (adresse paire seulement, lecture ET écriture — `$FF9201` reste lisible
  en octet) et des mots lightpen `$FF9220/22` en lecture (écritures ignorées sans
  faute, `IoMem_WriteWithoutInterception`) — déclenchée par le périphérique comme le
  FDC `$FF8604` octet. **Paddles analogiques réels** (`StePads::readAnalog`, port
  `Joy_GetStickAnalogData`) : plage `$04`-`$43` (neutre `$24`), axes manette hôte
  (stick gauche GLFW, conversion REALSTICK exacte `MIN + (upos>>8)/4`) avec REPLI
  numérique façon « mode clavier » Hatari (gauche/haut → `$04`, droite/bas → `$43`).
  [D] La plage et le repli viennent d'Hatari. [B] Schéma STE C300780-001 rév. A f. 5 et ST-4081 f. 31-32 : chaque
  axe est un monostable LM556, chronométré par un compteur de 8 bits à 500 kHz qui relance l'impulsion à chaque tour.
  Un joystick numérique n'y touche pas : le repli est une commodité, pas le comportement de la carte.
  Lightpen : non supporté (0 + bus error octet), fidèle à Hatari. Validé par mini-ROM
  (3 fautes attendues prises, `$FF9201`/mot sans faute, paddle `$24`→`$43` sous
  `--joy 0x08`) + étalons inchangés.
- **Pads STE** (2026-10-22) : validation de la sélection (JOYWE) d'après la netlist ([B] ST-4081, ST4081S.PDF sha256 935c4dd9, feuille 10, portes PA004, PA007, PA008 et PA012).

### Clavier et souris de l'hôte, traces et pilotage

- **Souris Desktop sans capture** (2026-10-19) : option Input persistée
  (`desktop_mouse=1`). Coordonnées de l'image converties avec UV, bordures,
  résolution, zoom et courbure CRT ; retour de position GEM pour réaligner
  le curseur à la réentrée. Paquets IKBD normaux, un seul en attente ; clics
  ordonnés à leur position, relâchement hors image et annulation à la perte
  de focus. Repérage unique du tableau ABI Line-A en RAM, cache revalidé ;
  aucune adresse spécifique à une ROM ni écriture directe de ses variables.
  Mode destiné au pilote GEM standard ; capture relative toujours disponible.
  Menu **Configuration → Input → Desktop mouse (GEM, no capture)**. La position hôte est convertie vers l'écran
  GEM selon le cadrage réel, puis le pilote GEM reçoit des paquets relatifs IKBD jusqu'à alignement ; aucun
  registre invité n'est modifié directement. Les clics sont mis en file à leur position ; relâchements hors image
  transmis, boutons libérés à la perte de focus. Le mode relatif capturé reste accessible par molette/Ctrl+Alt+G.
  Le repérage du tableau suit l'ABI documentée par les sources EmuTOS
  [`lineavars.S`](https://github.com/emutos/emutos/blob/master/bios/lineavars.S)
  et [`vdi_asm.S`](https://github.com/emutos/emutos/blob/master/vdi/vdi_asm.S).
- **Keymap international (layouts TOS FR/UK/DE…)** — port du mapping SYMBOLIQUE de
  Hatari `sdl/keymap.c` dans le GUI : une touche imprimable est traduite par le
  CARACTÈRE qu'elle produit sur la disposition HÔTE (`glfwGetKeyName`, UTF-8 décodé)
  via la table par défaut + surcharges par PAYS du TOS chargé (US/DE/FR/UK —
  `Keymap_SetCountry`, pays lu dans l'en-tête ROM `os_conf $1C >> 1`, re-détecté à
  chaque changement de ROM ; 127 = EmuTOS multilangue → défaut). Un hôte AZERTY sous
  TOS FR tape « a » → scancode `$10`, un hôte QWERTY sous TOS FR obtient aussi les
  bons caractères. Touches non imprimables (Entrée, flèches, F1-F10, pavé, modifs) :
  mapping positionnel inchangé. **Autorepeat** : déjà conforme — `GLFW_REPEAT` ignoré,
  c'est le TOS qui répète (l'IKBD n'émet qu'un make par appui), comme Hatari. Pays
  vérifié sur les 40 ROMs du dépôt (FR/UK/DE/ES/IT/US/multilangue corrects).
- Frontend : **relâchements de touche toujours transmis** au ST si l'appui l'a été (une
  touche n'est plus « collée » quand ImGui prend le focus entre make et break) ; mapping
  clavier complété façon Hatari (`sdl/keymap.c`) : **pavé numérique**, Help (Impr. écran),
  Undo (Fin), `(`/`)` (PgUp/PgDn).
- **Fenêtre Keyboard** (*Devices → Keyboard*, 2026-12-08) : clavier du 520/1040 ST dessiné
  depuis `src/gui/StKeyboardLayout`, les 95 touches de la matrice de l'IKBD dont F1-F10,
  « \ » et la touche ISO `$60` ; Shift, Control et Alternate collants. Légendes
  du TOS chargé (ci-dessous). [C] EmuTOS `bios/ikbd.c`, `bios/keyb_us.h` @ `65582fa6` ; [E] géométrie.
- **Langue du TOS** (2026-12-28, `core/TosLanguage`, `gui/LanguageMenu`) : menu à droite du modèle. Il change d'image, ou écrit
  les octets 20 et 21 de la NVRAM (TOS 4, EmuTOS 512 Ko sur TT et Falcon). La fenêtre Keyboard lit ses légendes dans les tables de
  la ROM, celles que désigne le triplet `Keytbl` en RAM. `tests/tos_language_logic.cpp` frappe chaque touche des neuf EmuTOS et
  compare au caractère rendu par `Bconin` ; même essai passé hors dépôt sur les TOS 1.00 à 4.04.
  Le clavier virtuel de RetroArch, et le clavier physique sur le bureau, le web et Android, suivent la même table en service.
  [C] TOS 4.00 traduit ses menus mais garde la table américaine. TOS 4.02 et 4.04 suivent la NVRAM. TOS 4.04 a des menus
  anglais pour le suédois et les deux suisses, dont seul le clavier change.
- Traces : `NEOST_KBD_TRACE=1`, `NEOST_DEBUG_IKBD=1`, `NEOST_DEBUG_ACIA=1` →
  [Traces clavier, ACIA et MIDI](../DEV.md#traces-clavier-acia-et-midi).
- Pilotage daté du headless : `--mouse-at N "SCRIPT"`, `--joy-script N "SCRIPT"`, `--joy-script-file N FICHIER`. Le
  script joystick compile vers **un masque par trame** (`src/util/JoyScript.hpp`, couvert par `neost-selftest`) ;
  les combinaisons `[UF]`/`[DL]` expriment feu + direction (le tir et la dynamite de Rick Dangerous) ; total borné à
  10 M de trames ; un script fautif est refusé avant le boot. Grammaire :
  [Options et pilotage daté](../DEV.md#options-et-pilotage-daté).

### MIDI de l'hôte : synthés, appareils, MTC

- **MIDI de l'hôte : synthés, appareils, MTC** (`audio/MidiOutHost`, `audio/MidiInHost`, `audio/MidiWinmm.hpp`,
  `audio/Mt32Synth`, `audio/GmSynth`). Réglages, clés et profils d'appareil :
  [Appareils MIDI de l'hôte](EXTENSIONS.md#appareils-midi-de-lhôte--le-câble-din-du-st-vers-du-vrai-matériel).
  **Sorties hôte** (GUI, 2026-08-21) : synthé GM intégré, port virtuel « NeoST MIDI OUT »
  (CoreMIDI sous macOS, séquenceur ALSA sous Linux) — livraison **horodatée** (cycle ST →
  heure réelle de la trame + 30 ms, thread dédié : gigue mesurée ±60 ms → nulle) — et
  **Roland MT-32/CM-32L** via libmt32emu (Munt 2.8.3, **vendorisé** dans `extern/mt32emu`
  et lié en statique — plus de paquet système à installer ; ROM Roland à fournir dans
  `roms/mt32/`), rendu dans la sortie audio avec événements datés à l'échantillon.
  **Synthé GM sur toutes les plateformes** depuis le 2026-08-30 : là où macOS a le
  DLSMusicDevice, Linux/Windows ont `audio/GmSynth` (**TinySoundFont vendorisé** dans
  `extern/tsf` + banque **TimGM6mb livrée** dans `roms/gm/`, remplaçable par
  `gm_soundfont=`), rendu daté à l'échantillon comme le MT-32, fader dédié page Sound,
  garde `neost-selftest` (banque livrée + datation mi-trame).
  **Appareils MIDI hôtes sur les TROIS plateformes** depuis le 2026-08-31 : le backend
  **winmm** (`audio/MidiWinmm.hpp`) donne à Windows les destinations matérielles ET les
  sources qu'avaient déjà CoreMIDI et ALSA — énumération, aiguillage par canal, fusion,
  canalisation, panique, apprentissage d'identifiant. Windows y gagne même un
  **identifiant unique** (chemin d'interface `DRV_QUERYDEVICEINTERFACE`, hub et prise
  compris), comme ALSA depuis le 2026-11-12 (adresse USB de la carte, `audio/MidiAlsa.hpp`,
  ⚠ compilé, jamais exécuté sous Linux), et `timeBeginPeriod(1)` tant qu'une sortie est
  ouverte ramène la gigue de livraison de σ 5,34 ms à **σ 0,30 ms** (mesuré sur
  matériel réel). Seul manque, **irréductible sans pilote tiers** : le port virtuel
  « NeoST MIDI OUT » — Windows n'a aucune API pour en créer un (loopMIDI le fournit, et
  son port apparaît alors comme un appareil ordinaire).
  **Splitter clavier** (2026-11-12) : zones de notes par source MIDI IN → canal et
  transposition (`audio/MidiZones.hpp`, 4ᵉ champ de `midi_in_devices=`, `--midi-in-zones`).
  **MTC en sortie** (2026-11-12) : code temporel tiré du transport du ST vers les sorties
  hôtes (`audio/MidiTimecode.hpp`, `midi_mtc=`) ; ⚠ pas encore essayé contre un logiciel
  hôte réel.
  `audio/MidiOutHost`, `audio/MidiInHost`, `audio/MidiWinmm.hpp`, `audio/Mt32Synth`,
  `audio/GmSynth`.

## Disquette (FDC WD1772 + DMA)

### WD1772 : commandes et rotation

- **Synchros du WD1772** (2026-12-30) : READ TRACK rend `$14` pour le premier octet de synchro ; quatre synchros de suite cachent
  l'ID d'un secteur, sept le montrent. → `docs/HATARI_DIVERGENCES.md`
- **Recherche de secteur**. [B] WD1772-02, Handbook 1986 (`7d66246a…`),
  p. 1-35 et 1-36. Sans ID valide, les commandes de type II attendent cinq
  impulsions d’index avant RNF. Le banc `fdc_written_marks_logic.cpp` compte
  ces impulsions en lecture et en écriture. Cette preuve ne couvre ni VERIFY
  ni READ ADDRESS.
- **Lecteur B débranché** (`--drive-b off`, port de `FDC_Drive_Set_Enable` d'Hatari) : vaut
  « aucun lecteur sélectionné » (pas d'index, TR00/INDEX/WPRT éteints) → le TOS ne compte
  qu'un lecteur, `_nflops` = 1 (identique à l'oracle). **Changement de média** : fenêtre de
  transition de **18 VBL réels par phase**, comptés par `Fdc::onVbl` depuis
  `Machine::onVbl` (`FLOPPY_DRIVE_TRANSITION_DELAY_VBL`). Première action conservée, suivie de la
  dernière action opposée ; revenir à la première annule la seconde. Un remplacement
  direct enchaîne éjection et insertion. WPRT est forcé pendant l’éjection sans
  rendre l’image réellement protégée. Les changements PAL/NTSC/monochrome
  ne déplacent plus les frontières 18/36 VBL. Compteur et échéances VBL
  sauvegardés en v43 (+8 octets, fins de phases réinterprétées). Le reset FDC
  conserve ce compteur et les phases selon le contrat NeoST existant ; cela
  ne revendique pas l’équivalence du reset global vidéo Hatari.
- **Remplacement par l’hôte pendant une lecture**. Si la disquette sélectionnée
  change avant le transfert, `READ SECTOR`, `READ ADDRESS` et la vérification
  de piste de `RESTORE`, `SEEK` ou `STEP` recherchent un nouvel identifiant.
  NeoST conserve le nombre de tours déjà comptés. Un identifiant de l’ancienne
  disquette ne peut donc plus valider une piste vierge.
  [F] Si le transfert du secteur, de l’adresse ou de la piste est déjà engagé,
  NeoST signale `LOST DATA` et cesse d’alimenter le DMA. Les octets déjà écrits
  en RAM restent en place. Pour vérifier ce comportement sur ST, relever DRQ,
  INTRQ, le statut et l’adresse DMA lors d’une éjection en cours de lecture.
  Le banc `tests/fdc_media_change_logic.cpp` couvre les deux phases.
- **Remplacement par l’hôte pendant une écriture**. Une fois un ID mis en attente
  pour `WRITE SECTOR` ou le transfert de `WRITE TRACK` commencé, NeoST abandonne
  l’écriture si l’hôte éjecte ou remplace la disquette sélectionnée, même si
  le chemin reste identique. Cela couvre aussi le délai du CRC après le dernier
  octet du secteur. La sélection du lecteur et de la face via le PSG reste
  dynamique, comme le vérifie `tests/fdc_sector_size_switch_logic.cpp`.
  Le DMA conserve l’adresse atteinte. Un montage refusé ou sur l’autre lecteur
  laisse la commande se poursuivre. La reprise d’un état machine restaure
  ensemble le média, la commande et son tampon.
  [F] NeoST abandonne le secteur ou la piste en bloc et signale `LOST DATA`,
  ou `WPRT` si la nouvelle cible est protégée. Pour vérifier le statut, le
  moment de l’interruption et les éventuelles écritures partielles, relever
  WG, DRQ et INTRQ lors d’une éjection en cours d’écriture sur ST puis relire
  le support de test. Banc de régression dans `tests/fdc_media_change_logic.cpp`.
- **Disquettes HD 1,44 Mo (et ED) + porte de densité Mega STE** (port `fdc.c` :
  `FDC_ComputeFloppyDensity`/`FDC_TransferByte_FdcCycles`/`FDC_CanMachineHandleDensity`).
  La densité du média est DÉDUITE de la géométrie (18 spt → HD, 36 → ED ; longueur
  réelle de piste pour les STX, marges ×1,5/×3) et rafraîchie au montage, à la
  sélection lecteur/face et à chaque pas de tête. Le WD1772 reste à 8 MHz : le débit
  MFM est divisé par le facteur (DD 256 cyc/octet, HD 128), la piste porte 6268 ×
  facteur octets, la rotation (300 tr/min) ne change pas — `transferDelay()` partout
  (recherche d'ID, gaps, CRC, write, position depuis l'index). Sur **Mega STE**, le
  registre `$FF860E` (octets haut/bas corrects, routé Mega STE seulement, cf. patch
  Hatari `IoMem_FixAccessForMegaSTE`) doit être ACCORDÉ à la densité du média, sinon
  champ ID introuvable → RNF (type I verify, read/write sector, read address),
  bruit (read track) ou LOST_DATA (write track) — fidèle `FDC_CanMachineHandleDensity` ([D] Hatari fdc.c:131 et
  1976-1992 @ 36a8acf0) ;
  ST/STE acceptent tout (convenance, comme Hatari). DIP `$FF9200` déjà à 0xBF
  (« lecteur HD présent »). Validé headless : image 1,44 Mo FAT12 lue sur STE et
  Mega STE (entrées de répertoire vérifiées en RAM, 0 RNF) ; oracle Hatari confirme
  qu'EmuTOS 256 programme `$FF860E=3` puis lit, et la séquence d'auto-détection sur
  média DD (sonde HD → 1 RNF → bascule DD) est reproduite ; **non-régression DD
  byte-identique** (boot 60/50 Hz, Arkanoid, Enchanted Land — facteur 1 ⇒ délais inchangés).
- **Modèle ROTATIONNEL daté** (port `extern/hatari/src/fdc.c`, chemin « _ST ») remplaçant
  l'ancien « DMA instantané ». Machine à états par commande (Restore/Seek/Step, Read/Write
  Sector, Read Address, Read/Write Track, Force Interrupt, Motor Stop) avançée par
  `Scheduler::FDC` ; chaque phase renvoie un nombre de cycles FDC (≈ cycle CPU à ~8 MHz).
  Modélise : **impulsions d'index** (300 tr/min, 1 tour = 1 604 249 cyc ≈ 200 ms),
  **spin-up** (6 tours), **chargement de tête** (15 ms), **latence rotationnelle** jusqu'au
  champ ID du secteur cherché (`FDC_NextSectorID_ST` : gaps GAP1/2/3, secteur brut 614 o),
  **transfert DMA octet par octet** (FIFO 16 o, débit MFM 256 cyc/octet), **INTRQ datée**,
  **arrêt moteur** après 9 tours d'inactivité. [B] WD177X-00 (Western Digital, WD177X-00.pdf, sha256 a2b26709…) p. 1-7 :
  300 tr/min, six tours de lancement, arrêt après neuf tours ; p. 1-6 : 15 ms de chargement de tête ; p. 1-1 : 250 kbit/s
  en MFM. Tour de 1 604 249 cycles = 8,021247 MHz / 5 ([B] schéma 1040ST C070787 rév. C, p. PDF 3, quartz Y2 de 32,084988 MHz en PAL, divisé par quatre ; [D] Hatari fdc.c:2033-2034
  @ 36a8acf0). FIFO de 16 octets : [D] Hatari fdc.c:447 @ 36a8acf0. Validé : le diagnostic Atari « Floppy → Test
  Speed » mesure ~200 ms/tour (300 RPM) ; **débloque Arkanoid** (le gel `$31736` exigeait le
  spin-up + le débit MFM réels — comme Hatari sans
  `--fastfdc` ; le [cas Arkanoid](CASE_STUDIES.md), tranché le 2026-08-25, attribue depuis la boucle `$31736` à la version du TOS). Déterminisme headless préservé (PRNG reproductible pour la phase d'index).
- **Index moteur lancé**. Au montage d’une STX ou à la reprise isolée d’une
  disquette, NeoST initialise la phase de rotation après application des pistes
  du compagnon ou de la copie. Une reprise de la machine entière
  conserve la phase sauvegardée.
  [F] Une sélection simultanée par le PSG donne la même échéance que le choix
  du lecteur puis de la face au même cycle. Lors d’un changement de face ou
  d’un pas de tête, NeoST garde la date du dernier index si l’écart entre les
  deux périodes est inférieur au temps restant. Si cet écart atteint le temps
  restant, il conserve la fraction de tour pour éviter une impulsion immédiate
  ou un délai au moins doublé. Le banc `tests/fdc_selection_logic.cpp` couvre
  les deux sens de déplacement, deux faces séparées d’un octet MFM et
  l’interruption sur index. Une capture simultanée de STEP, de la sélection
  de face et de l’index sur lecteur réel reste nécessaire pour vérifier ce modèle.
- **Attente du prochain index**. Lors d’un changement de phase ou de période,
  NeoST recalcule l’échéance en attente dans l’ordonnanceur. [F] Au repos,
  sans interruption sur index (I2), initialiser une nouvelle phase conserve
  le réveil de surveillance du moteur. Les tours écoulés sont décomptés au
  réveil et le moteur s’arrête après neuf tours. Avec I2, la première impulsion
  reste prioritaire. À mesurer sur le lecteur réel en alternant les sélections.
  La montée en régime et l’interruption sur index suivent ainsi la face
  sélectionnée, même sans accès ultérieur aux registres WD. Si le lecteur est
  désélectionné ou la disquette éjectée pendant l’attente de `READ TRACK` ou
  `WRITE TRACK`, le transfert attend le premier index après le retour du média.
  La recherche d’un champ ID sur plusieurs tours garde sa propre échéance.
  [F] Vérifier le départ du transfert sur matériel en relevant sélection du
  lecteur, index, DRQ et INTRQ pendant la commande. Cas de régression dans
  `tests/fdc_selection_logic.cpp`, y compris un changement de face un cycle
  avant l’index.
- **FDC rapide** (équivalent `hatari --fastfdc`) : divise les délais de **commande/transfert**
  par 10 → accès disque ~10× plus courts (ex. Arkanoid charge son `.PRG` à la trame ~300 au
  lieu de ~1000). La **rotation** (index, spin-up, arrêt moteur) reste au rythme réel, comme
  Hatari — d'où une bonne compat (Arkanoid reste jouable) ; ⚠ peut néanmoins casser les loaders
  maison très sensibles au timing. Réglable partout : **`--fastfdc`** (headless), **case
  « Fast FDC (delays ÷10) »** de la fenêtre de configuration (effet immédiat, sans reset), **`fastfdc=` dans `neost.cfg`**
  (mémorisé) ; API `Fdc::setFastFdc()`.
  **Neutralisé sur image STX** (écart assumé avec Hatari, anti-piège) : les
  protections Pasti MESURENT les durées (timing par octet, rotation) — `fastfdc` ÷10 les
  casse (Stunt Car Racer : 11 bombes en GUI avec `fastfdc=1` persisté, écran blanc en
  headless ; Hatari casse pareil avec son `--fastfdc on`). Une STX montée dans le lecteur
  sélectionné ignore l'accélération (avertissement stderr une fois). Stunt Car Racer
  atteint son titre même avec `fastfdc=1`.
- **Write-protect auto-détecté** depuis les droits du fichier ; **changement de média**
  (Mediach via bascule WPRT à l'éjection/insertion à chaud).
- **Languette dans le bureau** (« Disk Library → Mounted media ») : cadenas par
  disquette montée, pilotant le statut WPRT, les écritures de secteurs et le formatage.
  La protection imposée par le montage reste active. La languette survit au reset
  avec le média en place. Elle est remise à zéro lors d'un nouveau montage et ne
  figure ni dans les préférences ni dans les états sauvegardés.
  [F] Pendant `WRITE SECTOR` et `WRITE TRACK`, NeoST vérifie la protection du
  lecteur sélectionné avant chaque octet demandé au DMA. Si elle est active,
  la commande se termine avec WPRT et le tampon du secteur ou de la piste en
  cours est abandonné. Les rafales DMA déjà effectuées restent comptées.
  Déverrouiller ensuite la disquette ne relance pas la commande. Le signal
  WPRT temporaire de changement de média reste distinct de cette protection.
  Pour vérifier le moment de l’arrêt sur ST, relever WPRT, DRQ, WG et INTRQ
  lors d’une bascule en cours d’écriture. Le banc `tests/fdc_media_change_logic.cpp`
  contrôle le statut, l’adresse DMA et le secteur relu.
- **WRITE SECTOR et sélection live STX→ST** : un ID STX de 1 024 octets
  engagé avant une bascule vers une image ST ne peut écrire que 512 octets
  sur cette dernière ; voisin et fin d’image préservés. Le transfert DMA
  engagé garde sa taille, comme le chemin Hatari vers un secteur ST logique.
- **FDC** (2026-10-18) : attentes des handlers de registres portées (4 cycles CPU, avec
  exclusions SCREG en lecture, statut DMA et adresses). Le registre de densité Mega STE a aussi son attente.
  Éjection et réinsertion du lecteur actif remettent la phase INDEX à zéro ;
  un lecteur vide ne conserve plus l’impulsion du média précédent. Un changement
  de lecteur pendant transfert valide le secteur sur le nouveau média ; un
  secteur inexistant renvoie RNF, sans accéder à la face/piste suivante.
- **Disquette** (2026-10-20) : écriture DMA et lecture STX (`ReadTime`, positions d'ID non standard)
  comparées à Hatari par le banc temporel.
- **Disquette / ACSI** (2026-10-20) : WPRT testé après la montée en régime (WRITE SECTOR) ou avant
  l'index (WRITE TRACK) ; compteur de secteurs DMA appliqué à l'ACSI.

### DMA

- Accès indirect via DMA (`$FF8600`). Sélection face/lecteur via PSG port A. INTRQ → **GPIP5**
  (+ canal 7). Statut type I avec bits TR00/INDEX/WPRT en temps réel ; remplacement de
  commande pendant prepare+spin-up ; Force Interrupt (`$Dx`) immédiat/sur-index.
- **Adresse DMA relisible** (`$FF8609/0B/0D`). En lecture de disquette, la FIFO
  écrit en RAM par rafales de 16 octets. [F] Après une réponse courte du disque
  dur sans réinitialisation du DMA, une rafale qui franchit la limite d’un bloc
  de 512 octets entame le bloc suivant. La dernière rafale s’arrête à épuisement
  du compteur. Par exemple, après 36 octets d’`INQUIRY` sur un bloc, il reste
  476 octets, soit 29 rafales de 16 octets et une de 12. Les octets excédentaires
  du FDC positionnent l’erreur DMA. Pour confirmer sur ST, enchaîner `INQUIRY`
  et `READ SECTOR` sans basculer WRBIT et relever BGACK, l’adresse, le statut
  et la RAM à la limite du bloc. Banc dans `tests/fdc_acsi_logic.cpp`.
  **Lecteur B**
  (`--diskb`, PSG port A bits 1/2).
- **Réinitialisation du DMA pendant une écriture**. Une bascule de WRBIT
  (bit 8 de `$FF8606`) réinitialise la FIFO. [F] Si `WRITE SECTOR` ou
  `WRITE TRACK` attend encore des octets, NeoST abandonne le tampon incomplet
  et signale `LOST DATA`. Une fois le dernier octet reçu par le contrôleur,
  le secteur ou la piste reste à valider normalement. L’adresse DMA seule
  ne distingue pas ces deux cas, car la FIFO lit la RAM par blocs de 16 octets.
  Le banc `tests/fdc_register_logic.cpp` bascule WRBIT après 1, 511 et 512
  octets puis relit le secteur entier. Pour confirmer sur ST, basculer WRBIT
  pendant WG et relever INTRQ, le statut et le contenu de la piste de test.
- **Masquage d'adresse DMA** (port `FDC_WriteDMAAddress` / `DMA_MaskAddressHigh`) :
  octet haut `&0x3f/0x7f/0xff` selon le modèle, bas forcé word-align `&0xfe`.
- **Compteur de secteurs DMA non relisible** : lecture SCREG `$FF8604` renvoie
  `ff8604recent_` (pas `dmaSectorCount_`) ; bits statut DMA 3-15 depuis le dernier
  accès `$FF8604` (`FDC_DiskControllerStatus_ReadWord`, `FDC_DmaStatus_ReadWord`).
- **Accès octet à `$FF8604/06` → bus error** (ST non-Falcon) : largeur d'accès
  propagée par le bus, faute dans le handler FDC (`ioMemTabSTE.c`). Sur Falcon, la
  lecture octet ne faute pas ([A] `fal_n_b`/`fal_c_b`), l'écriture octet si ([D]).
- **Préchargement du DMA en écriture sur STE** (2026-12-28). [A] Les [32 premiers octets](SILICIUM_MESURES.md#dma-et-acsi)
  sont lus avant la commande ACSI. Le format 105 conserve les deux banques.
  [F] NeoST déclenche la lecture au chargement du compteur et l’applique aussi à la disquette.
  Si l’adresse est reprogrammée avant le premier octet, le préchargement est annulé.
  Sur STE, `Fdc::prefetchWrite` lit les deux banques dès l’écriture d’un compteur
  non nul en début de secteur. Le pointeur avance aussitôt de 32 octets. Le banc
  `tests/fdc_acsi_logic.cpp` sauvegarde alors le contrôleur, le restaure et modifie
  la RAM avant WRITE(6). Seuls les 32 premiers octets conservent leurs valeurs
  initiales. Le format 105 garde les deux banques, y compris au milieu d’un transfert.
  NeoST reproduit le cas sain. Il n’injecte pas les six accès parasites
  ([A] C. Zietz, STE avec Gigafile, 28 décembre 2025, `bad-transfer.png` : six impulsions BGACK
  supplémentaires pendant la commande ACSI, [relevé](SILICIUM_MESURES.md#dma-et-acsi)).
  [F] Le modèle facture les accès de disquette par blocs de 16 et recharge à FIFO vide ; le paragraphe [F]
  d'origine : « L’instant précis de BGACK, l’extension au WD1772 et l’abandon du préchargement […] restent à
  vérifier » ([relevé](SILICIUM_MESURES.md#dma-et-acsi)).

### ACSI

- **Compteur DMA ACSI et réponses courtes**. [F] Recharger le compteur de
  secteurs sans basculer WRBIT conserve la position dans le bloc DMA courant.
  Après une réponse `INQUIRY` de 36 octets, un compte de 1 autorise encore
  476 octets, un compte de 2 en autorise 988. NeoST utilise cette limite pour
  contrôler la plage de RAM, copier les données et avancer l’adresse. Une
  bascule de WRBIT réinitialise la FIFO et rend les 512 octets disponibles.
  Le banc `tests/fdc_acsi_logic.cpp` couvre aussi une copie se terminant
  exactement en fin de RAM. Pour vérifier sur ST, enchaîner `INQUIRY` et
  `READ(6)` avec et sans bascule de WRBIT, puis relever l’adresse DMA,
  le bit 1 de `$FF8606` et les derniers octets modifiés.
- **Lecture de disquette suivie d’une lecture ACSI**. [F] Sans bascule de
  WRBIT, NeoST copie d’abord les octets en attente dans la FIFO du FDC, puis
  les données ACSI. Les deux utilisent le même compteur. Avec un seul bloc
  disponible, les six octets de `READ ADDRESS` laissent donc 506 octets à
  `READ(6)`. À vérifier sur ST en comparant l’adresse DMA et le contenu de la
  RAM après ces deux commandes, avec et sans bascule de WRBIT.
  Si le compteur est nul, l’acquittement du paquet ACSI conserve l’erreur
  DMA, même quand le DMA est déjà activé à la réception du dernier octet.
  Recharger le compteur puis rouvrir le DMA permet de reprendre le transfert.
  Ces enchaînements sont testés dans `tests/fdc_acsi_logic.cpp`.
- **Écriture de disquette interrompue puis écriture ACSI**. [F] Quand
  `FORCE INTERRUPT` arrête `WRITE SECTOR` sans bascule de WRBIT, les octets
  déjà lus en RAM et encore dans la FIFO alimentent le prochain `WRITE(6)`.
  Seules les nouvelles lectures en RAM avancent l’adresse et consomment le
  compteur DMA. Si la commande se termine au milieu d’un mot, le deuxième
  octet reste en FIFO. Une bascule de WRBIT vide toujours cette dernière.
  Pour vérifier sur ST, interrompre l’écriture après 1, 2, 15 ou 16 octets,
  enchaîner deux `WRITE(6)` puis relever l’adresse DMA et relire les deux
  blocs. Le banc `tests/fdc_acsi_logic.cpp` compare ces séquences avec et
  sans réinitialisation de la FIFO.
- **Disque dur ACSI complet** (`io/Acsi`, port de `hdc.c` ; routage DMA via `Fdc`,
  `$FF8604/06` bit `DMA_CSACSI`) : boot et lecture/écriture depuis une **vraie image
  de disque dur** (dump de secteurs brut, `--acsi`/`--hd` ou `NEOST_ACSI_IMG`),
  jusqu'à **8 cibles**. Paquets de commande 6 octets (classe 0) / 10 octets (classe 1)
  reçus octet par octet (broche A1 = `DMA_A0`), transfert DMA RAM↔image piloté par le
  `Fdc` (sens contrôlé par `DMA_WRBIT`, déclenché à la fin du paquet et sur
  `HDC_DmaTransfer` à l'écriture $FF8606). Commandes SCSI portées 1:1 : TEST UNIT
  READY, INQUIRY (LUN), REQUEST SENSE (sens court/long + `nLastBlockAddr`), MODE SENSE
  (pages 0x00/0x04/0x3f), READ CAPACITY, READ/WRITE(6 et 10), SEEK, FORMAT, REPORT
  LUNS, SHIP. Comptage de partitions (DOS MBR + Atari/AHDI, `partitionCount`). IRQ HDC
  (INTRQ/GPIP5) + statut DMA acquittés par octet ; cible vide → « pas de disque ».
  Validé headless (EmuTOS 192 Ko) : sonde ACSI (TEST UNIT READY → INQUIRY → READ
  CAPACITY → lecture table de partitions LBA 0 + BPB LBA 1), bureau « GEMDOS drives:
  ABC » avec icône **DISK C**, `_bootdev=C:`, **boot + Pexec depuis C:**, et un PRG
  `C:\AUTO` recopiant `HELLO.TXT`→`OUTPUT.TXT` **persisté dans l'image** (WRITE(6),
  relu par mtools). _(Remplace l'ancien disque virtuel en mémoire, qui n'était qu'un
  bouchon pour le diagnostic « Hard Disk DMA Exerciser ».)_
- **Boîtier de test DMA du kit Field Service** (2026-08-27, `Fdc::setDmaFixture`,
  `--dma-fixture` headless, OFF par défaut — matériel de banc d'atelier, exclusif d'un
  disque réel sur la cible 0) : cible ACSI 0 à **UN octet de commande**
  `((count-1)<<6) | opcode` — $10 = avale count×512 octets (RAM→boîtier), $08 = les
  rend — transfert immédiat, compteur de secteurs décompté à zéro, adresse DMA avancée,
  IRQ GPIP5. Fait passer le test **« D DMA Port »** des diagnostics Atari (suite Q du
  MegaSTE_Diagnostic v1.5 : **12/12**) ; Hatari, sans boîtier, échoue D0/D1/D3.
- **ACSI INQUIRY — « Additional Length » fixe (31)** : `buf[4]` n'est plus écrasé par
  `count()-5` (valeur variable erronée) → la longueur additionnelle reste 31 comme Hatari
  (`HDC_Cmd_Inquiry` n'écrit jamais cet octet) ; un pilote HD lisant ce champ n'est plus trompé.
- **Limite de montage ACSI** : maximum UINT32_MAX secteurs de 512 octets,
  soit 2 Tio moins 512 octets. Images au-delà refusées avant conversion, sans
  tronquer les compteurs ni annoncer une capacité incohérente. UltraSatan reste
  présent sans carte si l’image est refusée. Limite de représentation NeoST,
  sans nouvelle limite matérielle revendiquée ; format v45 inchangé.
- **ACSI grande capacité** : borne READ/WRITE gardée non signée, y compris
  lorsque les secteurs restants dépassent INT_MAX ; dépassement de fin toujours
  rejeté. Banc POSIX sparse de 1 Tio + 2 Ko, occupation physique de quelques Ko.
  Aucun élargissement des compteurs ou du format d’image ; banc sauté sous
  Windows ou sur un système de fichiers qui matérialise les trous.
- **ACSI : calque d'écriture** (2026-11-26, cœur libretro) : `Acsi::setWriteOverlay` garde
  les secteurs écrits en mémoire par-dessus l'image (lectures fusionnées, dernier secteur
  partiel complété), rendus au fichier au démontage seulement ; `writeOverlays`/
  `readOverlays`/`setOverlays` dans l'état autonome v3 (`Machine::saveStateWithMedia`, v1 et
  v2 relus) ; empreinte d'en-tête au nom du fichier sous calque. Désactivé ailleurs : GUI et
  headless écrivent droit dans l'image. Cas `hard_disk_state` de `tools/run_libretro.py`.
- **ACSI WRITE différé** : cible et LBA figés à la commande, même si un nouveau
  paquet sélectionne une autre cible avant ouverture du DMA. Reprise de cette
  phase sauvegardée en v45 ; aucune écriture détournée vers la nouvelle image.
- **ACSI** (2026-10-18) : IRQ de fin de DMA différée de 1000 cycles CPU, soit 1000 cycles bus
  à 8 MHz ou 500 à 16 MHz ; une bascule de fréquence recalcule le délai restant.
  Les registres DMA reproduisent aussi les retenues d’adresse ST/Mega ST et
  préservent le statut d’erreur lors du reset FIFO ; le reset matériel l’efface.
  L’acquittement immédiat des octets de commande est conservé. Délai repris
  d’Hatari pour Idris OS ; ce système n’a pas été testé ici.
- **UltraSatan — interface SD sur le bus ACSI** (`io/UltraSatan`, `--ultrasatan`, 2026-08-21, inactive par défaut) : le
  boîtier de Jookie, deux slots = deux cibles ACSI (IDs 0-1), paquets ICD `$20 'US…'` du firmware v1.20, horloge propre sur
  les cycles émulés. EmuTOS monte **C:** depuis une image SD générée sans pilote (`tools/make_usatan_hd.py`). Auto-tests
  `--usatan-selftest` (fil, 15 vérifications) et verdict série `usatan_netusbee`. États sauvegardés depuis le format v12.
  → [UltraSatan](EXTENSIONS.md#ultrasatan--interface-sdmmc-sur-le-bus-acsi---ultrasatan-gui-hard-disks),
  [tests](EXTENSIONS.md#tests-ultrasatan--netusbee)

### Formats d'image (ST, MSA, DIM, STX, IPF, CTR, SCP, KryoFlux STREAM, STT)

- Formats : `.st` (brut), `.msa` (décompression RLE), `.dim` (en-tête 32 o retiré, port
  `floppies/dim.c` : ID 'BB', non compressé), `.stx` (Pasti), `.ipf` (SPS/CAPS) et `.scp` (SuperCard Pro).
  Détection par CONTENU (indépendante de l'extension). Écritures recopiées dans le `.st`,
  le `.msa` et le `.dim` (ré-encodés) ; `.stx`/`.ipf`/`.ctr`/`.scp` en overlay `.wd1772`, protégées si le
  fichier hôte est en lecture seule. Un `.dim` à en-tête non standard (extension `.dim`,
  signature `BB`) perd son en-tête et se monte en lecture seule. Une image n'entre que dans
  un lecteur à la fois. Au montage, NeoST détermine par le contenu si l'image a un compagnon.
  Un compagnon `.wd1772` doit être distinct des deux images et de l'autre compagnon, même
  si les chemins sont différents mais désignent le même fichier.
- **Détection de géométrie recoupée par la taille de l'image** (port `floppy.c` :
  `Floppy_FindDiskDetails` + `Floppy_DoubleCheckFormat`). Le BPB du secteur de boot est
  souvent FAUX sur les cracks ; on ne lui fait confiance que si `secteurs totaux ==
  taille/512` et spt/faces plausibles, sinon recalcul depuis la taille (faces = 2 si
  ≥ 500 Ko ; spt ∈ {9,10,11,12} × 80-84 pistes). Débloque **Xenon 2** (BPB faces=1 au
  lieu de 2 → code corrompu, 4 bombes), **Epic** (BPB bidon → 9 spt au lieu de 11,
  11 bombes) et **Super Hang-On** (9 spt au lieu de 10 → retry infini, écran noir).
- **Géométrie relue après écriture du boot (2026-10-18)** : WRITE SECTOR et
  WRITE TRACK actualisent la géométrie BPB pour les accès suivants, comme les
  lectures `Floppy_FindDiskDetails` d'Hatari. Une face supprimée répond RNF en
  lecture et en écriture. Pour MSA, si le BPB n'est pas représentable dans le
  conteneur, le ré-encodage utilise son découpage initial et préserve tous les
  octets, y compris le nouveau BPB. Tests FDC par DMA et remontage du fichier réel.
- **Catalogue de disquette** (2026-11-25, `io/FloppyCatalog.*`, lecteur
  `Fdc::readLogicalSector`, test `testFloppyCatalog` de `neost-selftest`). Secteur de boot
  exécutable (somme des 256 mots = `$1234`), BPB, racine FAT12 et dossier `\AUTO` (chaîne
  FAT suivie), sur `.st/.msa/.dim` comme sur STX/IPF (secteur trouvé par son champ ID).
  La lecture s’arrête au nombre d’entrées du BPB, même en milieu de secteur. Si un secteur nécessaire
  de la racine manque, la lecture échoue et ne laisse aucun candidat. Le catalogue met les noms courts en
  majuscules et écarte les noms vides ou contenant des caractères de contrôle ou des séparateurs de chemin.
  `pickAutoStartProgram` privilégie le programme existant indiqué par une ligne `#Z` de `DESKTOP.INF` ou
  `NEWDESK.INF` [selon les règles de lancement](LIBRETRO.md). Sinon, il cherche un programme de jeu
  à la racine (`.PRG`, `.TOS`, `.APP`, utilitaires exclus). Le nom de l’image peut départager les candidats.
  En leur absence, il choisit l’unique programme d’un unique dossier. Le cœur libretro lance ce programme
  depuis le bureau. Si le secteur de démarrage ou un programme de `\AUTO` lance déjà le jeu, la machine
  n’atteint pas le bureau.
  Les 100 cas de `tests/catalog_boundaries_logic.cpp` couvrent le BPB et la racine (1–25), les noms et
  attributs (26–50), les lignes `#Z` (51–75), les chaînes FAT12 et les choix ambigus (76–100).
  `./build/neost-selftest` affiche `[catalog] 100 cases, 0 FAIL` quand ils passent.
- **Catalogue des disquettes STX, IPF et CTR**. Pour lire un secteur logique de
  512 octets, `Fdc::readLogicalSector` consulte les écritures de secteur avant les données
  de la piste active. Cette règle vaut aussi pour le secteur de démarrage dont le BPB
  donne la géométrie, dès l’écriture, après reprise et au remontage du compagnon.
  Si deux ID correspondent sur la même piste, le catalogue refuse la lecture. Il n’a
  pas de position angulaire pour les départager. Un secteur absent ou à CRC faux
  reste illisible tant qu’aucune réécriture valide ne le remplace.
- **Disquettes STT**. Le fichier STEM contient les pistes et leurs modifications.
  Aucun compagnon n’est créé. Si une reprise ne peut pas enregistrer son contenu
  ou si une recopie explicite échoue, le bureau signale les données non sauvegardées.
  Une recopie réussie lève l’alerte. Une commande d’écriture invitée refusée par
  l’hôte laisse la piste précédente en place. Vérifications dans
  `tests/fdc_mount_guard_logic.cpp` et `--rewind-test`.
- **Images IPF (SPS / CAPS)** (2026-10-22, `io/IpfImage.*`, test `tests/ipf_image_logic.cpp`).
  Décodeur LIBRE, adapté de MAME `src/lib/formats/ipf_dsk.cpp` @ ce391499d37d (BSD-3, O. Galibert) — PAS
  de libcapsimage (licence SPS non libre ; c'est elle qu'Hatari charge, et l'oracle local
  est bâti sans : il ne lit pas les IPF). Deux étages :
  1. **conteneur → flux de cellules MFM** : blocs CAPS/INFO/IMGE/DATA (CRC32 de chaque
     bloc et de la zone DATA vérifiés), descriptions de blocs (synchro brute, octets
     MFM, octets de gap, **weak bits**), gaps de types 0 à 3, encodeurs CAPS et SPS,
     pistes à **densité variable** (types 3 à 9 : Copylock, Speedlock… durée de chaque
     cellule en ns), rotation sur l'index (`index_cells`) ;
  2. **lecture « WD1772 » du flux → modèle STX** (règles de MAME `wd_fdc.cpp`, [D] @ ce391499d37d, l. 1853-1874 et 2022-2048) : IDAM =
     3×`$4489` puis `$FE`/`$FF`, recherche continue (IDs cachés dans un champ de données
     trouvés, piste à cheval sur l'index lue en boucle), CRC d'ID faux → RNF+CRC, DAM
     cherchée **28 à 43 octets** après le CRC de l'ID (sinon RNF ; borne haute : [B] WD177X-00 p. 1-9 et WD1772-02,
     WD 1986, p. 1-35 ; borne basse : [D] MAME wd_fdc.cpp:1943-1953 @ ce391499d37d), `$F8`/`$F9` → record
     type, données lues SANS resynchro (un secteur qui chevauche le suivant ou l'index
     rend le CRC faux, comme sur le disque), CRC données faux → CRC. Positions
     angulaires (`BitPosition`) et durée des blocs de 16 o tirées du **temps réel** des
     cellules ; cellule faible → bit **fuzzy** (aléatoire à chaque lecture) ; durée du
     tour = somme des cellules (`Track::revolutionBytes`, prioritaire sur la taille du
     dump) ; dump READ TRACK = séparateur MAME (octet toutes les 16 cellules, resynchro
     sur `$4489`/`$5224` — d'où le 1er `$A1` mangé, comme sur le WD1772). Le tout est
     sérialisé en STX rév. 2 en mémoire et monté sur le chemin `_STX` (écritures en
     overlay `.wd1772`, l'IPF n'est jamais modifiée).
  **Approximé** : pas de DPLL cellule par cellule PENDANT l'émulation. Le flux est lu UNE
  fois au montage, avec un séparateur idéal : ce qu'un DPLL rend instable d'un tour à
  l'autre (cellules hors tolérance, IDs trouvés ou perdus selon la phase, bit faible qui
  détruit une SYNCHRO plutôt qu'un octet) est figé. Les bits faibles explicites
  de l'IPF varient sur `READ SECTOR` et `READ TRACK`. Le CRC du secteur est évalué
  sur les octets livrés au DMA et sur le CRC enregistré après eux. La table de timing STX quantifie la durée par bloc de
  16 o (32 cycles), le dump READ TRACK est étalé sur un tour fixe de 200 ms (chemin STX).
  Validé : *Hammerfist* (Vivid
  Image, IPF SPS, pistes 0-4 à 12 IDs dont deux secteurs qui se chevauchent → CRC
  données faux volontaires) démarre sous TOS 1.02 et atteint l'écran titre puis le jeu.
- **Images CT Raw (`.ctr`)** — décodeur natif des blocs `TRCK`/`DATA` et `PACK`,
  avec vérification des CRC du conteneur et des données décompressées. Le lecteur
  WD1772 de `IpfImage` décode jusqu'à cinq tours par piste, chacun sur 200 ms.
  L'index du FDC avance la capture courante. Une commande garde le tour du
  champ ID choisi jusqu'à son DMA, y compris après reprise d'état. `READ TRACK`
  utilise les durées du tour lu. Les variations déjà observées dans la capture
  sont conservées, avec leurs CRC. Dans un champ de données au CRC déjà erroné,
  les suites de 5 à 16 cellules sans transition, bornées par deux transitions et
  présentes au même endroit dans tous les tours, peuvent varier à la lecture.
  Les seuils suivent la convention CAPSImg 5.1. Les zones plus longues et les
  champs d'adresse restent tels que capturés.
  Le calque sectoriel suit les ID identiques à quatre octets DD près, en cas
  de correspondance unique par distance. Les 1 760 secteurs du dump HD
  `UZIX280.ctr` correspondent à son image de référence sur chacun des cinq tours.
- **Images SCP (SuperCard Pro, `.scp`)** — `ScpImage` lit les intervalles entre transitions magnétiques, jusqu'à cinq tours
  par piste, selon la spécification v2.5 de Jim Drew (11 février 2024, sha256 2381f92b…). Le séparateur de données du
  WD1772 en tire les cellules : [D] MAME `wd_fdc.cpp` @ ce391499d37d, `digital_pll_t`, 4,8 millions de cellules identiques
  à une transcription littérale. Le lecteur de `IpfImage` prend ensuite le relais, comme pour CT Raw. Chaque tour est ramené
  à 200 ms, quels que soient la vitesse du lecteur de capture et son pas de mesure. Un secteur à cheval sur l'index lit sa
  suite dans le tour suivant. Haute densité reconnue aux intervalles. Jusqu'à 192 Mo, aussi dans une archive.
  Jugé sur les cinq disques de *Croisière pour un cadavre*, capturés en SCP et en STX : 7 840 secteurs, trois tours chacun,
  tous identiques sauf une lecture, au CRC faux sur un tour. Le séparateur ne réagit pas au moment où une commande commence.
  La table doit couvrir la dernière piste annoncée, sans exiger les 168 entrées si la capture s’arrête avant.
  NeoST refuse les numéros hors de 0 à 167, les plages inversées et les chevauchements entre les en-têtes
  et les flux lus. Le mode étendu (disques durs, bandes) est refusé.
  - Décodage sur quatre fils au plus en natif, séquentiel en WebAssembly. Assemblage dans l'ordre des pistes et
    CRC-32 optimisé de NeoST. Les 15 CRC des flux STX décodés sur ces cinq disques sont inchangés.
  - Un seul tour, SCP ou STREAM [F] — faute de comparaison entre tours, le lecteur applique la convention CTR aux
    secteurs dont le CRC de données est faux. Entre deux transitions, 5 à 16 cellules sans transition rendent les bits
    de données correspondants variables à chaque lecture de secteur et de piste. Les trous plus longs restent intacts.
    Il faudrait relire la même piste physique plusieurs fois pour vérifier cette estimation. Si plusieurs tours sont
    disponibles, le lecteur conserve leurs différences sans ajouter de variations.
  - *Croisière pour un cadavre*, ST 1 Mo, TOS 1.04 fr, copies SCP. En headless, deux réponses à la souris avec la
    [roue numérisée](https://www.oldgames.sk/en/codewheel/cruise-for-a-corpse) (tirages C9 et O7), générique, passage
    au disque 2 dans A puis ouverture du menu du gourdin dans la cabine. Suite de l'enquête non vérifiée.
  Gardes : `tests/scp_image_logic.cpp`, `neost-fuzz-disk`, cas libretro `scp_floppy`.
- **KryoFlux STREAM** — ouvrir `préfixe00.0.raw` sur le bureau ou avec `--disk`. Le lecteur cherche les fichiers de même
  préfixe et extension dans le dossier, cylindres 00 à 83, faces 0 et 1. Une archive ZIP ou 7z présente une seule
  disquette par série. Les écritures vont dans `préfixe00.0.raw.wd1772`. Une piste manque si son fichier est absent.
  `KryoFlux.cpp` lit les transitions, débordements et blocs hors bande selon
  [KryoFlux Stream File Documentation, J. Louis-Guérin, v1.1, p. 5–10](https://kryoflux.com/download/kryoflux_stream_protocol_rev1.1.pdf).
  Deux index au minimum par fichier, au plus cinq tours complets. Les dates relatives aux index sont converties
  en intervalles SCP de 25 ns en mémoire. Limites de 2 Mio par piste et 192 Mio par disque.
  Un index ne peut pas dépasser la transition suivante. Le lecteur refuse les blocs de type zéro, les marqueurs
  de fin de fichier mal formés et les fins de flux en double.
  Vérifié sur des pistes synthétiques et sur 166 pistes réencodées depuis le premier SCP, en dossier et en ZIP.
  Les fichiers HxC Stream (`.hxcstream`) sont un autre format.
- **Archives de disquettes** — NeoST écarte les images vides ou trop grandes. Dans un ZIP ou un 7z,
  deux entrées de disquette de même chemin normalisé rendent l’extraction ambiguë et la font échouer avant
  l’écriture dans le cache. Pour une série STREAM retenue, une piste annexe vide ou trop grande fait aussi
  échouer l’extraction. Les limites s’appliquent à chaque piste et à la somme des pistes de chaque disque.
- **Tests de régression des médias locaux** — `tests/media_boundaries_logic.cpp` génère 100 cas sans image
  commerciale. Les cas 1 à 25 portent sur SCP, 26 à 50 sur STREAM, 51 à 75 sur les archives et 76 à 100 sur
  les tables de roues. Lancer `cmake --build build --target neost-selftest -j4` puis `./build/neost-selftest`.
  La ligne attendue est `[media] 100 cases, 0 FAIL`.
- **Images STX (Pasti)** — port d'`extern/hatari/src/floppies/stx.c` (`StxImage` +
  chemin `_STX` du FDC). Parse le conteneur Pasti (en-tête RSY, blocs piste/secteur) en
  structures bas niveau avec **champs ID RÉELS** (piste/face/secteur/taille/CRC,
  éventuellement NON standard), **statut FDC par secteur** (RNF, **erreur CRC**
  volontaire, record-type), **bits fuzzy** (données différentes à chaque lecture) et
  **timing variable** (vitesse par bloc de 16 o). Le FDC dispatche vers les variantes
  `nextSectorIDStx`/`readSectorStx`/`readAddressStx`/`readTrackStx`/`writeSectorStx`
  (écriture en overlay mémoire). Position angulaire via `BitPosition` (1 bit = 32 cyc
  en DD, **÷ densité** pour HD/ED — cf. « Disquettes HD 1,44 Mo »), rotation par piste (`cyclesPerRev`
  dérivé de la longueur réelle). Débloque les jeux **PROTÉGÉS** : ✅ **Dungeon Master**
  (fuzzy bits), **Stunt Car Racer**, **Tower of Babel**, Golden Axe, Chessmaster,
  **Rick Dangerous** (piste 0, secteur 6 : erreur CRC volontaire et données chevauchantes ; statut bit 3,
  données lues, pas de RNF), Tower Toppler, Eliminator…
  (séquence de lecture identique à Hatari, vérifiée à l'oracle).
- **STX — densité HD/ED + ré-interprétation WRITE TRACK** (deux finitions du chemin
  Pasti, *au-delà de Hatari*) :
  - `nextSectorIDStx` exprimait `BitPosition` et la taille de piste en cellules **DD
    brutes** (32 cyc/bit, 256 cyc/octet — exactement comme Hatari). Or `cyclesPerRev`
    et `indexCurrentPosCycles` suivent déjà le débit du média (÷ densité). Sur une image
    **HD/ED** (2×/4× plus de bits par tour), les positions débordaient donc le tour d'un
    facteur 2/4 → champs ID jamais alignés. Corrigé : conversion bit→cyc et octet→cyc à
    la densité courante (`MFM_BIT/dens`, `MFM_BYTE/dens`). En **DD (dens=1) : valeurs
    inchangées** (32/256) → **non-régression byte-identique** (Tower Toppler, Eliminator,
    Rick Dangerous, Bubble Ghost re-vérifiés à l'écran).
  - **Positions longues**. Pour une piste simple ou reformatée, NeoST garde la
    position calculée des secteurs sur 32 bits. Auparavant, tous les ID après
    65 535 bits partageaient la même position. Le contrôleur pouvait manquer
    les derniers secteurs et la relecture du compagnon pouvait attribuer une
    écriture au premier secteur de cette zone.
    Dans le compagnon `.wd1772` et le calque des états autonomes, une telle
    écriture utilise un bloc `NSCT` avec la position réservée `$FFFE`. Après
    les données et le supplément `NDAM` éventuel, `NPOS` précède la position
    en bits sur quatre octets, poids fort en tête. L’ID complet et la position
    doivent correspondre. Les positions ordinaires gardent leur codage antérieur.
    Un ancien lecteur ne sait pas appliquer ces écritures longues.
    Pour une ancienne position écrêtée à `$FFFF`, NeoST récupère le secteur
    si un seul ID complet correspond au-delà de cette limite. En cas d’ambiguïté,
    le montage conserve le bloc sans l’appliquer et la reprise d’état le refuse.
    Tests dans `tests/stx_writetrack_test.cpp` et `tests/stx_data_crc_write_logic.cpp`.
  - **WRITE TRACK ré-interprété en LECTURE** : Hatari conserve le flux écrit
    (`pDataWrite`) mais laisse `pDataRead` à `NULL` (TODO « convert pDataWrite into
    pDataRead ») → les lectures voient toujours l'original. NeoST PARSE désormais le flux
    (IDAM `$FE` → champ ID, DAM `$FB`/`$F8` → données) en secteurs lisibles
    (`StxImage::reinterpretSaveTrack`, vue active `Track::sectorsView`) → **les lectures
    voient le nouveau contenu**. Reconstruit aussi au rechargement d'un `.wd1772`. Le flux
    brut reste la source persistée. Validé : `tests/stx_writetrack_test.cpp` (flux forgé de
    3 secteurs relus à la place des 10 d'origine, données octet-exactes, round-trip
    sauvegarde→rechargement `.wd1772`).
  - Après WRITE TRACK, READ TRACK développe le flux de formatage conservé dans
    TRCK ou NTRK. Les écarts entre secteurs et les CRC faux restent en place.
    Les WRITE SECTOR suivants remplacent localement la marque, les données et le
    CRC du champ visé, avec les mêmes limites de chevauchement et d’index que sur ST.
    La reprise d’état et le remontage du compagnon suivent le même chemin.
    Sans ID exploitable, READ SECTOR renvoie RNF sans DMA et READ TRACK rend
    les octets écrits, par exemple une piste remplie de `$4E`.
    Bancs dans `tests/stx_written_track_logic.cpp` et `tests/fdc_mount_guard_logic.cpp`.
- **STX WRITE SECTOR A8/A9** : bit0 choisit la DAM FB/F8, restituée dans
  RECTYPE et READ TRACK reconstruit avec CRC régénérée sur la marque choisie.
  A9→A8 remplace aussi la métadonnée d’un overlay existant. F8 persiste via
  le supplément SECT `NDAM` + marque ; ancien SECT sans extension = FB.
  Un secteur à CRC données faux est réécrit avec un CRC juste et relu sans erreur
  (2026-10-20, le WD1772 ne contrôle que le CRC d'ID) ; CRC d'ID faux toujours refusé. Fusion locale
  des overlays dans l’image de piste décodée décrite ci-dessous ; images
  ST/MSA/DIM sans DAM persistante.
  États v45 inchangés : commande en vol conservée avec le même média monté,
  mais contenu des images et overlays hors snapshot, sans retour en arrière.
- **STX READ TRACK et overlays** : copie de l’image de piste décodée,
  puis remplacement local DAM/données/CRC pour les SECT identifiables sans
  ambiguïté. Parcours circulaire des champs coupés par l’index, strictement
  inférieur à un tour. Synchronisation zéro, ancrage ID aligné dans le dump,
  données non fuzzy et CRC d’origine concordants requis. Longueur, timing,
  gaps, ID/CRC et secteurs non ciblés conservés. Collisions circulaires,
  associations ambiguës et champs incomplets refusés ; aucune traversée de
  la fin artificielle d’un dump écrêté. Pas de reconstruction de secours ni
  de mutation de l’image source ou des fichiers hôtes.
- **STX WRITE TRACK et marque supprimée**. F8 devient le statut RECTYPE
  en lecture de secteur et reste F8 dans le flux READ TRACK. Seul un WRITE SECTOR
  ultérieur recalcule le CRC de ce champ. La relecture modélise les octets,
  sans prétendre reproduire les transitions magnétiques du support.
- **READ ADDRESS STX** (2026-10-18) : erreur CRC ID publiée après les six octets transférés,
  avant IRQ ; CRC de données seul sans effet sur cette commande.

### Écritures hôte, compagnon .wd1772 et reprises

- **WRITE TRACK (formatage) sur image .ST**. NeoST relit le flux MFM et vérifie les ID,
  les données et leurs CRC. Une piste complète de secteurs sains de 512 octets, numérotés
  de 1 à `spt` sur la bonne piste et la bonne face, rejoint immédiatement l’image.
  Sinon la commande réussit et la piste reste en mémoire (`stOverride`), sans écriture sur une
  autre piste ou face (STE_Test, test F). La réinterprétation en secteurs reste une extension NeoST ; une image ST
  ne représente pas les IDs mensongers ou dupliqués d’un flux protégé. Le bureau demande
  confirmation avant de perdre ces pistes à l’éjection, au remplacement ou à la fermeture.
  Les états avec médias les conservent.
  Sur une piste gardée en mémoire, READ TRACK restitue aussi les WRITE SECTOR
  ultérieurs, y compris après reprise. NeoST développe d’abord le flux de formatage,
  puis retrouve chaque champ par la position de son ID. Les octets `$F5`, `$F6`
  et `$F7` écrits par secteur restent littéraux. La marque `$FB` ou `$F8` et le CRC
  suivent le secteur réécrit. Un CRC faux sur un secteur voisin reste faux.
  Si la marque manquait, NeoST place les données après les 22 octets d’écart,
  12 zéros et la synchro ([B] WD177X-00, p. 1-10 et 1-12, empreinte dans `Fdc.cpp` ; WD1772-02, p. 1-36 et 1-38).
  [F] Pour un écart atypique, NeoST conserve la position d’une marque existante.
  Si le champ empiète sur l’ID suivant ou franchit l’index, READ TRACK garde
  le flux initial à cet endroit. Une capture avant et après WRITE SECTOR sur
  une telle piste avec un vrai WD1772 permettrait de préciser ces deux cas.
  Test de régression dans `writtenTrackArchiveCase` de `tests/fdc_mount_guard_logic.cpp`.
  Quand toutes les pistes de toutes les faces adoptent un même nouveau nombre de secteurs
  et que la géométrie sera reconnue au remontage, NeoST reconstruit l’image dans l’ordre
  des ID et remplace le fichier atomiquement (.ST, .MSA réencodée, .DIM complète).
  Une piste standard à géométrie inchangée est elle aussi enregistrée en une seule
  opération, quel que soit l’ordre des secteurs. Pendant un formatage partiel, le catalogue
  lit les pistes réécrites et suit la géométrie du nouveau secteur de boot. Un secteur
  absent, ambigu ou à CRC faux ne fait pas réapparaître les anciennes données.
  Le passage de 720 à 800 Ko fonctionne même si le programme formate la piste zéro en dernier.
  À la lecture d’un état autonome, une piste réécrite ne peut figurer qu’une fois
  par couple cylindre et face, sur une image à secteurs présente. Plusieurs secteurs
  peuvent porter le même ID à des positions distinctes. NeoST vérifie leur ordre,
  leur position et les quatre octets de l’ID dans le flux de formatage après expansion
  des commandes de CRC. Il contrôle la taille des données sans imposer leur contenu
  initial, car un WRITE SECTOR a pu les modifier entre le formatage et la sauvegarde.
  Un chemin contenant un octet nul ou un lecteur décrit de façon contradictoire
  fait échouer la lecture avant la recréation de fichiers et le remontage des disques.
  `--disk-ro` garde les changements en mémoire. Le retour arrière local peut franchir le
  formatage sur le même montage. Si les écritures hôtes sont activées, un état autonome
  doit aussi avoir la taille logique du fichier sur disque. Un état de 800 Ko ne peut
  donc pas valider un formatage resté en RAM alors que le fichier fait encore 720 Ko.
- **Conflits d’écriture sur ST, MSA et DIM complètes**. Avant de recopier un secteur,
  une piste ou toute l’image, NeoST compare le fichier entier à sa dernière version
  connue, en-tête DIM ou compression MSA compris. Si le fichier manque, a changé ou
  ne peut pas être écrit, les nouvelles données restent en mémoire. Le bureau avertit
  avant de les perdre. Une nouvelle écriture retente la recopie complète si le fichier
  d’origine a été rétabli. Cette vérification ne verrouille pas le fichier. Une modification
  concurrente entre la comparaison et l’écriture reste possible.
  Le retour arrière local partage la dernière version hôte connue entre les instantanés
  du même montage. S’il doit remonter une disquette éjectée, il refuse un autre contenu
  au même chemin, même de taille identique. Un remontage explicite avant le retour arrière
  établit une nouvelle référence. Dans ce cas, la capture suivante garde cette référence
  même si le retour arrière a rétabli exactement les octets invités d’un ancien instantané.
  Le numéro de génération d’une disquette ne vaut que dans la session du contrôleur
  qui l’a attribué. L’anneau vérifie les deux avant de réutiliser une copie. Une copie
  en mémoire provenant d’une autre machine passe par le résolveur du frontal comme
  un état autonome. Elle ne réactive pas la recopie interdite sur le média déjà monté
  et ne partage pas sa référence hôte avec la machine d’origine.
  Le retour arrière rétablit aussi l’alerte pour une écriture en attente,
  y compris après deux formatages ramenant l’image à sa taille initiale. Ces informations
  restent locales à la session. Le format des états autonomes est inchangé.
  Vérifications dans `--rewind-test`, `tests/fdc_track_id_location_logic.cpp` et les cas
  libretro `floppy_writes_toggle` et `floppy_writes_conflict`.
- **Reprise après échec de sauvegarde**. Une reprise locale peut retrouver exactement
  les octets déjà en mémoire alors que le fichier hôte diffère encore. Quand la recopie
  est réactivée ou les droits rétablis, reprendre le même instantané retente l’écriture
  en attente. Sur STX, IPF et CTR, cela vaut aussi pour un état autonome qui porte les
  mêmes écritures de secteur ou de piste, y compris un calque vide qui doit effacer
  le compagnon. Les états v1 sans calque laissent le compagnon intact.
- **Écritures STX persistées en fichier compagnon `.wd1772`** (port stx.c :
  `STX_WriteDisk`/`STX_LoadSaveFile`, conteneur **lisible par Hatari** — en-tête
  « WD1772 » v1.0 + blocs SECT/TRCK, multi-octets BE) : les 'write sector' (overlay
  par secteur, champs ID inclus) et 'write track' (flux brut de la piste) sont
  écrits AU FIL DE L'EAU dans `<image>.wd1772` (Hatari ne sauve qu'à l'éjection)
  et **restaurés au montage** (association SECT→secteur par piste/face/bitPosition,
  TRCK→piste). `Fdc::writeTrackStx` porté (`FDC_WriteTrack_STX`) : conserve le flux
  écrit et invalide les overlays secteur de la piste (le write track prime).
  NeoST réinterprète le flux en secteurs lisibles, contrairement au TODO Hatari
  (cf. « STX — densité HD/ED + ré-interprétation WRITE TRACK », plus haut). Une piste sans secteur impose une vue vide.
  Extension NeoST : une DAM supprimée ajoute `NDAM` + F8 après les données
  SECT, longueur de bloc ajustée, en-tête v1.0 conservé. Hatari saute ce
  supplément et lit les données ; une réécriture par Hatari/ancien NeoST
  peut perdre cette métadonnée. Les SECT normaux gardent leur format initial.
  L'image `.stx` d'origine n'est JAMAIS modifiée. Validé headless (boot 68k XBIOS) :
  Flopwr $CAFE → `.wd1772` créé (bloc SECT), remontage → « écritures restaurées »,
  Floprd → motif relu ; Flopfmt → bloc TRCK, md5 de la `.stx` inchangé.
- **Écritures STX/IPF dans les copies de média et l'état autonome** (2026-11-25, état v2) :
  `StxImage::overlayBytes`/`loadOverlayBytes` (le format `.wd1772` en mémoire),
  `copyBaseTo` (retour à l'image d'origine, durées de tour d'IPF conservées) ;
  `Fdc::copyMedia`/`writeMedia` portent l'overlay, `restoreMedia` le rejoue et réécrit ou
  efface le compagnon `.wd1772`. Un état v1 se relit, overlay du lecteur laissé tel quel.
  Dans un état, tous les blocs du calque doivent être lisibles et rattachables à l’image.
  Un seul bloc tronqué, inconnu ou incompatible fait refuser la reprise avant le chargement
  du corps et la modification des deux lecteurs. Au montage d’un compagnon sur disque,
  NeoST récupère toujours les blocs utilisables. En mémoire seule, revenir au calque
  du dernier montage ou de la dernière écriture réussie efface l’alerte de sauvegarde,
  même si le compagnon contient aussi des blocs étrangers.
  Avant de créer, remplacer ou effacer un compagnon, NeoST vérifie les droits et
  compare l’image de base aux octets du montage. Pour les IPF et CTR, cette comparaison
  porte sur le fichier CAPS original. Le compagnon doit lui aussi avoir gardé sa présence
  et son contenu depuis la dernière lecture ou écriture réussie. En cas de conflit, les
  données invitées restent en mémoire et le bureau avertit avant de les perdre.
  Pour supprimer un compagnon devenu vide, NeoST exige un fichier ordinaire inscriptible,
  y compris si le chemin passe par un lien symbolique.
  Un remontage explicite reprend les fichiers présents sur l’hôte. Si le retour arrière
  local doit remonter une disquette éjectée, il compare d’abord l’image et le compagnon
  aux références du montage précédent. Un changement, même à taille constante, fait
  refuser la reprise avant toute modification des lecteurs. Le budget du retour arrière
  compte ces références une fois par montage. Elles ne sont pas dans l’état autonome.
  La reprise refuse une image `.st`/`.msa`/`.dim` remontée dont la taille logique diffère de
  celle de l'état. Avant de réécrire une image déjà montée (état ou retour arrière), NeoST
  relit le fichier hôte et vérifie son format, sa taille logique et ses secteurs. La comparaison
  porte sur le contenu lu au montage, mis à jour à chaque écriture réussie sur l'hôte. Une
  modification externe est refusée avant de toucher à la session. Si les secteurs sur l'hôte
  correspondent déjà à l'état demandé, NeoST reprend la session sans réécrire le fichier.
  Après des écritures en mémoire seule, une reprise avec persistance activée restaure les
  secteurs qui diffèrent sur l'hôte, même si l'invité a déjà retrouvé leur contenu sauvegardé.
  La reprise en mémoire seule ne relit pas ce fichier. Avant toute réécriture lors d'une
  reprise, NeoST vérifie aussi que les images et les compagnons restent distincts, même si
  un lien créé depuis le montage fait désormais désigner le même fichier à deux chemins. Le compagnon
  garde les blocs d'un autre dump du même nom. Un compagnon lu mais partiellement décodable
  est copié en `.wd1772.bak` avant d'être récrit. Réécritures entières (`.msa`, `.wd1772`) par
  `util/HostFile` : liens suivis, droits
  gardés, lecture seule respectée. Tests : `tests/media_writeback_logic.cpp`.
  Test `stxOverlayStateCases` (`tests/fdc_mount_guard_logic.cpp`). Le retour arrière garde
  sa barrière `stxWrites` ([TODO](../TODO.md), « Retour arrière : franchir les écritures STX »).
- **FDC/ACSI, chasses du 2026-11-12** : écriture sans disquette → WPRT ; retour arrière qui ne réécrit que ce qui
  diffère ; image ACSI vérifiée par cible dans l'en-tête d'état. Restes de la chasse (2026-11-12) : WRITE TRACK d'une
  piste STX absente (blocs `NTRK`/`NSCT`, `StxImage::addTrack`), et depuis la chasse aux P3 tout WRITE SECTOR dont la
  position n'est pas celle d'un secteur d'origine (piste réécrite) en `NSCT`, qu'Hatari saute ; `$FF860E` en écriture
  seule sur Mega STE. Récit : [archive du CHANGELOG 0.6](archive/CHANGELOG_0.6.md), « Restes de la chasse » et « Deux chasses aux bugs, neuf lots de
  correction ».

## Disque dur GEMDOS (émulation HD façon Hatari)
- **Port complet de `gemdos.c`** (`io/GemdosHd.{hpp,cpp}`) : un dossier hôte est
  monté sur le premier lecteur après les partitions ACSI (**C:** sans image,
  **D:** après une partition, etc.). Les sous-dossiers explicites d’une lettre
  C..Z gardent leurs lettres, avec avertissement si elles chevauchent ACSI.
  Les appels GEMDOS (trap #1) sont interceptés et redirigés vers le système
  de fichiers hôte (POSIX). Activé par `--gemdos DIR`
  (headless), la clé `gemdos=` de `neost.cfg` (GUI, page Hard disks ou dossier déposé ; `NEOST_GEMDOS_DIR` prime le temps de la séance,
  sans être écrite dans `neost.cfg`, comme `NEOST_ACSI_IMG` pour `acsi=`, cf. `appconfig::persistableConfig`) ou `neost_set_gemdos` (WebAssembly,
  dossier de `Module.FS`). Exclusif d'une cartouche externe.
- **Par processus** (2026-11-11) : lecteur courant lu dans `p_curdrv` de la basepage,
  dossier courant rangé par basepage (hérité, oublié à Pterm), « X:NOM » relatif au dossier
  courant de X. Pexec 0 sous TOS 1.00/1.02 sans fuite.
- **Fforce, par processus** (2026-11-12) : vers un handle du TOS, le TOS tranche (relance par la cartouche) ;
  accepté, la redirection hôte tombe pour ce processus ; refusé, EIHNDL et la redirection reste.
- **Dates, attributs et noms** : Dcreate date le dossier à l'horloge du GEMDOS émulé, et la date d'un dossier
  ne change pas quand on y crée, détruit ou renomme une entrée (hors `hostTime`) ; Fdatime survit à un
  Fwrite ; attributs caché/système/archive persistés (natifs sous Windows, xattr `user.neost.tosattr`
  ailleurs) ; alias 8.3 `~N` pour deux noms hôtes tronqués pareil.
- **Codes d'erreur du vrai TOS** : fichier ouvert détruit (EACCDN / EINTRN), dossier, joker et lecteurs
  croisés ; séparateur final derrière un fichier et joker dans un nom à créer jugés comme le vrai GEMDOS
  (2026-12-03). Banc `tools/run_gemdos_ab.py` (disquette contre dossier sous trois TOS) : 79 écarts, tous
  de montage. Tests : `tests/gemdos_names_logic.cpp`.
- **Fichiers ouverts dans un état sauvegardé** : l'état se recharge après un Fsfirst refusé ou avec un fichier
  ouvert passé en lecture seule. L'état porte l'empreinte du CONTENU de chaque fichier ouvert
  (`io/GemdosContent`, tenue à jour par blocs de 4 Kio sur les Fwrite). Réécrit à taille égale,
  un fichier garde taille et date : l'état d'une autre session, ou un fichier changé hors de
  l'invité puis redaté, est refusé ; le retour arrière et l'anticipation de la même session se
  reprennent (le contenu, lui, ne remonte pas — sauf dans le module libretro, qui active le
  journal des écritures, `GemdosHd::setHostJournal`, cf. docs/LIBRETRO.md). Historique borné : 256 fichiers, 16 384 contenus
  par fichier ; au-delà, l'état est refusé. Windows n'a pas de date de changement : un fichier
  redaté pendant la session y passe inaperçu. Test : `tests/gemdos_content_logic.cpp`.
- **Mécanisme d'interception fidèle à Hatari** : cartouche système à `$FA0000`, vecteur GEMDOS `$84` détourné sans toucher
  aux lecteurs physiques, opcodes « illégaux » magiques (8 = GEMDOS, 9 = PEXEC, 10 = SYSINIT, port de `OpCode_*`) captés dans
  le gestionnaire d'instruction illégale de Moira (`illegalOpcodeHook`, `Cpu68k.cpp`, qui appelle `GemdosHd::handleOpcode`) et non avant `execute()`,
  sinon une IRQ prise juste après rejouait l'appel au `rte` ; opcodes `$0008`/`$0009`/`$000A`.
  Détail : [Disque dur GEMDOS (`GemdosHd`)](../DEV.md#disque-dur-gemdos-gemdoshd).
- **Démarrage automatique** (`neost-headless --auto A:\PRG.PRG`, port d'`inffile.c`
  d'Hatari) : au C-INIT de la cartouche, un DESKTOP.INF / NEWDESK.INF / EMUDESK.INF
  virtuel portant la ligne `#Z` est préparé, puis servi au Fopen du desktop, depuis
  n'importe quel lecteur (A: compris, rien n'est écrit sur la disquette). Sans
  `--gemdos`, la cartouche système est posée sans lecteur. TOS ≥ 1.04 et EmuTOS ;
  vérifié sous TOS 1.04, 2.06 et EmuTOS 192 (EMail 1.56 lancé depuis A:).
  Falcon sous TOS 4 (2026-12-04) : la résolution du `#E` de l'INF intégré est le mode de
  démarrage de la NVRAM, et non plus la basse résolution ST (EPlay 1.69 démarre en
  640 × 480).
  Sur le web, `neost_set_autostart` prépare la configuration du prochain
  démarrage à froid. Le TOS exécute le C-INIT de la cartouche système, puis
  le bureau lit l'INF virtuel. Le montage et le démarrage attendent la fin
  d'une instruction suspendue par JSPI. Banc `check_web_jspi.mjs --only gemdos`.
  Page publique (2026-11-24, issue #45) : bloc « Hard disk (GEMDOS) » — dossier de
  l'hôte copié en C: ou D:, D: vide, programme au boot, export `.zip` de C:/D: (méthode
  stockée) et rechargement d'une archive (stockée ou deflate, `DecompressionStream`) ;
  lien de cours `?hd=<archive>&boot=<programme>&mono=1` ; signal `window.neostReady` /
  `neost-ready` pour une page intégratrice. Banc `--only hdui`.
- **Coexistence ACSI/GEMDOS** : résolution commune dans Machine au montage,
  reset et boot, même si l’image ACSI est montée après le dossier. Aucun
  changement de lettre pendant les appels ordinaires ; handles fermés au reset.
  Montage refusé : ancien montage et handles conservés. Plus de lettre libre
  au reset (24 partitions ou davantage) : configuration/cartouche conservées,
  table GEMDOS vide pour laisser le TOS servir les disques physiques ; retrait
  ACSI puis reset rétablit le dossier. Interface : lettres effectives et avertissement
  uniquement sur les chevauchements des dossiers à lettres explicites.
  Comptage des quatre entrées racines DOS/Atari, agrégé par cible, comme Hatari ;
  pas d’exploration supplémentaire des chaînes de partitions XGM.
- **Appels portés 1:1** : Dsetdrv/Dfree/Dcreate/Ddelete/Dsetpath/Dgetpath,
  Fcreate/Fopen/Fclose/Fread/Fwrite/Fseek/Fdelete/Fattrib/Fdatime/Frename,
  Fsfirst/Fsnext (DTA + cache circulaire), Fforce, et **Pexec** (création de
  basepage par le TOS via la cartouche puis chargement+relocation du PRG depuis C:
  par `GemDOS_LoadAndReloc`, démarrage par un Pexec « just-go »). Table de handles
  internes (base 64), traduction de chemins ST↔hôte avec correspondance 8+3
  insensible à la casse, gestion `..`/`.`, jokers.
- **Validé headless** (EmuTOS 192 Ko, ST) : bureau « GEMDOS drives: ABC » avec l'icône **DISK C** ; un PRG de `C:\AUTO\`,
  lancé par Pexec au boot, lit `C:\HELLO.TXT` et écrit `C:\OUTPUT.TXT` à l'identique côté hôte (Pexec + Fopen + Fread +
  Fcreate + Fwrite + Fclose) ; sans `--gemdos`, boot inchangé (« GEMDOS drives: AB »).
- **`Fsfirst`/`Fsnext`, corrigés le 2026-10-19** : `.` et `..` rendus dans
  les sous-dossiers si le masque et les attributs les sélectionnent ; noms DTA
  exacts. À la racine, les entrées point restent absentes ; autres `.nom` ignorés.
  Une entrée disparue (`ENOENT`) est sautée, tandis qu’une autre erreur `stat`
  donne `EINTRN`, comme Hatari, au lieu d’une fausse fin de recherche `ENMFIL`.
- **`DESKTOP.INF` / `NEWDESK.INF` par défaut → `.TOS` lançable au bureau (2026-07-09)** :
  TOS 1.x (192/256 Ko) n'enregistre les `*.TOS` comme exécutables que si un `DESKTOP.INF`
  les déclare (`#F 03 04 *.TOS@`) ; TOS 2.x utilise `NEWDESK.INF`. Sans INF, double-cliquer
  un `.TOS` propose « imprimer ou voir » — comportement FIDÈLE (Hatari n'injecte l'INF que
  sur `--auto`/`--tos-resolution`). NeoST livre donc `gemdos/DESKTOP.INF` (TOS 1.x) et
  `gemdos/NEWDESK.INF` (TOS 2.x), templates Hatari, libellés FR, format exact (CRLF, `\032`
  de DESKTOP absent de NEWDESK). Vérifié : 1.62 lance un `.TOS` au double-clic ; 2.06
  applique l'INF et lance (autostart `#Z` en headless). Une ligne `#Z 01 C:\JEU.TOS@`
  démarre un jeu directement (attract / kiosk).
- **Résolution de chemin — passe « caractères invalides » (`onlyInvalid`)** (`addPathComponent`,
  port `add_path_component`/`Str_Filename_Invalid_Char`) : la conversion nom GEMDOS → chemin hôte
  fait désormais DEUX passes de masque séparées comme Hatari — d'abord la **troncature** 8+3
  (`*`, les `+` restant littéraux), puis les **caractères invalides** (`+`→`?`). Dans cette
  seconde passe un `?` ne matche QUE des caractères réellement invalides pour un nom Atari
  (`filenameInvalidChar`), au lieu de n'importe quel caractère → plus de risque d'ouvrir/écraser
  le mauvais fichier hôte quand un nom contient `: ? \ /` ou des points en trop.
- **Tampons et noms lus dans le port cartouche** (2026-10-20) : tampons et noms de fichiers lus aussi dans le port cartouche
  (`$FA0000-$FBFFFF`), comme le TOS ; codes d'erreur confrontés à `gemdos.c`.
- **Gros fichiers hôtes** (2026-12-06) : `Fread` borne la demande à la longueur restante
  avant toute conversion sur 32 bits. `Fseek` rend `ERANGE` et garde la position si le
  résultat dépasse le maximum signé de D0 (2 Gio − 1 octet). Test sur un fichier creux de
  4 Gio dans `tests/gemdos_names_logic.cpp`.
- **GEMDOS hôte, chasses du 2026-11-12** : processus tué par Ctrl-C purgé ; Frename, collisions de casse 8.3,
  Fforce vers un handle fermé, `--gemdos-ro`, fichiers datés par l'horloge émulée. Restes de la chasse (2026-11-12) :
  fichiers créés sur le lecteur hôte datés par le GEMDOS de la ROM (TOS 1.00 à 2.06, EmuTOS).
  Récit : [archive du CHANGELOG 0.6](archive/CHANGELOG_0.6.md).

## Audio

### YM2149 : registres, DAC, filtres

- **Reset PSG** (`YM2149::reset`, appelé par `Machine::reset()/hardReset()`) : R7 vaut zéro, comme les autres registres
  hors R14=$FF (lignes I/O actives bas toutes inactives, cf. `psg.c:223` → pas de sélection lecteur/face parasite au boot).
  La fiche met aussi R14 à 0 ([B] YM2149, Broches § 3 p. 3) : écart gardé, cf. `YM2149::reset`.
  Le silence vient des volumes nuls (le son ne persiste plus après un reset à chaud ou à froid, qui laissait sinon une
  tonalité bipée) ; latch, sélecteur, strobe et files audio réinitialisés sans callback de données.
- **Port A du PSG** : il pilote ses lignes quel que soit R7, contre la fiche ([B] YM2149 § (3) p. 6), parce que
  `what.if.game` charge ainsi sur le fer.
- **Filtre de sortie YM par machine** (`Machine::applyAudioPath`). Le ST et le Mega ST
  passent par le condensateur C10. Sur STE, [B] Atari C300780-001 rév. A du 3 octobre 1989,
  f. 5, GIL entre par R507 sur U507. La contre-réaction R502 (10 kΩ) en parallèle
  avec C506 (1 nF) donne un pôle à 15,9 kHz pour un amplificateur idéal.
  `applySteLowPass250` intègre le palier du DAC sur un pas de SCLK/32 et conserve
  la tension finale pour le pas suivant. Le Mega STE garde le filtre PWM.
  La bascule ST ↔ STE réapplique aussi la source de CLK2. Voir les
  [mesures de cadence](ATARI_FORUM_MESURES.md#séparer-cadence-et-forme-des-impulsions).
- **Tests YM2149** — `testYmEnvelopeShapes` vérifie les 16 formes sur la sortie
  brute du DAC, repli et maintien compris. `testYmAudioBlocks` vérifie que le
  découpage des blocs audio conserve les échantillons, avec changement de bruit
  et réécriture de R13. `testYmEnvelopeRestartEdge` réécrit la même valeur de
  R13 un cycle bus avant ou après un front de la grille interne 250 kHz et
  vérifie le redémarrage du motif et du diviseur dans le PCM. Reste ouvert :
  [TODO](../TODO.md#34-son--ym2149-dma-ste-microwire), « Phase de R13 entre le bus et la grille du YM2149 ». Ces scénarios s’inspirent des
  [tests de Jens](https://github.com/jenska/ym2149/tree/2c482fbd656cd2264f274400615668351dc2d03b/emulation).
  Deux différences comptent pour comparer les résultats. [D] Dans cette version,
  `tables.go:9` et `chip.go:210–223,462–480` avancent le compteur du bruit à
  250 kHz pour 2 MHz, et `chip.go:454–459` lit les bits 6 et 7 à 1 comme des entrées.
  [B] Yamaha YM2149, sept. 1992, § (2) et (3) p. 6, table 4 p. 8 (SHA-256
  `a4b946bf525fc1a7c6dec9e7662ce2342d3a3c627f980c7c3b1a396df7e91d20`).
  La fiche donne 125 kHz avant division par la période du bruit et 0 pour
  une entrée. NeoST applique cette cadence. La direction des ports reste
  partiellement modélisée dans `YM2149.hpp`.
- **YM2149** : 3 voies carrées + bruit, enveloppe (R11-13, formes via Continue/Attack/
  Alternate/Hold), vitesse d'enveloppe corrigée (diviseur de pas). Backend miniaudio (CoreAudio).
- **DAC non linéaire + porte ton/bruit + filtres de sortie** (port fidèle de Hatari `sound.c` ;
  verdicts de la comparaison dans [`HATARI_DIVERGENCES.md`](HATARI_DIVERGENCES.md)). Trois corrections dans `synthesize` :
  - **Table DAC 32×32×32 modélisée** (`YM2149_BuildModelVolumeTable`, [D] sound.c:618-680 @ 36a8acf0) en
    remplacement de la somme linéaire des 3 voies ÷ 3 : le DAC du YM2149 débite dans une
    résistance de charge commune ([B] schéma 1040ST C070787 rév. C, f. 1 : ANALOG A, B et C reliées, R8 1 kΩ à la
    masse ; STE C300780-001 rév. A, f. 2, R220), la sortie suit la loi non linéaire (2^-¼)^(n-31) ([D] sound.c:629-641
    @ 36a8acf0 ; [B] YM2149, Yamaha 1992-09, YM2149_199209.pdf sha256 a4b946bf, § 2 Fig. 1 p. 8 : conversion logarithmique d'une
    voie seule, graduations peu lisibles sur le scan) → empiler des
    voies n'additionne PAS les amplitudes (3 voies pleines ≈ ×1, pas ×3), et un volume « moyen »
    (index 8) est ~23 dB sous le plein volume. Index `(idxC<<10)|(idxB<<5)|idxA`, table normalisée
    construite une fois. Remplace l'ancienne table 1D `ymout1c5bit`.
  - **Combinaison ton+bruit par ET LOGIQUE** (porte) au lieu d'une moyenne arithmétique
    ([D] sound.c:1100-1112 @ 36a8acf0) : la porteuse hache le bruit → bruitages ton+bruit (explosions, moteurs)
    rendus correctement. Voie désactivée ⇒ terme toujours haut.
  - **Filtres de sortie analogiques du ST** : passe-haut sous-sonique ~15 Hz anti-DC
    (`Subsonic_IIR_HPF`, [D] sound.c:385-412 @ 36a8acf0 — indispensable car la table DAC est unipolaire :
    couplage AC du vrai HW ; 15 Hz est un choix d'émulateur, le fer coupe sous 2 Hz, [B] schéma STE f. 5) et passe-bas selon la machine (ci-dessus). État des filtres remis à zéro au reset.
  - Niveau de sortie aligné sur Hatari (`YM_OUTPUT_LEVEL=0x7fff` → float) : ~6 dB sous l'ancien
    modèle linéaire mais c'est le vrai niveau du DAC ST ([D] sound.c:247 @ 36a8acf0 pour la constante ; [E] pour
    « vrai niveau », aucune mesure de la tension de sortie n'est citée) ; jamais clampé (3 voies pleines crêtent
    à ±0.5, transitoire d'attaque ≤1.0).
- **Demi-amplitude YM sur STE/Mega STE** (`YM2149::setOutputScale`, port de `YM_OUTPUT_LEVEL>>1`,
  sound.c:782-786) : le mixeur STE met le YM à ½ amplitude pour laisser la marge au son DMA →
  plus d'écrêtage dur quand YM + DMA jouent fort ensemble.
  Posée par `Machine` selon le type machine (ST/Mega ST = pleine amplitude, pas de DMA), et suivie
  par la bascule auto STE→ST des TOS ≤ 1.04 (`adjustMachineForTos`). Non remise à zéro par reset.
  Le YM du STE ressort pourtant à pleine amplitude : comme Hatari, qui double les gains du LMC1992 (`left/right_gain × 2`,
  dmaSnd.c:1152-1153/1460-1461), `kLmcMakeup = 2.0` dans `gainLeft/gainRight/masterGain` (`DmaSound.cpp`). Le canal DMA porte
  `kDmaGain = −0,087` depuis le 2026-12-27 (schémas du STE, du Mega STE et du TT) ; signe négatif : le LMC1992 inverse le
  DMA (dmaSnd.c:520-535). **Validé** : cloche/keyclick GEM (EmuTOS, YM pur) — ratio RMS STE/ST = **1.000** ; musique
  Rick Dangerous II STE saine, pas d'écrêtage.
- **Fidélité I/O du PSG** (port de `psg.c:252-358`) : sélecteur de registre stocké sur **8 bits non
  masqués** ; registre **≥ 16 → écriture ignorée, lecture 0xFF** (le YM2149 n'a que 16 registres ;
  compat *European Demo* qui « désactive » le PSG ainsi). **Masquage à l'écriture** des bits inutilisés :
  tons grossiers A/B/C (R1/3/5) + forme d'enveloppe (R13) sur 4 bits ; ampli A/B/C (R8/9/10) + bruit (R6)
  sur 5 bits → la relecture renvoie la valeur masquée, comme le matériel. `$FF8802` reste **relisible**
  (read-modify-write `bclr/bset` du port A, RMW des cartouches de diagnostic). ⚠ Choix délibéré : [B] BC1 = 0 à cette
  adresse (1040ST f. 1, ST-4081 f. 3), le fer ne relit donc pas le registre. Revalidé : batterie `Z` du diagnostic ST
  (RAM/ROM/Clavier/**Audio sweep A·B·C**/Timing) **byte-identique**.
- **Miroir matériel du YM2149** : tout `$FF8800-$FF88FF` (et plus seulement `$FF8800-03`) est routé
  vers le PSG (décodage `addr & 3`, wait-states inclus), comme le shadow PSG d'Hatari (`ioMem.c`
  `IoMem_Init`). Cf. `docs/HATARI_DIVERGENCES.md` (BU1). Sur 68000, chaque cycle de bus attend un cycle
  ([B] ST-4081 f. 8) : les 15 durées relevées sur STF sont retrouvées, `clr.b` et `tas` compris.
- **Son — S4 : table DAC YM MESURÉE par défaut (comme Hatari)** : le rendu des 3 voies passait
  par le seul « modèle de circuit » (`YM2149_BuildModelVolumeTable`) alors que le DÉFAUT
  d'Hatari est `YM_TABLE_MIXING` — la table 16³ mesurée sur un vrai ST par Paulo Simoes
  ([A] 1040 STF de 1986, TOS 1.0, entrée ligne d'un PC : Atari-Forum p190278 pour le protocole, p182287 pour les tables ;
  [relevé](ATARI_FORUM_MESURES.md#niveaux-fixes-du-ym2149-tables-de-paulo-simoes))
  (`ym2149_fixed_vol.h`, © 2012, **vendorisé** dans `src/core/`) interpolée en 32³ par moyennes
  géométriques (port exact d'`interpolate_volumetable`, [D] sound.c:506-543 @ 36a8acf0). L'interaction
  NON-LINÉAIRE réelle des 3 voies (timbre/balance des accords) remplace le modèle ;
  `NEOST_YM_MIXING=model` rebranche l'ancien pour A/B. Indexation plate 1:1 (idx = A|B<<5|C<<10
  ≙ `ymout5[Tone3Voices]`), normalisation ≙ `YM2149_Normalise_5bit_Table` (le niveau STE ÷2
  restant porté par `outScale_`).

### Son DMA du STE : FIFO, compteur, XSINT

- **Sortie STÉRÉO + panoramique LMC1992 + son DMA horodaté** (`src/audio/Audio.{cpp,hpp}`,
  `src/core/DmaSound.{cpp,hpp}`, `YM2149.{cpp,hpp}`) — la chaîne native passe en **2 canaux
  entrelacés** : le son DMA STE conserve sa vraie image **L/R** (au lieu d'être moyennée) et
  les gains gauche/droite du LMC1992 réalisent le **panoramique** (`mixStereo`, `gainLeft/
  Right`, `applyToneStereo`). En plus, les transitions PLAY/STOP du DMA sont **horodatées au
  cycle** (`setCycleClock`/`recordEvent`) et rejouées par segments (modèle « push » du YM) →
  un **bruitage one-shot court** intra-trame n'est plus avalé et la **queue d'un sample** n'est
  plus écrêtée par l'effacement CPU du bit PLAY. Le PSG gagne aussi le **read-latch `$FF8800`**
  et le **strobe Centronics** (port B). Chemin mono WASM inchangé. Boot ST/STE non régressé.
- **RESET et fin de trame du son DMA (STE, 2026-11-12, RESET revu le 2026-12-05)** : l'instruction RESET
  arrête la lecture et remet SFB, les deux étages de la fin et le compteur à 0 (`DmaSound::resbReset`, [B]
  schéma STe C300780-001 f. 1 et 4, ST-4081 f. 9, 7, 1, 13, 14, 17 : PORB suit la broche RESET) ; de même
  sur Mega STE depuis le 2026-12-28, avec `$FF8E21` et le SCC ([B] schéma rév. 2 f. 1, 2 et 5) ; fin de trame datée par `Scheduler::DMASND` au fetch du dernier mot, à la sortie de DE
  ([B] f. 20) ; Mega STE au HBL.
- **Bit PLAY ($FF8901) auto-effacé en fin de trame DMA one-shot** dans le MOTEUR DMA
  (fin de trame détectée AU FETCH dans `DmaSound::fifoRefill`, port
  `DmaSnd_EndOfFrameReached` dmaSnd.c:510) et plus
  seulement dans le mixeur hôte (qui ne tourne pas en headless). Le handler VBL du TOS
  surveille ce bit (détection moniteur/son) : un PLAY collé déclenchait un RESET en
  boucle — la démo STE **Faster** rebootait au lieu d'entrer en course.
- **Registre scratch $FF8920** : octet relisible sans interception sur STE/Mega STE,
  conservé au reset du composant et dans les sauvegardes v42, même non nul.
  $FF8900 pair rend zéro ; début/fin DMA restent masqués à $3F sur l’octet haut
  pour les configurations supportées (RAM ≤4 Mo).
- **Compteur de trame DMA LIVE cycle-exact** (`DmaSound::liveCounter`, équivalent du
  `Sound_Update` en tête de `DmaSnd_GetFrameCount`) : `$FF8909/0B/0D` sont désormais
  dérivés de l'**horloge émulée** (trame latchée au démarrage — début/fin/cycle de
  départ, comme `DmaSnd_StartNewFrame` — puis position = écoulé × fréquence, bornée à
  la fin de trame ; l'événement DMASND gère repeat/arrêt). Avant, le compteur ne
  bougeait qu'au rythme de la synthèse audio HÔTE : **figé en headless** (mix jamais
  appelé) et imprécis pour les lecteurs qui le POLLENT pour se synchroniser. Validé
  par mini-ROM (trame $1000-$2000 mono 50066 Hz : $107D→$10FA→$1177 à ~20 000 cycles
  d'intervalle = 125 octets exacts ; avant : figé à $1000).
- **Anti-repliement du canal DMA** (port `DmaSnd_LowPassFilter`, dmaSnd.c:1316-1329) :
  FIR 3 points (1,2,1)/4 appliqué à CHAQUE octet tiré **à la cadence DMA** quand elle
  dépasse la fréquence de sortie hôte (50066 Hz → 48 kHz) ; filtre coupé = retard d'un
  échantillon ×4 (gain/latence constants, « divide by 4 » d'Hatari au mixage). Au
  passage, l'octet courant est TENU entre deux pas DMA (plus de relecture RAM par
  trame de sortie).
- **Son DMA STE** (`DmaSound`, `$FF8900-$FF8925`) : échantillons 8 bits signés en RAM
  (6.25/12.5/25/50 kHz, mono/stéréo, play/repeat, compteur d'adresse), mixé au YM2149.
  **Ligne XSINT** datée (`Scheduler::DMASND`) : GPIP7 change sans délai d'horloge.
  [B] Atari STE C300780-001 rév. A (3 oct. 1989, `extern/mistery/doc`, SHA-256 408a1394…), f. 2 :
  TAI reçoit QH du 74LS164 U900. La descente arrive immédiatement par /CLR et reste le front de
  comptage par défaut (AER GPIP4 = 0, IRQ canal 13). La montée attend le huitième front de CLK2
  (28 à 32 cycles du bus sur la grille émulée). [B] Même câblage sur [Mega STE rév. 2, f. 3](https://wizztronics.com/wp-content/uploads/2024/03/Recovered-Mega-STe-Rev2-1.pdf#page=3)
  (20 avr. 1990, SHA-256 eda181ef…) avec U309A et U307, sans dépendance au réglage 8/16 MHz du CPU.
  [F] Phase de CLK2 à mesurer sur les cartes. L'état v98 sauvegarde le front en attente sur les deux modèles.
  Banc de régression `python3 tools/run_ste_dma_audio.py` (palier complet). Une cartouche génère
  un signal périodique à 50 kHz sur STE et Mega STE et vérifie les dates des requêtes Timer A
  et leurs acquittements sur les deux fronts. Avec les médias locaux, le banc rejoue aussi
  *Just Musix 2* à 25 kHz (Timer A en mode délai) et *Lethal Xcess* à 12,5 kHz
  (front descendant au dernier fetch). Il vérifie l'absence de fenêtres de silence dans le
  canal gauche du WAV pour les extraits retenus. `--out` conserve le journal et les WAV.
- **Fidélité DMA STE** (port de `dmaSnd.c` ; écarts dans [`HATARI_DIVERGENCES.md`](HATARI_DIVERGENCES.md)) :
  - **Cas `start==end`** (`DmaSnd_StartNewFrame`, dmaSnd.c:471-480) : trame vide + repeat off →
    arrêt SANS lever XSINT (`startNewFrame()`), corrige le GPIP7 figé HAUT (détection moniteur
    faussée, demos start==end type Amberstar cracktro).
  - **Adresse de trame à l'arrêt** = `startAddr`, pas la dernière position lue (`DmaSnd_GetFrameCount`,
    dmaSnd.c:756-759).
  - **Reset à chaud vs à froid** : le LMC1992/Microwire n'a pas de broche de reset → ses volumes/
    mixage PERSISTENT au reset à chaud (`reset(bool cold)`, propagé par `Machine::reset/hardReset`).
- **Son — S2 : FIFO 8 octets du DMA STE fetchée AU FAISCEAU (2026-07-07 soir)** : port complet
  du modèle Hatari (`DmaSnd_FIFO_*`, `DmaSnd_STE_HBL_Update`). Le DMA fetche des MOTS dans une
  FIFO anneau de 8 octets entretenue à **chaque HBL** (`DmaSound::onHbl` ← `Machine::onHbl`,
  ≙ video.c:3340) ; la consommation DAC est datée au reste fractionnaire (`updateDac` ≙
  `Sound_Update`) et **capture les octets tirés** dans un anneau fixe que le rendu audio
  consomme — `mixStereo`/`mix` ne relisent PLUS la RAM en fin de trame. Conséquences fidèles :
  un programme qui **modifie le tampon pendant la lecture** est correct (Mental Hangover,
  Power Up Plus) ; la **fin de trame tombe au FETCH** du dernier mot (XSINT/Timer A en avance
  ≤ 8 octets, comme le vrai HW ; datée par `Scheduler::DMASND`, cf. « RESET et fin de trame du son DMA ») ; le compteur
  `$FF8909+` montre l'adresse de **fetch** après synchronisation (≙ `DmaSnd_GetFrameCount`) ;
  passage mono→stéréo réaligné sur frontière paire (`fifoSetStereo`). Piège : la dette de
  rééchantillonnage du rendu hôte est PLAFONNÉE à 1 octet en sous-alimentation, sinon le
  rattrapage saute des octets en rafale (mesuré : 21 % d'octets B au lieu de 33 % sur l'étalon).
  Depuis le 2026-10-20, chaque événement (PLAY, MODE…) porte aussi l'index d'écriture de
  l'anneau de capture à son instant (`DmaEvent.capW`). `mixStereo` borne la consommation de
  chaque segment au repère de l'événement suivant. Un PLAY en milieu de trame (DMA au repos)
  ne fait plus rendre dès l'échantillon 0 les octets tirés après l'écriture, et les octets
  capturés après un changement de MODE ne sont plus lus dans l'ancien format.
  Étalon `tools/make_dmasnd_test.py` (tampon modifié en milieu de trame) : NeoST tire **33,3 %** de mots B contre **33,2 %** sous
  Hatari. Trace `NEOST_DMASND_TRACE=1` :
  [Sondes audio et base de temps](../DEV.md#sondes-audio-et-base-de-temps-neost_dmasnd_trace-neost_mw_trace-neost_qdelta_diag-neost_blit_trace).
- **Son, chasses du 2026-11-12** : `$FF8920` relu 0 ([B] manuel TT) ; Pro Sound sans clic au chargement d'état.
  Récit : [archive du CHANGELOG 0.6](archive/CHANGELOG_0.6.md).

### LMC1992 et Microwire

- **LMC1992 / Microwire** (`$FF8922/24`) : décodage commande série 11 bits, volume
  maître + G/D (gain), basses/aigus ±12 dB (shelves premier ordre Savinkoff ;
  codes de tonalité **13-15 saturés à
  +12 dB** comme la table `LMC1992_Bass_Treble_Table` de Hatari, au lieu de +14/+16/+18). **Shift série** `$FF8922`
  (16 décalages de 8 cyc, `Scheduler::MICROWIRE` — les diags qui pollent jusqu'à 0 OK).
  **Retard Microwire corrigé** : rattrapage borné à 16 fronts sur leur grille
  d’origine lors d’un callback tardif ou avant accès Data/Mask. Départ à liveNow+8, fin après
  128 cycles ; écritures occupées rejetées et mot haut/bas préservés. Décodage
  unique après les seize pas. [B] Atari, *STE Developer Information Addendum*,
  25 mai 1989, p. 26–27, et LMC1992 TL/H/10789, déc. 1994, p. 9. L'adresse
  binaire 10 et les neuf bits de données doivent chacun être contigus.
  Le masque peut laisser un espace entre eux, comme `$C1FF` dans *Pacemaker*.
  [F] Pour un masque qui finit avant le bit 0, relever ENABLE, CLK et les
  sorties GIL/GIR sur STE pour dater la prise en compte du mot.

  **Registre de mixage (reg 0)** (`DmaSound::lmcYmFactor`, 2026-11-27, [B] LMC1992 p. 10
  et schéma STE f. 5) : `00` → YM coupé (depuis le 2026-12-26 ; les −12 dB de l'addendum de 1989 ne sont pas câblés), `01` → YM + DMA, `10`/`11` → DMA seul, que le DMA joue ou
  non (le LMC1992 suit le DAC). TOS 1.62, 2.06 et EmuTOS programment `01` au boot (vérifié) ; le
  défaut à froid est `01` pour la même raison.
- **Microwire DATA octet** : l’autre octet vient du registre visible décalé,
  sans réutiliser l’ancienne commande terminée. Déclenchement octet haut/bas,
  staging mot/long, rejet occupé, rattrapage tardif et commandes LMC conservés.

### Chaîne hôte : modèle push, anneau, web

- **Cadence du bureau et son** (`gui/App.cpp`) : boucle de rattrapage — chaque itération du bureau exécute autant de trames
  émulées que le temps réel l'exige (`emuNext` repoussé de la durée ÉMULÉE de chaque trame, géométrie 50/60/71 Hz ; garde-fou
  de 4 trames après une pause), l'affichage saute les trames intermédiaires. VSync actif depuis le 2026-08-14 : le sommeil
  vise `emuNext` en absolu, plafonné à 20 ms. **Mesuré : 0 underrun en 20 s.** Diagnostic : compteur d'underruns atomique et
  message stderr avec la cadence observée (`[Audio] underrun anneau … trames/s`).
- **Bibliothèque et audio (bureau)** : le scan des dossiers et la lecture des
  empreintes d'images tournent en arrière-plan. Le bureau garde la liste précédente
  pendant l'actualisation et relève le résultat sans attendre le scan. Un balayage
  périodique long pouvait vider l'anneau audio même si la boucle rattrapait ensuite
  son retard et affichait 50 trames/s en moyenne.
- **Modèle « push » horodaté + anneau émulation→audio** (le son est désormais GÉNÉRÉ sur
  le thread d'émulation, à l'horloge CPU, et le thread audio ne fait plus que recopier) :
  - **Écritures PSG horodatées** : `YM2149::write8` enregistre chaque écriture de registre sonore
    (0-13) avec son cycle CPU dans la trame (horloge câblée par le frontend, `Machine::frameRelCycle`).
  - **Synthèse par rejeu** (`YM2149::synthesizeFrame`) : rejoue ces écritures à leur position exacte
    (cycle → échantillon), en synthétisant par segments → capture les modulations SOUS-BUFFER
    (digidrums, sync-buzzer, arpèges très rapides) que l'ancien modèle « pull » (une lecture des
    registres par buffer audio) ratait complètement (testé : modulation rms 0.31 vs 0.00 en legacy).
  - **Anneau SPSC lock-free** (`SampleRing`, 32768 ech.) émulation→audio : `Audio::produceFrame` (après
    `runFrame`) génère PSG+DMA+LMC+lecteur, clampe et empile ; `Audio::render` (callback miniaudio) ne
    fait que drainer (plus aucune course sur l'état de synthèse).
  - **Amorçage + asservissement** (corrige « la musique démarre 30 s trop tard, seuls les drums au
    début ») : le consommateur attend un coussin de ~85 ms avant de jouer (sinon on draine un anneau
    quasi-vide en underrun permanent où seules les transitoires passent). Après le premier départ,
    un underrun ne ré-amorce plus qu'environ 20 ms (au moins un bloc backend), ce qui évite de
    masquer une note entière ; le producteur calibre le nombre d'échantillons par report fractionnaire + un
    asservissement proportionnel (|adj| ≤ 8 ech., < 0,8 % de hauteur) qui remplit vite à l'amorçage
    et recale ensuite. Latence régime ~80 ms, stable. **Validé à l'oreille sur _Magic Pocket_.**
  - Le modèle push n'est armé que si le frontend pose l'horloge (`setCycleClock`). **Les TROIS
    frontends le posent désormais** : GUI, headless (`--sound-dump`) et WASM (2026-08-11 — il
    était resté sur `synthesize` direct, ce qui aplatissait tous les samples).
  - **Chaîne de mixage UNIQUE** (`core/AudioMix.cpp`, 2026-08-11) : YM horodaté → DMA STE
    horodaté → HPF → gains/tonalité LMC1992. Elle était recopiée dans les trois frontends, et
    c'est la copie web qui avait dérivé. Extraction prouvée neutre : `--sound-dump` avant/après
    donne des WAV identiques au bit près.
- **Son de la machine en WASM — modèle « push », stéréo** (2026-08-11) : le cœur produit
  le son PAR TRAME ÉMULÉE (après `runFrame`, chaîne `core/AudioMix.cpp`) et le remet à la
  page (`neost_audio_open/close/set_queued`, `neost_set_volume`) ; sortie par **AudioWorklet**
  (mixage sur le thread audio, insensible aux à-coups du thread principal) avec repli
  automatique sur `ScriptProcessorNode`. File d'attente à coussin de 90 ms, amorçage,
  asservissement de débit (±8 ech./trame) sur la profondeur de file renvoyée par la page,
  garde-fous anti-enflement quand le contexte est suspendu, curseur de volume (rampe
  anti-clic côté cœur). **Avant** : synthèse mono NON horodatée tirée par le nœud audio →
  digidrums et bruitages courts aplatis (« les samples ne s'entendent presque pas »).
  Étalon digidrum (`tools/make_digidrum_test.py`) :
  [Sondes audio et base de temps](../DEV.md#sondes-audio-et-base-de-temps-neost_dmasnd_trace-neost_mw_trace-neost_qdelta_diag-neost_blit_trace).

### Bruits du lecteur

- **Bruits mécaniques du lecteur** (immersion, pas du matériel) : jeux d'échantillons, réglages et puits du FDC dans
  [Bureau : modèles, profils, CRT, son](#bureau--modèles-profils-crt-son), puce « Bruits du lecteur sur le bureau ».

## Bus, bus error & cartouches de diagnostic
- **Modèle bus error = port fidèle Hatari** ([D] tables ioMemTabST.c et ioMemTabSTE.c, ioMem.c:835-867 pour les gestionnaires de faute, 477-481, 544-548 et
  614-618 pour la règle mot/long, @ 36a8acf0) : liste blanche des registres câblés par modèle (`Bus::buildIoFault`), règle mot/long
  (`busFaultN`). Règle complète : [Le Bus](../DEV.md#le-bus).
- **Fenêtre ROM complète** (`Bus::romWindowSize`, port `memory.c` map_banks ROMmem) :
  une ROM à `$E00000` répond sur TOUT `$E00000-$EFFFFF` (1 Mo, 16 banques), pas
  seulement sur la taille du fichier — lire au-delà du TOS chargé renvoie 0 (tampon
  Hatari) SANS bus error ; les ÉCRITURES fautent sur toute la fenêtre. ROM historique
  `$FC0000` : 3 banques = 192 Ko (= le fichier). Le cache Mega STE cache toute la
  fenêtre en lecture (comme Hatari `$E00000-$F00000`).
- **DMA via le plan mémoire** (`Bus::dmaRead8/dmaWrite8`, port
  `STMemory_DMA_ReadByte/WriteByte`) : les accès RAM du FDC (FIFO 16 octets), de
  l'ACSI et du son DMA STE traversent désormais le MÊME plan mémoire que le CPU —
  traduction MMU / aliasing de banques inclus, ROM lisible — au lieu de `ram[]`
  physique. Jamais de bus error côté DMA : lire une zone fautive renvoie 0
  (`DMA_READ_BYTE_BUS_ERR`), y écrire est perdu. Pas de wait states ni de test
  superviseur (protections propres aux accès CPU, équivalent `BusMode` d'Hatari).
- **Double bus fault → halt CPU** (Moira : exception `DoubleFault` + `HALTED`) au
  lieu de segfault hôte → le headless peut vider trace + série.
- **Bus — miroirs 24 bits en écriture mot/long** : adresse normalisée
  avant le chemin atomique blitter ; contrôle/skew restent simultanés aux
  miroirs. Correction d’API Bus/outils ; Moira masquait déjà les cycles CPU.
  Largeur MMIO restaurée et rebouclage au-delà de `$FFFFFF` conservés.
- **Bus — largeur d'accès `ioAccessWidth_` non fuitée par le blitter** : `write16`/`write32`
  restaurent la largeur sauvegardée avant leur `return` de la branche blitter ; sans ça, après le
  1ᵉʳ blit mot, les bus-errors d'accès **octet** ($FF9200/lightpen/FDC) restaient désarmées en
  permanence. Cf. `docs/HATARI_DIVERGENCES.md` § 7 (BUS-LEAK).
- **Séparation user/supervisor** (`Bus::busFaultN(addr, n, write)`), pour tous les modèles : règle dans
  [Le Bus](../DEV.md#le-bus). Validé : ROMs de test (lecture `$400` en user → handler
  de bus error atteint, écriture ROM en superviseur → idem) ; étalons
  ST/STE/MegaSTE inchangés (EmuTOS/TOS ne violent jamais ces protections).
- **Bus map gaté par modèle** : sur Mega ST `$FF8002-$FF800D` est void (pas de faute)
  contrairement au ST (`IoMem_FixVoidAccessForMegaST`).
- **Décodage STE d'après la netlist Atari du GST MCU (4081)** (2026-10-22) : ROM $E00000-$EBFFFF,
  /ROM5-/ROM6 ($D00000-$D7FFFF) et /ROMP ($FE0000-$FE1FFF) en bus ouvert, registre
  « gamecart » `$FF9000` (port cartouche déplacé en $D80000-$DFFFFF ; $FA0000-$FBFFFF faute
  et ne rend rien à l'hôte ; extensions du port relogées avec lui), `$FF8001` sur 4 bits,
  banque « 11 » = 2 Mo. [B] ST-4081 (ST4081S.PDF, sha256 935c4dd9) : feuille 2 pour les sélections ROM (porte AF8
  « ROMXB », P2022 à P2036), feuille 10 pour la bascule GAMECART, feuille 18 pour RS3 et RS2.
  Détail → `docs/HATARI_DIVERGENCES.md` § 7.
- **STE (netlist 4081)** (2026-10-22) : délai de bus error, pads en lecture seule, `$FF8901`, fin du son
  DMA figée par trame. [B] ST-4081 (même pièce) : feuille 11, /BERR au 64ᵉ front de 8 MHz après /AS ; feuille 10, pads
  (JOYWE) ; feuille 14, second étage de la relecture de fin. `$FF8901` : feuille 13, quatre bascules de
  contrôle (PD105 à PD108, dont SNDON et SFREP) relues sur D3-D0, D7-D4 reliés à VSS.
- **Bus STE** (2026-11-04) : latence de DTACK par zone mesurée sur le GSTMCU et lue sur la netlist ST-4081. `$FF8920-3F` passe par le créneau de la RAM, `$FF820A`
  n'y passe plus. Ni la vidéo, ni le son, ni le rafraîchissement n'ajoutent d'attente au CPU. → `docs/CYCLE_ACCURACY.md` § 5
- **Registre absent : la dernière faute retenue par le `Bus`** (2026-11-25) :
  `lastMissingIoFault`, `lastMissingIoPc`, `lastMissingIoVector`, `missingIoFaults`, posés
  par l'étage « carte ioMem » de `busFaultNSlow` (pas la protection superviseur ni une
  écriture interdite) avec le PC de l'instruction et le vecteur 2 en vigueur. Diagnostic
  hors état ; sert la machine automatique du cœur libretro (le CPU ne garde que sa dernière
  faute, qu'un double défaut écrase).
- **Écritures perdues hors de la RAM** (2026-11-26) : `Bus::lastVoidWrite`,
  `lastVoidWritePc`, `voidWrites` — écriture CPU dans l'espace RAM hors des banques
  peuplées, par une instruction en RAM (le sondage des banques et les bombes du TOS partent
  de la ROM). Diagnostic hors état ; sert la mémoire automatique du cœur libretro.

**Résultat** : les **3 cartouches** (`ST_Diagnostic`, `STE_Test`, `MegaSTE_Diagnostic`)
atteignent leur menu et passent leur batterie de tests internes (Z) **sans erreur**,
avec un vrai TOS. Restes (« Hard error »/VME/FPU) = périphériques absents,
fidèles à Hatari, pas des bugs.

## Blitter

État courant, rangé par sujet. Banc au cycle et défauts corrigés : [STBLITTER_BENCH.md](STBLITTER_BENCH.md). Écarts voulus avec
Hatari : `docs/HATARI_DIVERGENCES.md` § 8. Domaines d'horloge du Mega STE : [HATARI_MEGASTE_AUDIT.md](HATARI_MEGASTE_AUDIT.md).

### Blitter : moteur de données et registres
- **Moteur de données** (`Blitter.cpp`, port Hatari) : HOP, LOP 16 ops, FXSR/NFSR, skew, smudge,
  halftone, endmasks, comptes X/Y, incréments signés. Reset chaud : RAM
  halftone et pipeline source conservés comme Hatari ; remise à zéro froide
  déterministe conservée comme convention NeoST, sans mesure power-on. Présent Mega ST/STE/Mega STE,
  absent STF.
- **Blitter — compteur X/Y à 0 = 65536** (port `Blitter_WordsPerLine_WriteWord` /
  `Blitter_LinesPerBitblock_WriteWord`) : un compteur de mots/lignes écrit à 0 lance un transfert
  **maximal** (65536), et non un blit « vide » avorté. **Accès OCTET aux registres MOT ignoré**
  (`off < 0x3A` ; seuls HOP/LOP/contrôle/skew sont accessibles en octet, cf.
  `Blitter_CheckAccess_Byte`). Boots STE/Mega STE pixel-identiques. Cf. `docs/HATARI_DIVERGENCES.md` (B1, BL2).
- **Blitter — icônes GEM correctes (Mega ST/STE)** : les icônes de fenêtre du bureau
  (TOS/EmuTOS) étaient corrompues (franges rouge/cyan, plans désalignés). Trois correctifs
  de fidélité Hatari, validés **byte-identiques** au VDI logiciel (mode `st`) sur les deux
  cœurs (capture bureau Pirates + TOS 1.02 FR, `megast` vs `st` = 0 octet) :
  - **Écriture mot/long ATOMIQUE du registre contrôle** (`Bus::write16/32`→`Blitter::write16/32`).
    *Le bug principal.* `move.w …,$FF8A3C` pose contrôle (BUSY, octet haut) **et** skew
    (`$FF8A3D`, octet bas) ; l'ancienne décomposition octet-par-octet déclenchait `run()`
    sur l'octet de contrôle **avant** l'écriture du skew → le blit du plan 0 partait avec
    le **skew périmé** de l'opération précédente, désalignant le plan 0 des plans 1-3.
  - **`bus_word`** (dernier mot du BUS : lecture src/dst **et** écriture dst, cf.
    `Blitter_ReadWord/WriteWord`) réinjecté par NFSR — et non plus la dernière source.
  - **2ᵉ passe du cas spécial NFSR** (`x_count==1`) après l'écriture + **persistance** du
    registre à décalage `buffer`/`bus_word` entre blits (remis à 0 au seul reset matériel).
- **Accès bus du blitter = modèle DMA** (audit ligne à ligne contre `blitter.c`, 2026-07-07) : `Blitter::readWord/writeWord`
  porte `STMemory_DMA_ReadWord/WriteWord` — zone fautive → lecture `0x0000`/écriture absorbée, et vecteurs `$0-$7` protégés en
  écriture comme `SysMem_wput` ; **masques matériels à l'écriture** des incréments (`&0xFFFE`) et adresses src/dst
  (`&0x00FFFFFE`) via `regWriteMask` ; **`busCountError_` remis à zéro** à chaque entrée en PRE_START (blitter.c:1457).
  Cf. `docs/HATARI_DIVERGENCES.md` § 8.
- **Registres Blitter** (2026-10-18) : miroir MMIO brut pour les lectures octet des registres
  mot rejetées par les handlers Hatari. Les lectures mot/long rafraîchissent ce
  miroir ; reset chaud le conserve, reset froid l’efface. $FF860E/F est un registre
  de densité uniquement sur Mega STE, void ailleurs quand l’accès est autorisé.
- **Registres mot, `$FF8A3D` et reset à chaud d'après les netlists 4051/4082** (2026-10-22).
- **Adresses relues sur 24 bits** (2026-11-12).

### Blitter : partage du bus et arbitrage
- **Mode HOG** (bit 6) : le blitter garde le bus jusqu'à `y_count=0`, le CPU est arrêté toute la durée (4 cycles par accès bus
  réellement effectué, facturés via `addBusWaitCycles` — Moira).
- **Mode partagé (non-hog)** : 64 accès bus du blitter (CPU arrêté) alternés avec **64 accès bus CPU RÉELS**, via
  `Scheduler::BLITTER` — l'alternance 64/64 du vrai matériel. Les accès du CPU sont comptés par les callbacks mémoire de Moira
  (`Blitter::noteCpuBusAccess` via `Bus::blitterCountCpu`, port `BLITTER_PHASE_COUNT_CPU_BUS` du modèle CE d'Hatari) : un CPU
  qui ne touche pas le bus (cycles internes, STOP) retarde le blitter comme sur le vrai matériel. **Suspension au milieu d'un
  mot** (`BLITTER_CONTINUE_LATER_IF_MAX_BUS_REACHED`) : la tranche rend le bus exactement au 64ᵉ (ou 63ᵉ) accès, même entre la
  lecture et l'écriture d'un même mot ; l'état du mot en cours (`haveSrc_/haveDst_/fetchSrc_/dstWord_` ≙ `BlitterState`
  d'Hatari) est SAUVEGARDÉ en fin de tranche — sans quoi la reprise refait la lecture source (double `srcShift` → pipeline skew
  corrompu → mots perdus au bord des icônes GEM).
- **Moteur reprenable** (état de reprise dans les registres relisibles + `xReset_/haveFxsr_/nfsrInt_`) : **BUSY et
  compteurs/adresses sont lisibles EN COURS de blit**, et effacer BUSY pendant le transfert met le blitter en PAUSE (reprise au
  prochain BUSY=1), comme le « CPU can stop the blitter » d'Hatari.
- **Arbitrage et accès compté à tort (tranche de 63)** (port `Blitter_BusArbitration` + `Blitter_HOG_CPU_mem_access_before`,
  blitter.c:69-79, 395-421 et 1574-1593) : prendre le bus coûte **4 cycles (8 sur Mega STE**, avec flush du cache externe), le
  rendre au CPU **4 cycles** — facturés dans le stall de chaque tranche/blit. Avant chaque prise de bus, BUSY est posé mais le
  bus pas encore pris pendant 4 cycles (`kPreStartCycles` : le CPU finit son instruction). Un accès bus CPU qui tombe dans la
  fenêtre de comptage (signalé par les callbacks mémoire de Moira via `Bus::blitterWinStart/End`, daté à l'horloge bus absolue)
  coûte un accès à la tranche : **63** au lieu de 64 (cf. la calibration de « Relapse » citée par Hatari). Depuis le 2026-11-04,
  cette fenêtre vaut **2 cycles** après le 64ᵉ accès CPU (`kResumeCountWindow`) au lieu des 4 d'Hatari : 63 accès à +0 (NOP), 64 à
  +2 (EXG) et au-delà ; l'accès CPU retenu par la prise de bus compte parmi les 64 ; le crédit de cycles recouverts ne couvre que
  des cycles internes. Le Mega STE à 16 MHz garde la fenêtre de 4 cycles. Sources et grades :
  [Ce que le banc a trouvé](STBLITTER_BENCH.md#verdicts-du-banc-et-règles-retenues) ; écart avec Hatari (122 px sur
  `blitter_timer`, 20 et 8 cycles) : `docs/HATARI_DIVERGENCES.md` § 8, « Mode partagé : fenêtre de comptage de 2 cycles ».
- **Validation et diagnostic** : étalons byte-identiques (bureau EmuTOS STE dessiné au blitter), diags blitter Pass (G/Y/Z),
  scénario blitter-intensif `--walk-mouse` tos106fr STE (132 blits, redraws d'icônes FXSR/NFSR/skew). `NEOST_BLIT_TRACE=1` : un état
  des lieux par blit, pendant du `--trace blitter` d'Hatari
  ([sondes](../DEV.md#sondes-audio-et-base-de-temps-neost_dmasnd_trace-neost_mw_trace-neost_qdelta_diag-neost_blit_trace)).
- **Accord au cycle avec fx68k et `stBlitter.sv`** (2026-11-04) : accord au cycle avec fx68k + `stBlitter.sv` sur 78 programmes, ST à 8 MHz, accès, données et dates. Partage du bus
  corrigé d'après la netlist ST-4082 et le RTL ; SMUDGE en HOP 0 lit la source ; adresse source relisible en plein mot. → [Ce que le banc a trouvé](STBLITTER_BENCH.md#verdicts-du-banc-et-règles-retenues)
- **Blit HOG à cheval sur une fin de trame** (2026-11-11) : la trame suivante est amorcée dans l'instruction, HBL/Timer B/VBL
  à l'heure, et l'instruction est garée sur une coroutine ; sauvegarde d'état et pas-à-pas refusés pendant le garage, une reprise
  acceptée abandonne l'instruction garée, refusée la laisse intacte (2026-12-03). → [Modèle d'horloge](../DEV.md#modèle-dhorloge-machinerunframe)
- **Blitter du Falcon et cycles du 68030** (2026-12-09) : chaque cycle physique du 68030
  (port hôte du DSP et 68040 de la carte compris) passe par l'arbitrage comme un accès du
  68000 ; le recouvrement CPU/blitter ne couvre que des instructions servies par les caches
  ([B] MC68030 UM § 7.7 ; § 7.5.3, dit de HALT, étendu au bus cédé [F]) et le partage non-hog compte les accès du 68030 ([F]).
  Beams : ligne « Beams » du tableau de tête de [CASE_STUDIES.md](CASE_STUDIES.md).
- **Blitter du Falcon : durées relevées** (2026-12-28) : 5 horloges par accès, prise et restitution du bus, 64 accès
  contre 64 (65 et 63 sans cache), attentes de la vidéo et du rafraîchissement, d'après les captures de redpixel ([A]).
  8,166 horloges par accès en HOG VGA, 8,220 sur la machine. [Mesures](BUS_FALCON_MESURES.md#prise-et-restitution-du-bus)
- **Blitter du Mega STE jugé sur la machine** (2026-12-28) : 390 temps de BLITTIME à 0,33 % près au pire ([A], DarkLord,
  `tools/run_blittime.py`), aux trois vitesses du CPU.

### Blitter : GPIP3 et fin de blit
- **GPIP3 suit BUSY** (2026-10-22) : pause, reprise, impulsion à l'écriture de `$FF8A3C` ; la ligne repart à chaque blit, un
  programme qui scrute GPIP3 ou son IRQ voit donc un front par blit (`docs/HATARI_DIVERGENCES.md` § 8, « Ligne INT (GPIP3) =
  BUSY » et BL-GPIP3). **Fin de blit** : à `y_count==0`, BUSY+HOG restent posés pendant la restitution du bus, puis sont effacés
  avec GPU_DONE. Cohérence observée pendant l'arbitrage à 8/16 MHz et en HOG/partagé ; 155 contrôles CPU/blitter sous
  ASan/UBSan. La sonde MegaSTE v2 refuse directement une IRQ reçue pendant BUSY (douze configurations NeoST passent).
  → [Cohérence BUSY / GPU_DONE dans NeoST](HATARI_MEGASTE_AUDIT.md#cohérence-busy--gpu_done-dans-neost)

### Blitter : écritures dans la palette
- **Écritures du blitter dans la palette** (2026-12-10) : datées au milieu de leur accès de 4
  cycles, comme celles du CPU, et au créneau suivant quand le blit part hors de la grille du bus
  (après un MULU), sans retarder le reste de la trame (`Shifter::recordColorWrite`). Les tests BLiTTER
  de Cyprian passent au pixel sous EmuTOS 256 FR et TOS 1.62 UK, une partie jugée sur les photos de son
  STE réel ([A], `tools/run_cyprian_blitter.py`) : [Tests BLiTTER de Cyprian](TEST_SOFTWARE.md#tests-blitter-de-cyprian-2026-12-10) ;
  récit du cas : ligne « Tests BLiTTER de Cyprian » du tableau de tête de [CASE_STUDIES.md](CASE_STUDIES.md).

## Mega ST / Mega STE — RTC, SCU, cache, SCC

### RTC RP5C15
- **RTC RP5C15** (Mega ST/Mega STE, `$FFFC21-$FFFC3F`) : modèle paresseux déterministe
  (cycle CPU du dernier top de seconde + rattrapage), registre RESET, débordement BCD
  calendaire. La seconde vaut une seconde de la BASE DE TEMPS DE LA MACHINE
  (trame × Hz, posée par `Machine::beginFrame_`) et non une constante : sinon
  l'horloge dérivait de 0,105 % contre le reste. **TIMER EN** (bit3 du registre
  mode) honoré : à 0 le compteur est arrêté — TOS 1.02 et EmuTOS écrivent `$9`
  puis `$8` au boot (ils ne basculent que le bit0 de banque), seule la cartouche
  de diagnostic le coupe pour figer l'heure. Corrige « C0 No clock installed »
  + « C1 clock increment error » : la batterie **Z de la cartouche Atari Field
  Service v4.4 passe INTÉGRALEMENT sur Mega ST** (RAM, ROM, couleur, clavier,
  audio, MFP/Glue/vidéo, horloge avec rollover de siècle, blitter).
  **Banque 1 RP5C15** : alarmes indépendantes des compteurs, RESET bit0
  limité aux alarmes, registres réservés isolés. Sélection 12/24 h avec API
  DateTime en 24 h, compteur bissextile indépendant et ajustement des secondes
  ADJ avec retenue et remise à zéro du diviseur. Registre CLKOUT mémorisé,
  sans génération de signal ; aucune sortie d’alarme ajoutée.
  **TEST/RESET en écriture seule** : Eh/Fh ne relisent plus les commandes
  écrites ([B] Ricoh RP/RF/RJ5C15, EK-086-9908, RP5C15_Ricoh.pdf sha256 b929eeb4, p. 7). Zéro en lecture selon convention MAME, sans mesure
  matérielle du bus flottant ; actions RESET et anciens octets de sauvegarde
  conservés. TEST reste un registre d’inspection non émulé.
  **Arrêt TIMER EN** : phase sous-seconde continue ; une retenue saturante
  est délivrée dès la reprise, sans rattraper toutes les secondes arrêtées.
  RESET du diviseur et ADJ annulent cette retenue, déduction du reset des étages
  secondes et inférieurs décrit par Ricoh ([F] ; [B] même fiche p. 7 : ADJ remet le diviseur à zéro), sans mesure matérielle revendiquée.
  ⚠ Non modélisé : la sortie CLKOUT du RP5C15 — aucun consommateur observé
  (Hatari ne la modélise pas non plus, elle n'apparaît que dans son brochage).
  **Rattrapage long corrigé le 2026-10-19** : suppression du plafond de
  90 000 secondes qui perdait le reste du temps écoulé. Cascade arithmétique
  puis fins de mois et cycles de 100 ans, avec compteur bissextile indépendant,
  chiffres bruts des étages non atteints et phase sous-seconde conservés.
- **Persistance RTC entre sessions** (`neost.cfg` : clés `rtc=` date/heure BCD,
  `rtc_saved=` horodatage hôte) : reprise au boot avec rattrapage du temps écoulé ;
  snapshot à chaque sauvegarde de config (`saveConfig` / `snapshotRtc`).

### SCU du Mega STE
- **SCU Mega STE décodé sur les adresses IMPAIRES uniquement** (`$FF8E01/03/…/0F`, même
  câblage que le MFP) : les octets PAIRS `$FF8E02-$FF8E0E` ne sont pas décodés → bus error
  en accès octet (cf. `ioMem.c`). Boot EmuTOS 256 Mega STE (qui programme le SCU) inchangé.
- **SCU MegaSTE — gate d'interruptions complet** (`$FF8E01-$FF8E0F`, port `scu_vme.c`,
  `Scu.hpp`) : sur MegaSTE, **toutes** les IRQ sont gatées par `SysIntMask`/`VmeIntMask`
  avant d'atteindre l'IPL (MFP niv6/SCC niv5 via VmeIntMask, VSYNC niv4/HSYNC niv2/soft IRQ1
  via SysIntMask), **toujours actif** comme `SCU_IsEnabled()` d'Hatari (= MegaSTE/TT).
  `gatedLevel` consulté dans `neostUpdateIpl`, état synchronisé depuis les sources vivantes
  (MFP/VBL/HBL). 8 registres relisibles, écrire un masque remet l'état pending à 0 ;
  `GPR1`=0x01 à la mise sous tension (contournement « TOS v2/v3 »). Validé (2 cœurs) : **TOS 2.06 et
  EmuTOS 256K (`Atari Mega STe`) bootent au bureau GEM** + diagnostic MegaSTE OK — tous
  programment le SCU tôt au boot (`SysIntMask=0x14`, `VmeIntMask=0x40/0x60`), comme sur
  Hatari. ST/STE/Mega ST inchangés (gating MegaSTE seul). ⚠ L'EmuTOS 192 Ko est un build
  « Atari ST » (TOS 1.4) qu'Hatari refuse aussi sur MegaSTE → utiliser `etos256us/fr` ou TOS 2.06.
- **SCU effacé à la mise sous tension seulement** : `Scu::reset(true)` remet `SysIntMask`/`VmeIntMask`/états à 0
  (tout est masqué jusqu'à la reprogrammation par l'OS), GPR1=0x01 et GPR2=0. Le bouton reset garde la puce telle
  quelle : [B] sa seule entrée de remise à zéro est XPOR (écart voulu, `docs/HATARI_DIVERGENCES.md` § 9).

### 16 MHz et cache du Mega STE
- **Registre Cache/CPU MegaSTE `$FF8E21` relisible** (port `IoMemTabMegaSTE_CacheCpuCtrl_WriteByte`) :
  octet latché (bit0 = cache, bit1 = vitesse 8/16 MHz, [B] Atari MegaSTe Service Manual § 2.2.6.4) avec la contrainte matérielle « cache
  impossible à 8 MHz » (bit0 forcé à 0 si bit1=0). Reset = 0.
- **Bascule CPU 8/16 MHz MegaSTE — EFFET RÉEL** (`$FF8E21` bit1, port
  `m68000.c:MegaSTE_CPU_Cache_Update` / `MegaSTE_CPU_Set_16Mhz`) : l'ordonnanceur et
  toutes les puces restent en cycles **bus 8 MHz** ; le cœur CPU convertit
  (`Cpu68k.cpp` : `bus = (clock + biais) / mul`, biais rebasé à chaque bascule pour
  une horloge bus **continue**, même en plein quantum). **Moira (cycle-exact)** : port
  des `mem_access_delay_*_megaste_16` — accès **RAM ST** cadencés bus (attente du
  créneau CPU/Shifter de 8 cycles CPU + accès 8 cycles au lieu de 4) ; **ROM, cartouche et
  E/S** au rythme du bus de 8 MHz depuis le 2026-12-26, soit huit cycles CPU sans le créneau de la RAM (écart voulu
  contre les accès « FAST » à quatre cycles d'Hatari : [Borne de durée](HATARI_MEGASTE_AUDIT.md#borne-de-durée)) ;
  wait states PSG/MFP/ACIA et alignement shifter ×2 ; E-Clock recalée sur l'horloge
  bus. Reset/reconfigure → retour 8 MHz (`MegaSTE_CPU_Cache_Reset`).
- **Cache externe 16 Ko MegaSTE** (`$FF8E21` bit0, port `m68000.c:MegaSTE_Cache_*`) :
  8192 lignes × 1 mot (tag = bits 14-23, ligne = bits 1-13, bit 0 ignoré ; [D] Hatari m68000.c:155 et 1310-1321 @ 36a8acf0), données
  dans `Bus::megaSteCache`, facturation des cycles côté Moira (hit = 4 cycles CPU
  16 MHz ; miss → accès bus + remplissage, lecture octet remplie par le MOT du bus ;
  écriture **write-through**, jamais accélérée, maj de ligne octet seulement si déjà
  cachée). Cachable : RAM ST installée (< 4 Mo) + ROM TOS en lecture ; jamais IO/
  cartouche, ni accès fautifs (mot impair, `$0-$3` en écriture, `$0-$7FF` en user).
  **Invalidation** : bit0 → 0, reset, bus error, et BGACK (départ blitter, DMA
  FDC/ACSI) — les écritures DMA ne traversent pas le cache, comme sur le vrai matériel ([B] équations d'Atari des PAL
  U11 et U2 du Mega STE, SYSCTL.DOC sha256 ccf64bcf… et RSTBS.DOC sha256 88e66a59… : étiquettes effacées sur BGACK,
  RESET, cache coupé ou BERR ; aucun relevé de puce).
- **Bornes bus/cache 16 MHz (2026-10-19)** : misses alignés avant SYNC(2),
  quatre cycles CPU RAM supplémentaires servis par `sync`, hit/miss et donnée
  choisie avant les cycles. Un hit déjà lu reste stable si le blitter change
  ensuite la RAM. Cache invalidé avant les huit cycles d'arbitrage, comme Hatari.
  Onze sondes CPU/cache (off, fill, hit ; byte/word/long et écritures) en égalité
  exacte après conversion CPU 16 MHz → bus 8 MHz ; tests locaux de phases et DMA.
  PRE_START blitter à 16 MHz corrigé : cinq cycles bus depuis le callback CPU.
  Après IACK, les quatre cycles internes restent en horloge CPU : bloc MFP
  de 12 cycles bus plus 4 cycles CPU, soit 16 cycles CPU à 8 MHz et 28 à 16 MHz (36 au lieu de 40 tant que le
  bloc valait 16 cycles bus, jusqu'au 2026-10-22 :
  [Horloge des cycles internes après IACK](HATARI_MEGASTE_AUDIT.md#horloge-des-cycles-internes-après-iack)) ; même
  séparation pour HBL/VBL. 199 contrôles CPU/blitter sous ASan/UBSan.
  Douze cas globaux passent données, IRQ et bornes physiques. La comparaison
  temporelle exacte reste ouverte : deux défauts Hatari isolés et des écarts
  résiduels après correctifs expérimentaux ([HATARI_MEGASTE_AUDIT.md](HATARI_MEGASTE_AUDIT.md) ; sondes CPU et cache :
  [CPU et cache MegaSTE à 16 MHz](HATARI_AUTOMATION.md#cpu-et-cache-megaste-à-16-mhz)).

### SCC Z85C30 (Mega STE, TT, Falcon)

Le SCC du Mega STE sert aussi au TT et au Falcon ; ce qui leur est propre est dans [TT030](TT_BRINGUP.md) et
[Falcon030](FALCON_BRINGUP.md).

#### SCC : registres, décodage et validation
- **SCC Z85C30 — contrôleur série du Mega STE, du TT et du Falcon** (`io/Scc`, port de `scc.c`,
  `$FF8C80-$FF8C87`) : deux canaux A/B, jeu complet WR0-15 / RR0-15 par canal
  (pointeur de registre via WR0, commandes WR0/WR9, reset matériel/canal), statut RR0
  (TX buffer empty, RX char available, CTS au repos sans appareil, [B] récepteur 1489 ouvert ; un
  modem ou une capture branchés l'assertent), vecteur RR2A/RR2B (+ statut, Status High/Low, VIS/NV), IP RR3 + sources
  d'interruption, **IRQ niveau 5 vectorisée gatée par le SCU** (VmeIntState bit 5,
  IACK → vecteur, IUS, `Reset Highest IUS`). Décodage des accès façon Hatari (octets
  IMPAIRS seulement ; `$..81/85` = ctrl A/B, `$..83/87` = data A/B). TX cadencé
  (puits série + **bouclage local** WR14 bit4) et RX par injection. Câblé via le SCU
  (`Scu::syncState` niveau 5) et `Cpu68k::neostUpdateIpl`/`readIrqVector`.
  Validé headless : **EmuTOS 256K et TOS 2.06 Mega STE initialisent les deux canaux**
  (WR9=$C0 reset, WR4 async, WR2 vecteur, WR3/5 8 bits…) et **bootent au bureau** sans
  plante ; bouclage TX→RX prouvé (programme superviseur via Supexec écrit `$42` sur le
  canal A en loopback, le relit et le renvoie sur l'AUX → sortie série `<B>`).
- **SCC lectures étendues Z85C30** : WR7’ D6 expose WR3/4/5/7’/10 via
  RR9/4/5/14/11, indépendamment de WR15 D0/D2 ; FIFO RX et IRQ préservées.
  Autres fonctions WR7’ et FIFO SDLC hors de cette correction.
- **Miroirs RR6/RR7** : sélection WR15 locale au canal et lecture RR2/RR3 locale,
  vecteur actualisé et soft IACK compris (Zilog/MAME, correction du défaut partagé
  avec Hatari). La FIFO de statut SDLC est disponible sur la voie A du TT.
  Le reset matériel annule les événements dont WR14 a désactivé la source.
- **Hors du modèle** : restent l'asservissement de la DPLL au signal physique et la série hôte réelle.

#### SCC : réception
- **Caractères TX/RX cadencés** selon les horloges et formats SCC : TDR/TSR,
  IRQ au transfert TDR→TSR, All Sent en fin TX, RX mis en file. Bouclage à la
  fin TX. FIFO RX matérielle de trois octets : ordre, erreurs associées,
  débordement du dernier emplacement, modes premier/tous/spécial et Error Reset.
- **SCC First et Error Reset** : retirer le premier caractère en erreur
  efface aussi son IP ; le suivant ne l’hérite pas. Enable Next reste nécessaire
  pour réarmer, lecture verrouillée sans retrait préservée.
- **SCC WR1 et erreurs verrouillées** : passer entre First/Special et Special
  Only conserve le verrou et l’IP spécial déjà acquis, sans relire la donnée.
  Error Reset libère toujours le caractère ; modes Disabled/All inchangés.
- **SCC RX All/Special** : dernier caractère retiré efface IP/IRQ, sans effacer
  les erreurs RR1 collantes. Le prochain caractère reste qualifié spécial jusqu’à
  Error Reset ; modes First/Special verrouillés conservés.
- **Durée RX asynchrone** : un stop vérifié, indépendamment du choix
  1/1,5/2 stops de TX (Zilog UM0109 p.93/p.151). Une simple bascule des
  stops TX entre modes asynchrones n’invalide plus l’écho RX en cours.
  Échéance RX engagée conservée ; les suivantes utilisent la durée corrigée.
  Transport hôte par octets sans information sur les gaps/stops physiques.
- **Parité RX courte** : en bouclage de même largeur, les mots 5/6/7 bits
  exposent la parité émise dans le bit suivant les données ([B] Zilog SCC/ESCC User Manual UM010902-0609, WR4 D0 p. 152).
  Valeur mémorisée au chargement TSR, puis conservée dans la FIFO et les états.
  L’injection hôte d’octets ne fournit pas de parité physique ; formats discordants
  et erreurs de parité/framing ne sont pas synthétisés.
- **WR3 Sync Character Load Inhibit** : filtrage WR6 avant FIFO et IRQ dans
  les modes non SDLC, y compris asynchrone, sauf en Bisync 12 bits (Zilog UM0109 p.149).
  Le câblage BRG suit aussi les changements de profil ST → Mega STE.

#### SCC : émission
- **Désactivation TX** : le TSR réellement engagé finit à son échéance initiale
  même si WR5 TX Enable tombe ; le TDR attend la réactivation, sans écraser le
  TSR actif. CTS, RTS différé et All Sent conservent leurs rôles.
- **SEND BREAK WR5** : TSR suspendu et TDR retenu ; relâcher BREAK reprend
  le temps restant. Un caractère interrompu ne produit pas de faux octet intact.
  Reste et interruption sauvegardés. Modèle au caractère, sans phase de bit ni
  erreurs RX synthétiques ; indication BREAK bouclée immédiate et X21 hors modèle.
- **TX caractères courts** : 6/7 bits masqués et encodage WR5 « cinq ou moins »
  pour 1..5 bits. Données et longueur fixées au chargement du TSR, durée selon
  cette longueur ; un TDR en attente prend le format courant à son transfert.
- **WR0 Reset Tx Underrun/EOM**. [B] Zilog UM010902-0609 pp. 141 et 175, AMD Am85C30 07513D
  pp. 6-6 et 6-31 (SHA-256 `4aae10b319e0…`). Avec TX actif, WR0 D7–D6 à 11 efface le statut
  brut même en asynchrone. Couper TX remet EOM à un. TX coupé, la commande laisse ce verrou à un
  mais peut déclencher une interruption External/Status avec RR0 D6 à zéro si la source est armée
  et l’image libre ou libérée par la même commande. Banc `tests/scc_eom_reset_logic.cpp`.
- **Auto Enables WR3** : les broches CTS/DCD qualifient les bits logiciels
  d’émission/réception ; la FIFO reçue survit à une perte DCD, seul le caractère
  en cours est perdu. Le TSR finit avant suspension CTS. Qualification brute
  indépendante de RR0 verrouillé ; exceptions de bouclage selon le composant.
  En asynchrone Auto Enables, RTS attend le dernier stop du TSR et du TDR ;
  la prise CTS suit cette sortie physique, sauvegardée séparément de WR5.

#### SCC : BRG et horloges
- **Contrôle BRG WR14 D1..0** : sa modification conserve aussi l’écho
  RX direct. Arrêt/reprise d’un RX sur BRG ne rend plus éligible l’écho
  interrompu ; le prochain caractère prend son nouvel état. Les autres bits
  WR14 et les RX BRG/DPLL conservent leur invalidation.
- **Constante BRG WR12/13** : sa modification conserve l’écho RX en
  cours si RX utilise RTxC/TRxC directs. Si RX utilise le BRG, son caractère
  engagé reste invalidé ; aucun changement de cadence BRG/Zero Count.
- **Horloge TX WR11 D4..3** : sa modification seule conserve l’écho RX
  engagé ; les multiplexeurs TX/RX sont indépendants ([B] Zilog SCC/ESCC User Manual UM010902-0609, WR11 p. 166-167).
  Un changement de source RX garde son invalidation, sans trame reconstruite.
- **BRG / Zero Count (2026-10-18)** : PCLK/RTxC, constantes WR12/13 et
  activation WR14 alimentent deux événements Scheduler. ZC précède /2 et WR4 :
  période (TC+2)/source, retenue rationnelle ; nouveau TC au prochain reload.
  RR0 suit une pulse d’un cycle source, non latchée et masquée par WR15.
  IRQ externes masquées,
  vecteurs, IUS, reset et restauration de phase sont gardés par le banc SCC.
- **Horloges directes TX/RX** : RTxC/TRxC calculées avec rapport rationnel,
  fractions indépendantes par canal/direction. Pas de troncature à chaque bit ;
  configuration engagée conservée, reprise après silence sur l’horloge vive.
  Changer de fréquence source remet la fraction à zéro au prochain caractère.
  Les caractères issus du BRG utilisent aussi le rapport exact PCLK/RTxC,
  WR12/13 et WR4, sans arrondi du baud ni seuil à 1 baud. Zero Count possède
  sa phase rationnelle indépendante ; BREAK reste sans précision de phase bit.

#### SCC : interruptions et statuts externes
- **Priorité INTACK** : la chaîne des IUS bloque aussi l’acquittement des
  sources inférieures par IRQ ou RR2 Software INTACK ; préemption par une
  source supérieure préservée (Zilog UM0109 p.41–42).
- **MIE WR9 D3** : masque l’IRQ sans effacer les IUS. Aucun nouvel IUS
  n’est créé à l’acquittement tant que MIE=0 ; les IUS précédents reprennent
  leur rôle de priorité au réarmement (Zilog UM0109 p.161).
- **Reset de canal WR9** : IP et IUS effacés sur le seul canal visé ;
  demandes, FIFO et IUS de l’autre canal conservés (Zilog UM0109 p.160).
  Le reset matériel forcé continue d’effacer les deux canaux, avec les bits
  partagés programmés par WR9 conservés selon la commande.
- **Statuts externes** : les verrous RR0 sélectionnés par WR15 fonctionnent
  même avec WR1 External/Status désactivé. WR1 ne contrôle que la demande
  d’interruption ; sa réactivation retrouve un verrou déjà fermé. WR0 ouvre
  les verrous et acquitte la demande, sans nouveau champ de sauvegarde.
- **Fronts BREAK pendant verrou externe** : assertion et relâchement sont
  mémorisés même si CTS/DCD a déjà fermé les verrous (Zilog p.58), puis
  servis au fil des resets WR0. Répétitions coalescées par polarité ; aucune
  file illimitée ni erreur RX synthétique. État des fronts sauvegardé en v39.
- **Scrutation RR2B**. [B] Zilog pp. 46–47 et 145, AMD § 3.6.1. Avec WR1 D4–D3 à zéro,
  le vecteur distingue le caractère disponible de sa condition spéciale sans armer RR3.
  [F] En concurrence, NeoST donne priorité à une interruption en attente. À vérifier sur TT
  en lisant RR2B pendant une interruption TX avec un caractère en attente sur l’autre voie.
- **SCC No-Vector → vecteur spurious 24** (`NeostMoira::readIrqVector`) : sur IACK niveau 5 avec
  WR9 NV armé (`Scc::processIack()` = -1), le wrapper renvoie désormais le vecteur **spurious 24**
  ($60) — comme la branche MFP et `iack_cycle` d'Hatari (`vector<0 → 24`) — au lieu de
  l'auto-vecteur 29 ($74) erroné. Boots ST/STE/MegaSTE inchangés.

#### SCC : bouclages
- **Prises de bouclage EXTERNES du kit Field Service** (2026-08-27, `Scc::setLoopback`,
  `--loopback`/`--loopback-at` headless, OFF par défaut) : TxD→RxD, RTS→CTS, DTR→DCD,
  DTR→DSR (/SYNC) et **BREAK émis (WR5 bit4) → RR0 bit7 Break/Abort** au retour — le
  mécanisme de détection des prises du test « I SCC » du diagnostic MegaSTE, qui rend
  **Pass** (Port A, Port B et LAN détectés, async, modem control, IRQ ext-status).
  [B] Le [diagnostic Falcon 1.21](SILICIUM_MESURES.md#prises-de-bouclage-du-scc-du-falcon)
  vérifie les octets et DTR→DCD sur les deux voies, BREAK, DTR→DSR et RTS→CTS sur B.
  `testSccBoardLines` (`tests/scc_board_lines_logic.cpp`) rejoue ces valeurs ([B] *Falcon030 Production
  Diagnostic* 1.21, `SCC.S`, SHA-256 `dcb6f01f5aba…` : BREAK par WR5 = $78 sur B, octets $00 à $FF sur
  les deux voies, WR5 = $68, $E8 et $6A, [tableau](SILICIUM_MESURES.md#prises-de-bouclage-du-scc-du-falcon))
  et vérifie les données et le statut des deux voies.
- **Auto Echo WR14 D3** : sortie TSR déconnectée du sink et des bouclages,
  avec priorité sur Local Loopback (Zilog p.69–70/p.172). TDR/TSR et IRQ
  continuent de fonctionner. Écho des octets hôtes RX huit bits sans parité
  après un stop RX abstrait, indépendamment des stops TX et de RXEN/DCD ; réception CPU
  qualifiée séparément. Mode/format/horloge modifiés en vol invalident l’écho
  courant. Sans reconstitution des bits, des parités ni des formats inconnus ;
  prise externe sans boucle récursive. Trois états de trame sauvegardés en v40.
- **Local Loopback** : TX atteint le sink et le récepteur interne ; RxD
  externe est déconnecté. Entrer dans ce mode invalide le caractère hôte en
  cours même si le mode est rétabli avant son stop, sans vider la FIFO déjà
  complétée. La prise externe occupe le sink et ne double pas la réception.
  Priorité Auto Echo D3 sur D4 conservée, états v40 réutilisés.

#### SCC : modes synchrones
- **Qualification des modes** : Sync/Hunt forcé à zéro sans fermeture de
  verrou quand la broche /SYNC est occupée par l’oscillateur en asynchrone
  ou External Sync. BREAK est nul en synchrone hors SDLC.
  En SDLC, RR0 D7 suit le flux reçu. [B] Zilog UM0109 pp.58,153,175. En NRZ,
  SEND BREAK impose des zéros et ne produit donc pas les sept uns d’un abandon.
  Réécrire WR5 ne termine pas un abandon en cours. Les niveaux physiques NRZI
  et FM restent hors du modèle par trames.
- **Monosync et Bisync** (2026-12-28). Le récepteur cherche le motif de 6, 8, 12 ou 16 bits à chaque bit reçu.
  L'émetteur remplit les intervalles avec WR6, puis WR7 en Bisync. Le SCC vérifie la parité et calcule le CRC-16
  ou le CRC-CCITT. Le résultat du CRC reçu paraît dans RR1 deux caractères plus tard. Le format d'état 104 conserve
  le décalage, le remplissage et les CRC des deux voies. [B] Zilog UM010902-0609, p. 100–111 et 148–152.
- **Synchro externe**. Le front descendant de `/SYNC` cale la réception. Quand WR4 D7-D6 vaut 10, le motif de WR7
  peut aussi la déclencher. Sur la voie A du TT, 11 sélectionne le [SDLC par /SYNC](TT_BRINGUP.md#trames-sdlc-sur-le-port-lan).
  [B] UM010902-0609 p. 105, 151 et 176. Le modem tient DSR, reliée à `/SYNC` sur les deux voies du Mega STE et du TT
  et sur la voie B du Falcon. La voie A du Falcon n'a qu'un rappel au +5 V ([B] schémas Mega STE rév. 2 f. 10,
  TT C301762-001 f. 9 et Falcon rév. L f. 10). Contrôles dans `tests/scc_sync_logic.cpp` et `tests/tt_sdlc_logic.cpp`.
- **Réception SDLC sur TT**. Les huit codes de résidu et les quatorze bits visibles du FCS sont
  traités à la [fin sur drapeau](TT_BRINGUP.md#trames-sdlc-sur-le-port-lan), y compris hors frontière d’octet.

#### SCC : correspondance du manuel Zilog UM0109 et de MAME avec le code

Lignes du modèle du SCC établies sur le manuel Zilog UM0109 et sur MAME, sans fonction d'Hatari en regard (retirées
de la table de [HATARI_MAPPING.md](HATARI_MAPPING.md)). Écarts voulus : `docs/HATARI_DIVERGENCES.md` § 9.

| Référence | NeoST | Statut | Note |
|---|---|---|---|
| Zilog UM0109 WR3 p.149, MAME receive_allowed / cts_w / tra_complete | Scc::receiveAllowed/transmitAllowed/updateSerial | porté avec limites | CTS/DCD bruts, exceptions de bouclage, TX engagé terminé, DCD ne purge pas les caractères déjà en FIFO. RTS asynchrone Auto Enables différé jusqu’au dernier stop ; CTS suit la sortie physique (UM0109 p.95/p.154). |
| Zilog UM0109 WR12/13 p.167–168 et WR14 p.172 | `Scc::serialPeriod` | porté pour les caractères BRG | Rapport exact PCLK/RTxC et TC, sans arrondi baud ni seuil1Hz. Fractions TX/RX et longues suspensions sauvegardées ; Zero Count rationnel et indépendant. |
| Zilog UM0109 p.93/p.151, WR4 D3..2 | `Scc::serialPeriod/echoByteAllowed/writeControl` | corrigé selon primaire | RX asynchrone vérifie un stop ; TX conserve 1/1,5/2 stops. Auto Echo huit bits sans parité indépendant du choix des stops TX, aussi lors d’une bascule async→async en vol. Aucune reconstruction de gap/stop source physique. |
| Zilog UM0109 WR4/WR11, MAME clocks séparées | `Scc::serialPeriod` | porté pour RTxC/TRxC directs | Rapport rationnel et fractions TX/RX par canal sauvegardées ; changement source au prochain caractère. Cadence BRG des caractères désormais rationnelle ; Zero Count rationnel et indépendant. |
| Zilog UM0109 WR5 p.153 Send Break, MAME `tra_callback/tra_complete` | `Scc::updateSerial/processTX` | porté avec limites | TSR suspendu, TDR retenu, temps restant sauvegardé ; caractère interrompu non livré comme intact. Phase bit, erreurs RX et X21 non portés. |
| Zilog UM0109 WR5 p.153, Transmit Enable | `Scc::updateSerial/processTX` | porté | Désactivation TX termine la trame déjà engagée ; TDR retenu, CTS et RTS différé respectés. Départ TX sauvegardé. |
| Zilog UM0109 WR5 p.153 et chargement TSR p.114 | `Scc::copyTdrTsr/serialPeriod` | porté | TX 1..8 bits ; encodage cinq bits ou moins, masquage et longueur mémorisée dans TSR. |
| Zilog UM0109 WR3 p.149 | `Scc::deliverByte` | porté | Sync Character Load Inhibit : comparaison WR6 avant FIFO, même en asynchrone ; SDLC exclu et exception Bisync 12 bits. Aucun synchroniseur ajouté ; absent de Hatari. |
| Zilog UM0109 WR4 p.152 | `Scc::copyTdrTsr/serialWriteByte/deliverByte` | porté pour les bouclages de même largeur | RX 5/6/7 bits restitue la parité émise après les données ; format conservé en FIFO, parité du TSR sauvegardée. L’API hôte sans bits série et les formats discordants ne permettent pas de reconstruire parité/framing. |
| Zilog UM0109 p.69, MAME write_rx | `Scc::serialWriteByte/receiveByte/updateSerial` | porté au transport d’octets | Local Loopback : TxD vers sink et RX interne, RxD externe ignoré. Bascule invalide la trame hôte courante, FIFO complétée préservée ; priorité Auto Echo et prise externe sans double RX. Archive v40 inchangée. |
| Zilog UM0109 pp. 141 et 175, WR0 Reset Tx Underrun/EOM | `Scc::writeControl` | porté | TX actif, effacement du statut brut même en asynchrone. TX coupé, le verrou reste à un et RR0 peut signaler zéro par External/Status. |
| Zilog UM0109 p.69–70/p.172, Auto Echo | `Scc::serialWriteByte/startRxFrame/onSerialEvent` | porté pour octets connus | TSR déconnecté ; octets hôtes RX huit bits sans parité renvoyés après un stop RX abstrait, indépendamment des stops TX et de RXEN/DCD. Reconfiguration invalide l’écho courant ; trois états de trame v40. Pas de moteur de bits physiques. |
| Zilog UM0109 p.58–59, WR11 D7 | `Scc::updateRR0/writeControl` | porté avec limites | Sync/Hunt forcé zéro sans IRQ si /SYNC est utilisée par l’oscillateur ; BREAK nul en synchrone hors SDLC. Aucun moteur Hunt/SDLC ajouté. |
| Zilog UM0109 p.58 BREAK/Abort | `Scc::updateRR0/updateRR0LatchOff` | porté avec limites | Deux polarités BREAK retenues pendant un verrou existant ; répétitions coalescées, service WR0, champs v39. Pas de RX FIFO/framing synthétiques. |
| Zilog UM0109 p.56–57, MAME WR1 | `Scc::updateRR0/onBrgEvent/writeControl` | porté | WR15 arme les verrous indépendamment de WR1 D0 ; ce dernier masque uniquement l’IP. WR0 ouvre les verrous et réarme selon le niveau actuel. |
| Zilog UM0109 p.41–42, priorité pendant INTACK | `Scc::doIACK` | corrigé selon primaire | Un IUS arrête le scan des demandes moins prioritaires, aussi par RR2 Software INTACK ; les sources supérieures restent acquittables. Lecture vectorielle de polling inchangée. |
| Zilog UM0109 p.47/p.142, WR0 Error Reset | `Scc::popRx/writeControl` | corrigé selon primaire | Retrait effectif du premier caractère par Error Reset efface aussi rxFirstPending ; suivant sans IRQ héritée, réarmement explicite conservé. Aucun nouveau champ. |
| Zilog UM0109 p.146, MAME WR1 | `Scc::writeControl` | corrigé selon primaire | Transition First/Special ↔ Special Only conserve le verrou d’erreur et l’IP déjà acquis ; Error Reset/reset et politiques Disabled/All conservés. Aucun nouveau champ. |
| Zilog UM0109 p.47–48/p.179 ; MAME `m_rx_fifo_rp_step` | `Scc::updateRR3` | corrigé selon primaire | RX All/Special : FIFO vide efface IP/IRQ même avec erreur RR1 collante ; prochains caractères restent spéciaux jusqu’à Error Reset. Modes First/Special verrouillés conservés. |
| Zilog UM0109 p.157–158 (85C30), lectures étendues | `Scc::readControl` | corrigé selon primaire | WR7’ D6 seul expose WR3/4/5/7’/10 via RR9/4/5/14/11 ; WR15 D0 sélectionne seulement les écritures WR7’. En-tête de table générale ambigu sur D2 ; description spécifique 85C30 retenue. Aucun autre feature WR7’ ajouté. |
| Zilog UM0109 p.172 WR14 BRG ; p.166 RXmux | `Scc::writeControl/updateSerial` | corrigé selon primaire | D1..0 BRG ne corrompent plus l’écho RX direct ; autres changements WR14 et RX BRG/DPLL restent invalidants. Arrêt/reprise BRG conserve l’invalidation du caractère écho interrompu. |
| Zilog UM0109 p.166–168, WR11 RX et WR12/13 | `Scc::writeControl` | corrigé selon primaire | Régler TC du BRG conserve l’écho si RX utilise RTxC/TRxC directs. Invalidation BRG/DPLL conservée ; cadence BRG et Zero Count inchangées. |
| Zilog UM0109 p.166–167, WR11 TX/RX clock select | `Scc::writeControl` | corrigé selon primaire | Modifier seulement D4..3 (source TX) conserve l’écho RX engagé et sa cadence ; vrais changements RX gardent l’invalidation. Aucun moteur DPLL ajouté. |
| Zilog UM0109 p.161, WR9 D3 ; MAME IACK | `Scc::writeControl/doIACK` | corrigé selon primaire | MIE masque l’IRQ sans effacer les IUS existants ; aucun nouvel IUS créé par IACK matériel ou logiciel quand MIE=0. Reset Highest IUS reste actif. Hatari efface encore IUS en désarmant MIE. |

## FPU MC68881

Le 68881 en périphérique du Mega ST et du Mega STE. Le coprocesseur du TT et du Falcon est décrit dans
[TT030](TT_BRINGUP.md) et [Falcon030](FALCON_BRINGUP.md). État courant, une entrée par sujet : interface CIR,
arithmétique, FMOVECR, décimal empaqueté, transcendantes et bancs.

- **MC68881 optionnel, en périphérique** (`src/io/Fpu.hpp` ; `--fpu`, page Machine, `fpu=1`) : support du Mega STE et, depuis le
  2026-12-28, carte SFP004 du Mega ST, registres d'interface en `$FFFA40-$FFFA5F`. [B] Feuille SFP004, 1988, p. PDF 9 : 68881 à
  16 MHz. [C] Adresse sondée depuis un 68000 par l'EmuTOS 192 Ko (`$FC0310`) et le TOS 2.06 US (`$E004C0`). Absent par défaut :
  la sonde faute et le TOS conclut « FPU not found ».
- **MC68881 FONCTIONNEL — mode périphérique complet** (`src/io/Fpu.{hpp,cpp}`) : le
  niveau « sonde + trapping » devient une vraie émulation du 68881 câblé en
  périphérique (MC68881 UM §7 + AN-947 ; Hatari n'émule pas ce socket — rien à
  porter, références = manuel Motorola, MAME `m68kfpu`, et la **glue SFP004 de la
  MiNTLib** qui est la spec de facto : écrire le mot de commande F-line en `$FFFA4A`,
  scruter `$FFFA40` tant qu'il vaut `$8900`, transférer par `$FFFA50`). Implémenté :
  registres **FP0-FP7 en étendu 80 bits** (FMOVE.X aller-retour bit-exact),
  FPCR/FPSR/FPIAR, machine à états CIR (Command/Response avec primitives de
  transfert `$95xx/$96xx/$B1xx/$B2xx`, fenêtre Operand bouclante, Condition avec les
  32 prédicats, Save/Restore trame IDLE `$1F18` + reset par trame nulle), formats
  **B/W/L/S/D/X/P** (packed BCD avec k-factor), **FMOVECR bit-exact** (table ROM
  silicium recoupée MAME/Previous/WinUAE, y compris le `e` à 1 ulp), FMOVEM données
  et registres de contrôle, et toute l'arithmétique (FADD/FSUB/FMUL/FDIV/FSQRT/
  FCMP/FTST/FREM/FMOD/FSCALE/FGETEXP/FGETMAN/FINT/FINTRZ/FSGLMUL/FSGLDIV/FSINCOS et
  transcendantes), codes condition N/Z/I/NAN, octet quotient,
  exceptions OPERR/DZ/OVFL/BSUN en bits FPSR (pas d'IRQ : le socket se scrute).
  Banc : `tools/make_fpu_testrom.py`, étape `selftests`.
- **MC68881 — mantisse 64 bits RÉELLE (softfloat) + livraison d'exception FP**
  (`src/io/SoftFloatX80.hpp`, `src/io/Fpu.{cpp,hpp}`) : l'arithmétique ALGÉBRIQUE
  (FADD/FSUB/FMUL/FDIV/FSQRT/FCMP/FINT/FINTRZ/FREM/FMOD/FSCALE/FGETEXP/FGETMAN/FSGLxxx) ne
  passe plus par le `double` hôte (53 bits) mais par un **portage propre de SoftFloat-2a
  (Hauser), format étendu 80 bits** → **64 bits de mantisse réels**, 4 modes d'arrondi FPCR,
  précision étendu/double/simple et drapeaux d'exception IEEE exacts (leaf multi-mots via
  `__uint128_t`). Les transcendantes ont leur entrée plus bas. Les **exceptions FP activées dans le FPCR** sont en plus **LIVRÉES** via le
  Response CIR (primitive « Take Pre-Instruction Exception »). Gardé par la ROM CIR
  (`tools/make_fpu_testrom.py`), dont `1.0/3.0` relu en FMOVE.X = `$3FFD AAAAAAAA_AAAAAAAB` exact (un
  calcul 53 bits donnerait `…A800`) et FDIV par 0 avec DZ activée → Response CIR `$7032`.
- **MC68881 — fidélité NaN / SNaN / masques / FSGLMUL** (recoupé `cpu/fpp*.c` softfloat) :
  la **propagation des NaN** renvoie désormais l'opérande NaN réel quiété (signe + payload) au
  lieu d'un default-NaN ; une **entrée SNaN** lève `FPSR.SNAN` (vecteur 54) et non plus OPERR
  (flag softfloat `flag_signaling` distinct) ; les **masques FPCR/FPSR** forcent à 0 les bits
  réservés (`&0xFFF0` / `&0x0FFFFFF8`) ; **FSGLMUL** tronque ses entrées à 24 bits avant le produit
  (cf. `floatx80_sglmul`).
- **MC68881 — FSCALE exposant ∞/NaN + octet AEXC** : **FSCALE** par un exposant ∞/NaN ne fait plus
  d'UB (`int(trunc(±inf/nan))`) — NaN → propagation, ±∞ → OPERR + NaN par défaut (cf.
  `floatx80_scale`) ; l'**octet AEXC accumulé** suit `updateaccrued`/`fpsr_make_status` (UNFL
  accumulé seulement si INEXACT l'est aussi ; INEX accumulé sur INEX2 OU OVFL).
- **MC68881 — FSCALE, FCMP/FTST, formats S/D, FMOVEM (2026-07-12)** : FSCALE extrait n de l'ÉTENDU (exact jusqu'à ±131071 puis
  saturation −$6001/$E000, port exact de l'arithmétique d'exposant de `floatx80_scale`, résultats dénormalisables compris) ;
  FCMP/FTST portent `floatx80_cmp` (Z **et** N pour −0/−∞, SNaN → FPSR.SNAN) ; FMOVE/FABS/FNEG quiètent un NaN
  (propagateNaNOneArg) ; formats S/D décodés BIT À BIT (l'hôte quiétait les SNaN et perdait le payload), ±inf décodé S/D avec
  mantisse 0 (forme canonique) ; FMOVEM contrôle masque vide = FPIAR (quirk 68881) ; exceptions d'encodeFmt livrables en fin de
  drain CIR.
- **MC68881 — FMOVECR arrondi par mode + INEX2** (`romConstant`, port table `fpp_cr` de `fpp.c`) :
  les constantes ROM portent désormais une colonne `inex` (la valeur est-elle inexacte en étendu ?)
  et `rnd[4]` (ajustement des 32 bits de poids faible par mode d'arrondi RN/RZ/RM/RP). `FMOVECR`
  applique l'ajustement selon le mode FPCR, puis arme `EXC_INEX2`/`AEXC_INEX` et déclenche la
  livraison d'exception si activée — au lieu de toujours renvoyer la valeur RN sans drapeau.
- **MC68881 — précision FPCR de FMOVECR (2026-10-18)** : après l'ajustement de la
  table, arrondi de la mantisse à 24 ou 53 bits, avec la plage d'exposant étendue
  (`roundSigAndPack`, comme `fpp_round32/64` d'Hatari). Une constante exacte en étendu
  mais inexacte à la précision demandée lève aussi INEX2. La ROM CIR passe à **23 tests** :
  les nouveaux cas gardent les quatre modes d'arrondi, la précision double/réservée,
  les grands exposants et les drapeaux ; ils couvrent aussi FSGLMUL/FSGLDIV et FMOD,
  dont les corrections étaient déjà présentes.
- **MC68881 — précision des unaires et constantes indéfinies (2026-10-18)** :
  FMOVE/FABS/FNEG appliquent la précision FPCR et sa plage d'exposant simple/double,
  avec OVFL/UNFL/INEX2 ; les NaN gardent signe/payload et les SNaN sont quiétés.
  FMOVECR reproduit aussi les onze motifs `fpp_cr_undef`, les ajustements du mot
  haut de mantisse et les codes de condition particuliers des offsets 3 et 7.
  Les comparaisons CIR utilisent les véritables fonctions Hatari compilées :
  1 443 cas unaires et 2 048 combinaisons offset/précision/arrondi pour FMOVECR.
- **MC68881 — décimal empaqueté (2026-10-18)** : `SoftFloatDecimal.hpp` porte
  les conversions d'Hatari en entiers exacts, dans les deux sens : 17 chiffres,
  quatre arrondis, k positif ou négatif, grands exposants, zéros et NaN/SNaN.
  INEX1 entrant et INEX2 sortant remontent au FPSR et au Response CIR ; les
  exceptions de conversion sont conservées pendant l'opération. Une garde
  OPERR+NaN rejette les étendus non canoniques en sortie P (l'oracle peut y faire
  des décalages indéfinis). Le k dynamique reste fixé à 17 en mode périphérique.
  `tools/test_fpu_decimal_oracle.py --sanitize` : **161 348 contrôles, zéro échec**,
  conversions et emballage 96 bits comparés au source C original, gardes vérifiées
  sous UBSan.
- **Transcendantes en étendu 80 bits** (2026-10-20) : les 19 opérations transcendantes (FSIN… FSINCOS) en étendu 80 bits par le port
  de `softfloat_fpsp.c` (`src/io/SoftFloatFpsp.hpp`), bit à bit comme Hatari (1 050 564 comparaisons, 0 écart) ; plus aucun calcul en `double` hôte.
  Six oracles FPU désormais lancés au palier `full` (`tools/run_fpu_oracles.py`).
- **Concordant avec Hatari** (ligne reprise de `docs/HATARI_DIVERGENCES.md` § 11) : cœur softfloat add/sub/mul/div/sqrt/rem/mod/roundToInt, vecteurs
  d'exception et priorités, prédicats FBcc/FScc, valeurs des constantes FMOVECR, FCMP/FTST,
  octet quotient de FMOD/FREM, FSAVE/FRESTORE (idle `$1F18`/null), FSGLMUL/FSGLDIV, FSCALE,
  FMOD, octet AEXC. Transcendantes calculées par le port de `softfloat_fpsp.c`
  (`src/io/SoftFloatFpsp.hpp`, 2026-10-20) bit à bit comme Hatari (1 050 564 comparaisons, 0
  écart). Bancs : `tools/test_fpu_unary_oracle.py` (1 443 cas), `tools/check_fmovecr_oracle.py`
  (2 048), `tools/test_fpu_decimal_oracle.py --sanitize` (161 348 contrôles),
  `tools/test_fpu_next_oracle.py --check-mutation` (1 156 cas FINT/FINTRZ), contre les vraies
  fonctions d'Hatari compilées. Socket vide → « not found » : hors périmètre.

## Ports, cartouches et clés
- **Périphériques des ports** (`PortDevices`, un par port : `joy0=`/`joy1=`/`rs232=`/`printer=`/`cartbutton=`, `--plug PORT=DEVICE`, page Dongles, auto-branchement `disks/dongles.txt`, save-state v16, format courant v17) — 2026-08-23, **OFF par défaut**. Onze périphériques de Steem SSE : Leader Board / 10th Frame (joystick 1, haut+bas), Cricket Captain / Soccer Manager (joystick 0) et Rugby Coach (joystick 1) (oscillateur `%1100`/`%1101`), B.A.T. II (CTS=0), Music Master (DTR→DCD +200 cycles), Jeanne d'Arc (DCD sur décroissance RTS|DTR), Pro Sound Designer (DAC 8 bits port parallèle, rejoué par le YM), boutons Multiface ST (GPIP7) / Ultimate Ripper (RI) avec `--button-at`. Protocoles Steem/WinUAE, aucun jeu à clé dans le dépôt. Cf. `docs/EXTENSIONS.md`.
- **Cartouche ROM** (`--cart`) : image brute ≤ 128 Ko ou `.STC` de 0x20004 octets (en-tête sauté), $FF au-delà de l'image ; refus de taille, de fichier vide ou absent, ou de lecture courte (2026-11-12), sans perdre la cartouche montée ; selftest du port générique.
- **Port cartouche abstrait** (`core/CartDevice.hpp`) — 2026-08-23 : abonnés aux signaux /ROM3, /ROM4, /UDS, consultés par le `Bus` dans l'ordre ; plusieurs clés possibles. **Oracle de rejeu** : `--key-log` / `--key-replay` (format `R3`/`R4`/`U`), cf. `docs/EXTENSIONS.md`.
- **Clé C-Lab Notator / Creator** (`CartridgeKey::Model::Notator`, `--dongle notator`, page Dongles) — 2026-08-23, **OFF par défaut**. EP600 : armement `FEEDB1 := STER` sur /ROM4 (`$FA00EA`), 8 bascules D actives bas cadencées par UDS (désarmée) ou par la descente de /ROM3 (armée, lecture après horloge), resets asynchrones D9 (A4·A2) / D8 (A3·A1). Équations TPH (atari-forum t=43078, 10/2025) via le firmware SidecarTridge `md-notator`. Crochet `Bus → rom4Read`. Save-state v15. ⚠ Pas confrontée à un Notator réel.
- **Clé Steinberg** (`CartridgeKey`, `/ROM3` `$FB0000-$FBFFFF`, `--dongle cubase2|cubase3|auto`, page Dongles, `dongle=`) — 2026-08-23, **OFF par défaut**. Clé **rouge** (Cubase 3.10 / Score / Audio : EPLD 5C060, 16 bascules T, entrée A8, sortie D8, cadencée par /ROM3) et clé **noire** (Cubase 2.01 : PAL16R8, A1-A8 → D8-D15, cadencée par **chaque** front /UDS du CPU — crochet dans `NeostMoira`, « au mieux »). Équations transcrites de MiSTery (`cubase2_dongle.v`, `cubase3_dongle.v`). Invisible du TOS (/ROM4 seul sondé), cohabite avec le HD GEMDOS. ⚠ Pas encore confrontée à un vrai Cubase 3.10 (aucun logiciel à clé dans le dépôt) ; auto-test de transcription dans `neost-selftest`.

### Imprimante Centronics et Epson ESC/P

- **Imprimante Centronics** (port de `psg.c:388-390` + `printer.c`) : sur chaque FRONT de strobe
  (PSG port A R14 bit5), l'octet du port parallèle (port B R15) est **capturé dans un fichier hôte**
  (`Machine::setPrinterFile`, option headless `--printer FILE`) et la ligne **BUSY (GPIP0)** est
  assertée bas comme le vrai handshake. No-op tant qu'aucun fichier n'est ouvert (défaut inchangé).
  Les fronts BUSY passent par le détecteur GPIP0 : AER, DDR et IER qualifient
  l’IRQ ; écrire le même niveau ne produit aucun nouvel événement.
  Validé : mini-ROM imprimant « NeoST\n » via le protocole Centronics → fichier capturé identique.
  Depuis le 2026-12-08, BUSY est basse tant qu'une imprimante est branchée (capture ou FX-80),
  reset compris : posée seulement au premier strobe, elle laissait EmuTOS attendre sans fin
  (`Bconout` sur PRN teste la ligne avant d'émettre), et rien ne s'imprimait.
- **Imprimante Epson FX-80** (2026-12-08, `io/EscpPrinter`, `--printer-pages DIR`, fenêtre
  *Printer* du GUI, `--printer-fx80`, clé `printer_fx80=`) : les octets du port parallèle
  sont interprétés en ESC/P 9 aiguilles et déposés sur une feuille de 8,5 × 11 pouces
  (trame 240 × 216 points par pouce) ; chaque feuille éjectée (FF, bas de page, bouton
  *Eject page*, fermeture) devient `page-NNNN.png`. Servi : texte en 10 et 12 cpi, condensé,
  large, gras, double frappe, italique, souligné, exposant et indice, `ESC !` ; taquets
  `ESC D` et `HT`, marge du bas `ESC N/O` ; interlignes
  `ESC 0/1/2/3/A`, avances `ESC J/j`, positions `ESC $` et `ESC \`, marges `ESC l/Q`, longueur
  de page `ESC C` ; images `ESC K/L/Y/Z`, `ESC *` (60 à 240 dpi), `ESC ^` (9 aiguilles),
  `ESC ?`. [B] Epson, « ESC/P Reference Manual », éd. de décembre 1997, colonne
  « 9-Pin ESC/P ». [F] Caractères en matrice 5 × 7 générique (pas la ROM de l'FX-80),
  forme du point, impression instantanée. Non servis : `ESC &`, `ESC R`, taquets verticaux
  (`ESC B`), espacement proportionnel, code-barres. Juges : `neost-selftest` (165 contrôles
  commande par commande) et `tools/run_printer.py` (un programme GEMDOS imprime par le BIOS
  sous EmuTOS ; octets bruts comparés, feuille relue à la case près, en noir puis en couleur).
- **Sept modèles d'imprimantes Epson 9 aiguilles** (2026-12-08, `io/EscpModels.hpp`,
  `--printer-model M`, liste *Model* de la fenêtre *Printer*, clé `printer_model=`) : FX-80
  (défaut), RX-80, JX-80, LX-800, EX-800, LX-810 et ActionPrinter 2000 — les modèles dont MAME
  décrit le firmware. Chacun n'accepte que les commandes de sa colonne du tableau d'Epson
  ([B] « ESC/P Reference Manual », « Command Table », « 9-Pin Printers », p. T-22 à T-37,
  dépouillé par `tools/escp_model_table.py`) : l'FX-80 n'a pas `ESC $` ; ses `ESC ! # % &`, absentes du tableau, viennent de son manuel de 1984 [B], la
  RX-80 pas de taquets réglables mais `ESC e/f`, la densité 144 dpi n'existe que sur l'EX-800.
  Apports : ruban de couleur `ESC r` (JX-80, EX-800 ; sept teintes, mélange soustractif des
  passages, feuilles PNG en couleur), qualité courrier `ESC x` (LX-800, EX-800, LX-810,
  ActionPrinter 2000), espacement `ESC SP` (EX-800). [F] Une commande absente perd ESC et son
  octet, ses paramètres s'impriment ; la qualité courrier est la matrice du brouillon frappée
  deux fois. Deux cases du tableau, qui se contredit, sont corrigées (`ESC H`, `ESC Z` : [B] manuel de la
  LX-800, 1987, p. A-24 et A-31 ; [F] LX-810 et ActionPrinter 2000). Aucun firmware d'imprimante n'est exécuté ni requis.

## Réseau — extensions NeoST (INACTIVES par défaut, cf. `docs/EXTENSIONS.md`)

Ces fonctionnalités **n'existent pas dans Hatari** (extensions assumées, consignées dans
`docs/HATARI_DIVERGENCES.md` § 16) ; OFF par défaut, **sans effet sur les
étalons** (réseau jamais ouvert par `run_all.py`). Cœur sans socket : `neost_core`
*signale*, la lib `neost_net` (frontends) *fait l'I/O* — patron `Fdc::soundSink_`/
`Mfp::serialSink_`.

L'UltraSatan, disque ACSI, est décrit dans
[EXTENSIONS.md](EXTENSIONS.md#ultrasatan--interface-sdmmc-sur-le-bus-acsi---ultrasatan-gui-hard-disks) ; son état est à la
section [ACSI](#acsi), puce « UltraSatan — interface SD sur le bus ACSI ».

- **Liste blanche de domaines** (2026-11-12, `--net-allow-domains`, `net_allow_domains=`, page Network) : le DNS virtuel du NAT répond REFUSED hors liste ([B] RFC 1035 § 4.1.1) et apprend les adresses A/AAAA rendues ; le trafic de l'invité ne sort que vers elles ou une IPv4 listée (RST en TCP, datagramme jeté en UDP) ; le modem répond NO CARRIER hors liste. Ni les services virtuels, ni les publications, ni le loopback ne sont filtrés. Tests : `neost-nat-test` [15], `neost-modem-test` 6.
- **Modem Hayes sur RS-232** (`net/HayesModem`, `--modem`) : commandes `AT` sur l'USART du MFP, pont TCP réel ; `ATDT`
  asynchrone, `AT&D0-3` et lignes à commandes multiples depuis le 2026-11-11 ; canal B du SCC (`--modem-port modem2`) et appel
  entrant (`--modem-listen`) depuis le 2026-12-04, aussi dans le GUI. Vérifié `MODMTEST.TOS` ↔ serveur TCP local.
  → [Modem Hayes sur RS-232](EXTENSIONS.md#modem-hayes-sur-rs-232---modem-gui-network)
- **EtherNEC — NE2000 sur le port cartouche** (`io/Ne2000`, `--ethernec`) : carte NE2000/DP8390 (pages 0/1, anneau RX,
  Remote DMA enroulé à PSTOP — [B] DP8390D § 9.0, filtrage MAC) décodée dans la fenêtre cartouche, PROM d'adresse station
  (2026-10-20) ; fait tourner les pilotes STinG/MiNTnet/MagiCNet **sans modif** ; **exclusive d'une cartouche**. Auto-test fil
  `--enec-selftest` (palier `fast`). Depuis le 2026-12-29, l'anneau garde le FCS reçu et les
  [diagnostics de la RTL8019AS](EXTENSIONS.md#diagnostics-de-la-rtl8019as--bouclage-fifo-crc-interruptions) couvrent le bouclage, la
  FIFO, le CRC et les interruptions. Bureau (2026-12-19) : [avis de carte réseau](EXTENSIONS.md#disquette-sting-livrée-et-avis-de-carte-réseau-guinetdisknotice)
  pour une disquette qui porte le pilote. → [EtherNEC](EXTENSIONS.md#ethernec--ne2000-sur-le-port-cartouche---ethernec-gui-network)
- **NetUSBee — NE2000 + ISP1160 USB sur le port cartouche** (`io/Isp1160`, `io/UsbDevice`, `io/Ne2000`, `--netusbee`) :
  Ethernet/NAT et deux ports USB virtuels (clavier, souris HID, disque SCSI/Bulk-Only sur image), branchement à chaud. Vérifié
  avec USB4TOS 098f002a ; auto-test `--netusbee-selftest`. ITL/isochrone et USB hôte brut non exécutés. → [Modèle et limites](NETUSBEE.md#modèle-et-limites),
  [tests](EXTENSIONS.md#tests-ultrasatan--netusbee)
- **Anneau MIDI réseau** (`net/MidiRing`, `--midi-net H:P[:L]`) : **MIDIMaze en ligne**, MIDI OUT → UDP → pair aval, datagrammes
  amont → MIDI IN ; format v1 depuis le 2026-11-11 : en-tête `NMR` + session + séquence (`kMagic`, `src/net/MidiRing.cpp`),
  doublons et retards jetés (`neost-midi-ring-test`). Vérifié `MIDITEST.TOS` (OUT 10/10 octets ordre exact ; round-trip complet
  OUT→réseau→IN→ACIA). → [Anneau MIDI réseau](EXTENSIONS.md#anneau-midi-réseau--midimaze-en-ligne---midi-net-hpl)
- **EtherNEC/NE2000, NAT et modem, chasses du 2026-11-12** : accès mot = un cycle ; TSR/RSR/CNTR, pages 2/3, STP et
  filtres RCR ([B] DP8390D § 10) ; NAT : cache DNS à 60 s ; modem : `+++` avec temps de garde. Restes de la chasse
  (2026-11-12) : RTL8019AS selon sa fiche Realtek (pages 0-3, AR, CLDA). Récit : [archive du CHANGELOG 0.6](archive/CHANGELOG_0.6.md).

## Frontend & outillage

L'histoire des numéros de format d'état est au [CHANGELOG](../CHANGELOG.md) et dans ses archives.

### Bureau : modèles, profils, CRT, son
- **Modèles en un clic** (2026-12-09, `core/MachinePresets`) : menu de la barre d'outils du GUI
  et liste « Model » de la page web — 520 ST, 1040 ST, Mega ST, 520 STE, 1040 STE, Mega STE,
  TT030, Falcon 030, Falcon 040 (68040 à 32 MHz) ; modèle, RAM, RAM rapide, processeur, moniteur et ROM
  d'origine, puis relance. TOS d'Atari d'origine s'il est présent, sinon l'EmuTOS de la taille du
  modèle (`pickTosForPreset`) ; coprocesseurs tels que livrés ; Falcon en 640 × 480 16 couleurs
  dans la NVRAM. Page web : `?profile=ID`, `?falconcpu=`, `?mhz=`, `?fpu=`, `?vmode=`.
- **Résolution de démarrage du Falcon** (2026-12-09, page Screen) : modes réels du moniteur
  choisi ([C] EmuTOS `desk/deskrez.c` @ 05285e51), PAL et overscan sur RGB/TV, écrits dans la
  NVRAM (octets 28-29), puis reset.
- **TOS déposé sur la fenêtre** (2026-12-19, `gui/TosInstall`, `core/FirmwareCatalog::planRomInstall`) :
  reconnu par son empreinte (somme connue de MAME, taille attendue), copié en `.img` dans le `roms/` du
  dossier de configuration de l'utilisateur (suffixe si le nom est pris, pas de doublon), fenêtre « Install a
  TOS » avec les modèles qui l'acceptent (`machinesForTos`) ; image abîmée refusée. La fenêtre ROMs parcourt
  aussi ce dossier.
- **Éditeur de dessin** (2026-12-18, *Tools › Paint editor*, `core/PaintModel`, `gui/PaintEditor`) : dessine
  dans la RAM d'un ST, Mega ST, STE, Mega STE, TT ou Falcon, en 1, 2, 4 ou 8 plans et en vrai-couleur
  (Falcon). Crayon et gomme (1 à 8 pixels), ligne,
  rectangle, ellipse, motifs, texte, sélection, copie, collage et pipette ; deux couleurs (boutons gauche et droit) ; zoom et grille ;
  annuler et rétablir sans écraser un octet changé depuis par la machine ; adresse suivie ou verrouillée.
  L’import PNG, JPEG, BMP, Degas et NEOchrome écrit la RAM (`Bus::pokeRam8`) et la palette après
  validation. Spectrum 512 ST/STE avec aperçu, retouche, SPU, SPC et disquette AUTO. À l'arrêt, l'écran montre les
  traits (dernière trame repeinte si elle montrait l'ancien contenu). Double tampon et palette changée en
  cours d'image signalés. TT et Falcon (2026-12-19) : palette du TT ou du VIDEL, base de la trame
  présentée, aperçu natif à l'arrêt ; sur ST et STE, l'aperçu à l'arrêt restitue rasters, bordures ouvertes et
  défilement fin (journal du faisceau, palette par colonne) ; mode « smear » du TT à l'arrêt ; import et export Degas ou NEOchrome au ST, au STE, au TT en résolution ST et au Falcon en mode compatible ST. Bitmap explorer : bouton *Open in Paint editor*. → [DEV § Éditeur de dessin](../DEV.md#éditeur-de-dessin-corepaintmodel-guipainteditor)
- **Capture souris accessible sans bouton central (2026-08-15)** : clic molette ou
  **Ctrl+Alt+G** pour accrocher/décrocher la souris dans les frontends bureau et Web ;
  seul ce chord est réservé à l'hôte, tandis que `G` seul reste transmis à l'IKBD.
  Le kiosk conserve sa capture imposée et son overlay F12.
- **Profils de réglages nommés (2026-08-10)** : page `Profiles` de la fenêtre Configuration
  (ou `Machine → Settings profiles…`) — `Save current settings` / `Load` / `Overwrite` /
  `Delete` (confirmation en deux temps). Un fichier `profiles/<nom>.cfg` par profil, à côté
  de `neost.cfg` et **au même format** (`parseConfigLine`/`writeConfigKeys` partagés,
  écriture atomique). Contenu : modèle, RAM, FPU, ROM, supports montés (A/B/cartouche/
  GEMDOS/ACSI), moniteur, CRT, son, entrées. **Hors profil** : `rtc=` (état machine),
  `kiosk_romdir=` (installation), `dock=`/`showXxx=`/`uiVersion=` (disposition ImGui) —
  et ce qu'un profil ne dit pas reste inchangé au chargement. Charger = `reqRebuild`
  (`applyConfig`) + requêtes de montage pour les lecteurs. Nom de fichier assaini
  (anti-traversée de chemin). **Écriture interdite en kiosk** (config figée), lecture OK.
- **Écriture de `neost.cfg` et des profils (2026-12-06)** : chaque sauvegarde réserve
  son propre temporaire à côté de la destination. Elle conserve le lien symbolique
  éventuel et les droits du fichier existant. Une destination en lecture seule est
  signalée. Le repli historique sur `neost.cfg` dans le répertoire courant est réservé
  au cas où la destination principale est absente. La sonde de démarrage réserve
  aussi son propre temporaire. Un profil est appliqué après lecture complète d'un
  fichier ordinaire.
- **Effets CRT actifs par défaut sur le bureau (2026-12-18)** : sans ligne `crt=` dans
  `neost.cfg` ni option `--crt` ou `--crt-preset`, les effets sont actifs, sauf sur un
  Raspberry Pi (`/proc/device-tree/model`) et dans un run piloté (`AppInit.cpp`).
- **Effets CRT (façade moniteur) — passe shader (2026-07-10, `src/gui/CrtEffectStack`, `OpenGLShader`, `CrtParams`)** : une
  passe FBO applique par-dessus l'écran ST rendu la « façade verre » d'un CRT : distorsion de baril,
  scanlines (faisceau doux anti-aliasé analytiquement via `fwidth`), shadow mask
  (triade / grille d'ouverture / points, préservant la luma moyenne — modèle Lottes),
  rémanence phosphore (ping-pong), luminosité/contraste/saturation/teinte (rotation chroma
  YUV BT.601), vignette, gain de luminance et courbe gamma. **Échec gracieux** : si le shader ne compile pas (contexte
  compat 2.1 macOS), l'écran est présenté brut. Réglages : fenêtre **CRT Effects** (panneau live), CLI `--crt` /
  `--crt-preset off|leger|arcade|phosphor`, persistance dans `neost.cfg` (13 clés `crt_*`). Figé en kiosk.
- **Bruits du lecteur sur le bureau** (`drivesound=`) : les événements du FDC
  déclenchent des échantillons de `roms/drivesound/` sur une sortie hôte
  distincte de l'audio Atari. Le lecteur sélectionné doit contenir un média
  pour jouer ces effets. Le réglage et le gain restent modifiables à chaud. Deux jeux
  (2026-12-19, `drivesound_set=`, `audio/DriveSoundMix::Set`) : Steem SSE (Epson SMD-480L,
  défaut) ou MAME 3"½ (CC0 ; arrêt du moteur, quatre déplacements de tête, celui de 6 ms
  joué) ; aussi l'option libretro `neost_drive_sound_set`. Le puits du FDC est branché même
  sans sortie : `DriveSound::onEvent` n'empile rien tant qu'elle est coupée.
  Immersion, pas du matériel (repris de STeem SSE). Le cœur émet des événements `FdcSound` (moteur, pas, seek, index)
  vers un puits ; deux frontends les jouent : le bureau (`DriveSound`, miniaudio) et la page web (Web Audio). Les WAV
  sont embarqués depuis `roms/drivesound/`.
  Déclenchement, dans `src/io/Fdc.cpp` : une commande de type I donne `drive_click` (un pas : STEP) ou `drive_seek`
  (SEEK, rafale de pas) ; la bascule `MOTOR_ON` donne `drive_startup` puis la boucle `drive_spin`.
  Page web : menu « Drive: » (Steem SSE ou MAME), choix gardé dans le navigateur (`localStorage`,
  `neost.driveSoundSet`). La page ne sert de `mame_35` que les cinq fichiers qu'elle joue et la licence, téléchargés
  seulement quand ce jeu est choisi. Web Audio ; échantillons téléchargés après le démarrage depuis la 0.7.8.
  Le dossier `roms/drivesound/basic/` (sons synthétiques de Steem SSE) est versionné mais aucun frontend ne le
  propose : `DriveSoundMix::folder` ne rend que `mame_35` ou `epson_smd480l` (`src/audio/DriveSoundMix.cpp:138`), et
  `CMakeLists.txt` (l. 949-959) n'installe que ces deux dossiers.
- **GUI — contrôle de volume dans la barre de menu** : menu haut-parleur (icône selon le
  niveau : muet/bas/haut) avec slider 0-100 % et bascule « Muet » (mémorise et restaure le
  niveau). Volume MAÎTRE de la sortie hôte, appliqué au mix final dans `Audio::produceFrame`
  (avant clamp) — indépendant du LMC1992 émulé, qui appartient à la machine. Persisté dans
  `neost.cfg` (`volume=`, sauvé en fin de glissé), ré-appliqué au démarrage.
- **Archives `.zip` et `.gz`** (2026-11-25, `util/Archive.*`, test `testArchives` de
  `neost-selftest`) : répertoire central du zip (pas de zip64 ni de multi-volume), membres
  stockés ou deflate, gzip à un membre (FEXTRA, FNAME, FCOMMENT, FHCRC), CRC-32 et tailles
  vérifiés, chemins absolus ou à « .. » refusés. Deflate : stb_image compilé en statique.
  **`.7z`** depuis le 2026-11-26 : décodeur C du SDK LZMA de 7-Zip 24.09 (domaine public,
  `extern/lzma`, non modifié), LZMA, LZMA2, PPMd et filtres BCJ ; `archive::Reader` présente
  zip et 7z derrière une interface et garde le dernier bloc solide décodé ; chiffrement
  refusé, contenu borné à 256 Mo. Ouvertes par le cœur libretro, et depuis le 2026-11-26
  par le GUI de bureau et la borne (`util/ArchiveDisks.*`, test `testArchiveDisks`) : les
  images disquette seules, extraites une fois sous `<dossier de neost.cfg>/archives/v2/<nom>/<taille>/<empreinte>/`
  et jamais réécrites. Les anciennes disquettes modifiées sous `archives/<nom>-<taille>/`
  restent montables directement. Ce cache historique ne garde aucune identité qui
  permette d’attribuer une sauvegarde à l’une de deux archives homonymes.
  Montage par dépôt (1re en A, 2e en B), argument positionnel, `disk=`/`diskb=`, ludothèque et menu
  de la borne (l'archive, puis ses disquettes une fois extraites). Web et Android :
  [TODO](../TODO.md), « Disquettes `.zip`, `.7z` et `.gz` sur le web et Android ».
- **Interface du bureau, route vers la 1.0** (demandé par l'auteur le 2026-12-13, [CHANGELOG 0.7.9](archive/CHANGELOG_0.7.md)) — faits : thème à
  accents et taille réglable (`gui/Theme`), liste unique des fenêtres (`gui/Panels`), palette de commandes
  (Ctrl+Alt+K), dispositions Play, Music et Debug, fenêtres ROMs, Emulation levels, Thank you, About et raccourcis,
  menus et Configuration rangés par groupes, voyants des lecteurs ; accueil au premier lancement, sélecteur de
  fichiers du système, dix emplacements d'états avec vignette et leur machine, captures d'écran, enregistrement
  vidéo, journal des messages, bibliothèque à titres lisibles et images, recherche de réglages, frise du retour
  arrière, choix d'une manette par appui, débogueur à chasse fixe, réglages de départ, clic pour la souris,
  disquette suivante. Débogueur : pas par-dessus un appel et jusqu'au retour, clavier au focus et PC centré ;
  édition sur place, assembleur, vues multiples, profileur, Step Back et lignes DWARF ([CHANGELOG 0.7.9](archive/CHANGELOG_0.7.md)). Restes,
  dont la pile d'appels et l'édition de la mémoire dans les vues supplémentaires du débogueur :
  [TODO](../TODO.md), « Interface : vers la 1.0 ».
- **Station de travail** — [NatFeats, fVDI, presse-papiers texte, HostFS et Ethernet](WORKSTATION.md) dans
  **Computer → Workstation** ; profil `--workstation DIR` (FreeMiNT, XaAES et TeraDesk sur disque IDE personnel),
  bureaux Ocean (1440 × 900) et Graphite (1920 × 1080) en 32 bits installés depuis le paquet, **Open existing...**,
  `Shared` sur P: (HostFS en lecture seule par défaut, écriture sur demande), démarrage accéléré, aide à l'arrivée
  et arrêt propre (**Machine → Shut down Workstation**), Ocean sur disque temporaire dans la page web (2026-12-19) :
  [détail](WORKSTATION.md#démarrage-accéléré-aide-et-arrêt-propre). La [Nova ET4000AX](NOVA.md) est une carte VME
  distincte du pilote graphique virtuel.

### Débogueur
- **Débogueur interactif — breakpoints, watchpoints, pas-à-pas, symboles (2026-07-11)** :
  réutilise le `Debugger` intégré de Moira (conteneur `Guards`). **Breakpoints PC**
  « break-before » (pré-check dans `Cpu68k::run`, coût nul si aucun ; skip-once à la
  reprise). **Watchpoints mémoire** lecture/écriture « break-after » (via la couche
  dataflow de Moira ; patch vendorisé masquant l'adresse au bus 24 bits pour matcher un
  accès I/O en court absolu — cf. [NEOST_VENDOR.md](../extern/moira/NEOST_VENDOR.md)). **Pas-à-pas instruction** :
  `runFrame` rendu RÉSUMABLE mi-trame (`beginFrame_`/`finalizeFrame_`, garde
  `frameInProgress_`) → au breakpoint on rend la main sans finaliser, la reprise/le pas
  continue la MÊME trame en **lockstep** (aucune dérive d'horloge CPU↔vidéo). **Symboles**
  (`SymbolTable`, cœur) : `.sym` nm-style OU symboles DRI + noms étendus GST d'un
  exécutable TOS `$601A`. La base de chargement s’applique à TEXT, DATA et BSS.
  Les constantes absolues gardent leur valeur. Pour DATA et BSS, les offsets
  sont relatifs à TEXT quand la table laisse les deux conventions possibles.
  Les recherches par nom et par adresse suivent la largeur du bus de la machine.
  GUI (fenêtre Débogueur) : pause/continue/step, listes breakpoints & watchpoints,
  désasm cliquable annoté, chargement de symboles + BP par nom. Headless : `--break`,
  `--watch`, `--symbols`/`--symbols-base`/`--break-sym`. Non-régression : self-tests P1,
  glue-selftest 31/31, étalons byte-exact (le refactor `runFrame` ne change pas le rendu).
- **Step Over** — disponible dans le débogueur en pause et dans **Tools**.
  Sur BSR et JSR, l’exécution s’arrête sur l’instruction qui suit l’appel
  lorsque le pointeur de pile initial est retrouvé, y compris si l’appel est
  récursif ; un appel qui atterrit sur sa propre adresse de retour (`bsr`
  vers l’instruction suivante) s’arrête à l’arrivée. Les breakpoints et
  watchpoints restent actifs. Sur une autre instruction, le bouton fait un
  pas normal.
- **Step Out** — disponible dans les mêmes menus. Continue jusqu’à un
  RTS, RTD, RTR ou RTE qui dépile au-delà de l’A7 initial sur la même pile,
  ou jusqu’à l’arrivée à l’adresse de retour lue au départ (retour par `JMP`).
  Les retours des appels faits depuis le départ, et les RTE des exceptions
  prises depuis (TRAP, interruptions, erreurs de bus et d’adresse du 68000,
  dont la trame de sept mots porte le PC en 10(A7) — [B] M68000UM rév. 8
  § 6.3.9.1), laissent la recherche continuer, même quand le sous-programme
  a dépilé sa propre adresse de retour. Les points
  d’arrêt restent actifs. Un changement de pile peut demander une pause
  manuelle.
- **Points d’arrêt conditionnels** — ouvrir **Breakpoint condition…** dans
  le menu contextuel du désassemblage, ou **Condition** dans la liste des
  points d’arrêt. Choisir D0–D7 ou A0–A7, une comparaison et une valeur
  hexadécimale. Le débogueur compare les 32 bits du registre, en non signé,
  avant d’exécuter l’instruction. **Remove condition** rend le point d’arrêt
  inconditionnel. **Run to this line** et **Step Over** gardent leur propre
  arrêt provisoire, même si une condition est posée à l’adresse d’arrivée.
- **Recherche dans Memory (hex)** — saisir des paires hexadécimales
  (`4E 75`, `6? ??`) ou décocher **Hex** pour chercher du texte exact.
  **Find** examine jusqu’à 1 Mio de positions depuis la base. **Find next**
  repart un octet après le résultat ou poursuit dans le Mio suivant.
  Le surlignage couvre le motif entier (64 octets maximum). Un octet
  inaccessible interrompt même un joker. La recherche utilise les mêmes
  lectures sans effet de bord que l’affichage. Inspiration pour les masques
  et la recherche successive, [memfind du fork Hatari de krona2k](https://github.com/krona2k/hatari_hrdb_gdb/blob/1af594f8edbe5978658306425a999522099c15ea/src/debug/remotedebug.c#L1173).
- **Liste unique des points d'arrêt, fenêtre Watch (2026-12-18, `core/BreakList`,
  `core/WatchList`, `core/M68kOperand`)** : la liste ajoute au moteur de `Cpu68k` (points
  d'arrêt du PC, gardes d'un octet, plages `WatchRanges`) l'activation sans effacement, le
  compteur, « laisser passer N fois » et une condition sur registre pour les lectures et
  écritures ; `reconcile` reprend ce qui est posé directement dans le moteur ; la boucle du
  bureau repart aussitôt d'un arrêt à laisser passer (`AppLoop.cpp`, `passBreak`). Watch : lecture
  sans effet de bord (`Bus::peekMapped8`), `watch=TEXTE,FORMAT` dans `neost.cfg`. Opérandes lus
  dans le texte de Moira (absolu, (d16,PC) résolu par son commentaire). Gardes
  `neost-selftest` (`testBreakList`, 68000 réel sur ROM synthétique) et parcours
  `debugger-breaklist`.
- **Watchpoints de plage typés** (2026-11-30, débogueur et headless, patch Moira `WatchRanges`) :
  `[lo, hi]` de taille quelconque, arrêt après une lecture, une écriture ou les deux, un test
  d'intervalle par accès ; mot ou long à cheval sur une borne compris, flux d'instructions exclu.
  Liste du débogueur et `neost-headless --watch LO-HI[:r|w|rw]`. → [Carte de chaleur : surveillance](../DEV.md#carte-de-chaleur--surveillance-watchpoints-de-plage)
- **Débogueur au clavier, listing centré sur le PC (2026-12-18, `core/DisasmNav`,
  `gui/DebuggerKeys.hpp`)** : touches au focus de la fenêtre seulement (Espace/F7 pas,
  Ctrl+Espace/F8 par-dessus, Maj+Espace sortie, F5/Ctrl+Bas jusqu'au curseur, Tab retour au
  PC, flèches, pages, Ctrl+G) ; focus et PC centré à chaque arrêt ; molette, flèches et pages
  vers le haut par remontée du 68000/68030 : début connu (PC, arrêts passés, lignes vues,
  symboles), sinon vote des départs d'une fenêtre de 64 octets (96 sur 68030) parmi les
  instructions vraisemblables (immédiat d'un octet à octet haut nul ou $FF, numéro de bit
  statique 0-7 en mémoire, 0-31 sur registre : [B] M68000PM/AD § 2.2.18 et BCHG, [F] pour la
  convention d'assembleur), sinon mot à mot en donnée. Chaque ligne s'enchaîne sur la
  suivante ; aller-retour molette et page exacts. Garde `neost-selftest` (`testDisasmNav`,
  EmuTOS exécuté sur ST et Falcon ; `testDebuggerLogic`) et parcours `debugger-keys` de
  `tools/run_gui_windows.py`.
- **Suivre, adresse effective, branchement (2026-12-18, `core/M68kOperand`)** : adresse
  effective avant l'instruction depuis le texte de Moira et les registres (index sans échelle
  sur 68000, [D] Moira `MoiraDataflow_cpp.h:112-133` et `:161-179` @ 990e3d57, computeEA hors C68020 ; base d'un
  (d8,PC,Xn) retrouvée par son mot d'extension bref), conditions [B] M68000PM/AD rev. 1
  table 3-19, DBcc (Dn.w − 1 ≠ −1), cibles de Bcc/JMP/JSR/RTS/RTE/RTR ; valeur lue par
  `Bus::peekMapped8`, jamais dans `$FF8000-$FFFFFF` ni le port IDE du Falcon. Droite, Gauche,
  Maj+Gauche dans le débogueur. Garde `neost-selftest` (`testOperandFlow`, texte réel de Moira
  sur 68000 et 68030) et parcours `debugger-follow`.
- **Édition, assembleur, vues multiples, profileur, pas en arrière, DWARF (2026-12-19,
  `core/DebugExpr`, `core/M68kAsm`, `core/Profiler`, `core/StepBack`, `core/ElfDebug`)** :
  à l'arrêt, octets de la vue mémoire et registres (D0-A7, PC, SR, USP, SSP) édités sur place,
  valeur ou expression (« a0+$10 », symbole, « [sp] ») ; écriture en RAM seule
  (`paint::BusMemory`), PC reposé sans cycle de bus (`Cpu68k::debugSetPc`). « Assemble here... »
  (touche A) : une ligne 68000, tout le jeu de base et ses modes d'adressage (codages [B]
  M68000PM/AD rév. 1, chap. 4 et § 8), pas le 68010+, le FPU ni la PMMU ; aller-retour avec le
  désassembleur sur chaque opcode valide (137 397 instructions). Trois vues mémoire et trois
  listings de plus, chacun avec son adresse ou une expression suivie, gardés par les
  dispositions. Profileur : cycles du cœur et exécutions par adresse, puis par routine
  (symbole, sinon bloc de 256 octets), attaché fenêtre ouverte seulement ; empreintes et états
  identiques avec et sans (ST, STE, TT, Falcon). Step Back : ancrage à chaque sortie de pause,
  rejeu pas à pas jusqu'à l'instruction d'avant, contrôle du CPU et de la RAM ; entrées de l'hôte
  relevées avec l'horloge du bus et rejouées, disques durs défaits puis rejoués (`io/ImageUndo`
  pour les images, journal GEMDOS) ; refus si un périphérique en temps réel s'en mêle. `--symbols`
  lit un ELF 68000 (.symtab, .debug_line DWARF 2 à 5, `.rela.debug_line` des objets relogeables)
  : fichier:ligne dans le listing, `--break fichier.c:ligne` ; essayé sur m68k-elf-gcc et vasm
  (`tests/elf`). Gardes `neost-selftest` (`testDebuggerTools`) et parcours `debugger-edit`,
  `debugger-assemble`, `debugger-views`, `profiler`, `debugger-stepback`, `debugger-dwarf`,
  `debugger-dwarf-gcc`.
- **Dispositions personnelles et démarrage en débogage (2026-12-18, `gui/UserLayouts`,
  `core/DebugLaunch`)** : une disposition = fenêtres ouvertes (`gui/Panels`) + texte
  `SaveIniSettingsToMemory` d'ImGui, dans `<dossier de neost.cfg>/layouts/*.layout`, posée
  entre deux trames avant `NewFrame` ; un `DockId` absent de l'arbre est retiré avant la pose.
  « Previous layout » échange la disposition gardée et celle de l'écran (en mémoire). Bureau :
  `--load-state`, `--symbols`, `--load ADDR:FICHIER`, `--break ADDR|SYMBOLE`, `--stop` — ordre, règles d'adresse et
  fichiers : [Débogueur du bureau](../DEV.md#débogueur-du-bureau--démarrer-sur-une-scène-dispositions). Gardes `neost-selftest`
  (`testDebugLaunch`) et parcours `layouts-personal`, `debugger-launch`.
- **Faisceau et cycles dans le débogueur, ralenti (2026-12-18, `core/BeamPos.hpp`,
  `Machine::beamPosition`)** : ligne et cycle de la grille de trame (même horloge que
  `Shifter::beamPos`) ; 512/508/224 cycles par ligne, [D] Hatari `src/includes/video.h:47-48`
  @ 36a8acf0 et [D] MiSTery `gstmcu/hdl/gstmcu.v:796-816` @ a00deb5 ; zone d'après la géométrie
  nominale de la trame (bordures ouvertes non vues). TT et Falcon : ligne de la grille HBL
  seule. Trames finies (compteur hors état), cycles à 8 MHz, dernier pas ou exécution, repère.
  Aucun timing touché (empreintes identiques). Vitesses 1, 5, 10 % (`pacing::kMachineSpeeds`),
  son muet sous `kMinAudibleSpeed` (25 %), Ctrl+Alt+L.
- **Inspecteur du faisceau (2026-12-18, `core/BeamInspect`, `core/VideoWriteLog.hpp`,
  `gui/BeamInspector`)** : rien de compté en double ; il lit la grille de
  `Machine::beamPosition`, la géométrie du tampon (`Shifter::pixelMap`, même `visFirst` que
  `renderGlueFrame`), l'état des lignes de la GLUE (`Shifter::inspectLine` : masque de bordures,
  fenêtre DE, instantané du défilement fin) et un journal attaché fenêtre ouverte seulement :
  écritures `$FF8200-$FF82FF` (cycle de la trame après l'écriture, PC de l'instruction, couleur
  stockée pour la palette) et adresse de départ de chaque ligne lue (`endVideoLine`). Adresse
  sous le pointeur seulement sur une ligne nominale. Course « jusqu'au faisceau » par
  `beaminspect::runToward` : pas d'instruction qui respectent les points d'arrêt
  (`Machine::stepInstruction(true)`), chaque arrêt décidé par la liste unique comme en exécution
  continue (condition, laisser passer N, compteur, raison), un point d'arrêt du DSP arrête ; garde
  `testBeamRun` (même empreinte `archHash` qu'une exécution continue arrêtée au même point). À l'arrêt en milieu de trame, bordures ouvertes ou palette changée pendant les pixels
  d'une ligne affichée (`Shifter::paletteChangedMidLine`, lecture seule : Spectrum 512), l'écran
  montre la dernière trame complète. TT et Falcon : image et ligne. Gardes `neost-selftest` (`testBeamInspect` :
  logique pure, et machines ST, STE, TT, Falcon journalisées ou non, mêmes empreintes et même
  état sauvegardé) et parcours `beam-inspector`.
- **Explorateur de bitmaps** (2026-11-12, débogueur, `core/BitmapView`) : RAM en 1/2/4 plans, palette
  courante ou gris, zoom ×1-×8, suit l'écran (base vidéo, résolution, largeur STE) ; lecture sans effet de bord.
  Sur Falcon (2026-12-04), suit le VIDEL : 1/2/4/8 plans ou 16 bits RGB565, pas LWD + LOF, palette STE ou Falcon.
- **Carte de chaleur des accès mémoire** (2026-11-29, débogueur et headless, `core/HeatMap`,
  `core/HeatMapView`) : lectures, écritures et exécution du CPU et accès des autres maîtres (blitter,
  DMA disque, son DMA, transferts hôte) par mot de ST-RAM, TT-RAM, ROM, cartouche et E/S ; grille de
  tuiles d'1 Mio rangée selon la forme de la fenêtre (2026-12-18 ; ST-RAM groupée comme la TT-RAM au-delà de 16 Mio) ; fraîcheur ou cumul, zoom jusqu'aux valeurs, régions et variables système nommées, repère vidéo, gel, minicarte,
  inspecteur (dernier lecteur/écrivain, les plus sollicitées), plage, sauts vers la vue mémoire et le
  désassembleur, export PNG (encodeur du cœur, `util/Png`) ou PPM, surveillance d'une cellule ou
  d'une plage par watchpoint de plage, posée dans la liste unique du débogueur (`App::breaks`, clic droit
  partagé `breakMenu`, 2026-12-18). Branchée seulement tant que sa fenêtre est affichée ; ne change
  pas la trajectoire de la machine. `neost-headless --heatmap`, `--heatmap-top`. → [Carte de chaleur des accès mémoire](../DEV.md#carte-de-chaleur-des-accès-mémoire-coreheatmap-coreheatmapview-guiheatmapwindow)
- **Vues des puces et du 68030** (2026-12-04, débogueur et headless, `core/DebugReport`) : texte
  sans effet de bord, le même dans la fenêtre *Chips* du GUI et `neost-headless --inspect-at N
  VUES` — 68030 (USP/ISP/MSP, VBR, CACR/CAAR, SFC/DFC), PMMU (TC, CRP/SRP, TT0/TT1, MMUSR, ATC,
  traduction d'une adresse logique par `--translate` ou un champ du GUI), FPU (FPCR/FPSR/FPIAR,
  FP0-7), DSP56001 (registres, port hôte des deux côtés, SSI/SCI, P: désassemblé), VIDEL
  (registres, image, cadence), Crossbar (matrice, horloges, DMA, DAC), IDE, MFP et second MFP
  du TT, SCU, SCC, NCR 5380 et DMAC du TT, NVRAM décodée. GUI : mémoires X/Y/P, pas à pas et
  points d'arrêt du DSP (aussi `--dsp-break`), éditeur de la NVRAM (langue, clavier, date,
  mode vidéo du Falcon ; somme refaite). Fenêtre CPU 68030, débogueur et explorateur de bitmaps
  en adresses 32 bits sur TT. Le rapport de `--break` montre les registres du 68030.
  Options headless : [`--inspect-at`, `--translate`, `--dsp-break`](../DEV.md#tt030-et-falcon030----inspect-at---translate---dsp-break).

### États sauvegardés
- **Sauvegarde et restauration d'état complètes (2026-07-11)** : `StateArchive`
  (sérialiseur SYMÉTRIQUE — une méthode `serialize()` gère save ET load, l'ordre ne peut
  pas diverger) + `serialize()` sur **chaque puce** (Shifter incl. framebuffer/palette/état
  glue-spec512, MFP, YM2149, DmaSound, Blitter, IKBD, ACIA, RTC, FDC — contrôleur, pas le
  contenu des images disque ; **SCC** série Mega STE ; **état de commande ACSI**) et le Bus
  (RAM + config + overlay + latch db + cache MegaSTE).
  Deux pièges résolus : Moira n'a pas de serialize intégré (→ `NeostMoira::serializeState`
  sur les membres protégés) ; l'ordonnanceur n'est PAS une file de `std::function` mais un
  tableau fixe de sources (callbacks re-liés à la construction) → on ne sérialise que les
  échéances. Format `'NSTS'` versionné : la version courante et la plus ancienne encore relue sont dans
  `core/Machine.cpp` (`kStateVersion`), les autres sont rejetées par `Machine::loadState`. GUI : **F5** sauver / **F7** charger (slot
  `neost.state`, menu Machine, overlay). Headless : `--save-state`/`--load-state`, auto-test
  `--save-state-test`. Hors-snapshot **par conception** : le CONTENU des images disquette/
  disque dur vit dans les fichiers hôtes (`writeBack` les persiste au fil de l'eau, comme
  Hatari) — un load ne les *rembobine* donc pas.
- **Test de déterminisme des états** (`--save-state-test`) : état re-sérialisé ET écran byte-identiques après reprise
  (divergence = 1ᵉʳ offset localisé) — passe sur boot ST, STE (son DMA + vidéo STE), Mega STE (SCC actif), démo No Cooper
  (overscan med-res). I/O fichier prouvée : save@60 → fichier 1,3 Mo → load + run → écran **diff_px=0** vs run direct (ST comme
  Mega STE). Déroulé du test : [Le contrat de déterminisme](SERVER.md#1-le-contrat-de-déterminisme)
- **États durcis (2026-07-12)** : bornes `vec`/`podVec` vérifiées AVANT `resize` ; en-tête avec empreinte machine/RAM/TOS et
  REFUS du chargement croisé (ST↔STE = machine hybride) ; **CRC32 du payload** vérifié AVANT toute mutation ; **rollback** sur
  fichier tronqué ou exception à mi-restauration (l'état de session est figé puis rejoué) ; **invariants vérifiés au load**
  (`ar.check`) ; écriture **atomique** (tmp+rename) ; `StateArchive::objVec` champ par champ (le padding des structs n'entre
  plus dans l'état) ; diagnostic `NEOST_STATE_MAP=1` (offset de chaque puce dans le flux) ; message explicite sur version
  d'état obsolète.
- **Dans l'état : recouvrement CPU/blitter** (2026-10-19) : crédit de cycles internes
  conservé à la reprise ; test réel TAS D0 → snapshot → BRA, mutant sans
  crédit détecté. Aucun pointeur ni verrou transitoire de cycle bus sauvegardé.
- **Dans l'état : IPL différé et résolution Shifter** (2026-10-20) : `iplDeferred` (mode
  `NEOST_IPLFETCH`) sérialisé et refusé au load hors [-1,7] — l'IRQ n'est plus reconnue
  une frontière trop tard après load ; état res 3 du Shifter (`shifterRes_`, stop en
  attente) borné au load.
- **Dans l'état : Shifter arrêté, IKBD, son DMA** (2026-10-20) : intervalles d'arrêt res 3 et ligne
  du dernier changement, `lastMouseMode_` (borné à REL/ABS/CURSOR) et `joysticksEnabled_`,
  `DmaEvent.capW`. `Mfp::loopback_` n'est plus sérialisé (réglage du frontal). Seuils
  `NEOST_IPLFETCH4/2` lus puis jetés au load, recalculés d'après le processus.
  Durcissements : géométrie Shifter restaurée égale à `geometryFor(frameMode_)` (un `curW_`
  forgé débordait `renderLine`) ; cache DTA GEMDOS vide refusé si un lecteur est monté.
- **Dans l'état : reprise GEMDOS HD** (2026-10-19) : handles (numéro, chemin, mode,
  basepage, position), redirections Fforce, recherches Fsfirst/Fsnext,
  répertoires courants et phase Pexec inclus. Réouverture sans troncature
  (Fcreate `wb+` rouvre en `rb+`), montage identique exigé. Taille et horodatage
  hôte des fichiers ouverts vérifiés ; fichier absent/modifié/inaccessible
  ou chemin hors montage → refus intégral et session courante conservée.
  Préparation de tous les handles avant commit, après validation des puces.
  Le contenu des fichiers hôtes reste extérieur à l'état. Échecs de sauvegarde
  remontés au GUI et au serveur, ancien slot serveur conservé.
- **Retour arrière** (`core/Rewind`, `rewind=`, Ctrl+Alt+R, 2026-11-11, **OFF par défaut**) : un état par seconde en mémoire (128 Mo), médias copiés quand leur génération change, fichier de disquette réécrit à l'instant visé. Refusé avec un disque dur ; une écriture STX ne se franchit pas. Bureau (128 Mo), web (bouton *Rewind*, 32 Mo, éteint par défaut) et Android (`REWIND`, 24 Mo, éteint par défaut). Jugé par `--rewind-test`.
- **Save-states plus rapides** : CRC-32 par table (il était calculé bit à bit) et filet de
  `loadState` sérialisé sans CRC — reprise 21,6 → 3,9 ms, sauvegarde 10,2 → 2,6 ms
  (mesuré sur la lignée précédente), à format et valeurs INCHANGÉS. Le GUI (F7/F8) en
  profite autant. Puis (2026-11-24) `util/Crc32` : instruction CRC32 d'ARMv8, sinon découpage
  par 8 octets, et tampon de secours réutilisé — sauvegarde 6,3 → 0,41 ms, reprise 7,6 →
  0,52 ms pour un état de 1,87 Mo sur Mac arm64 (1,4 ms par CRC sur le chemin portable), à
  valeurs identiques (`neost-selftest` confronte les trois chemins).
- **États autonomes** (`Machine::saveStateWithMedia` / `loadStateWithMedia`, 2026-11-24) :
  l'état `.state` intact, plus le contenu des deux lecteurs de disquette et un CRC, en un
  seul blob ; la reprise remonte les disquettes (fichier hôte réécrit là où il diffère) après
  avoir validé l'en-tête. Remplissage final toléré (taille fixe d'un frontend libretro).
  0,66 ms la sauvegarde et 0,76 ms la reprise, disquette de 720 Ko comprise. Hors du blob :
  disques durs et écritures STX, comme le `.state`. Gardé par `neost-selftest`
  (`tests/libretro_frontier_logic.cpp`). Sur le web, le bouton *Save state* écrit cet
  état, et la reprise recrée une disquette déposée disparue avec la page
  (`Fdc::recreateMediaFile`, dans son conteneur .st/.msa/.dim). Si le secteur de démarrage
  ne décrit pas une géométrie utilisable par le conteneur MSA ou DIM, NeoST choisit une
  géométrie qui couvre exactement l'image et conserve tous les secteurs à l'octet près,
  secteur de démarrage compris. Banc `--only statedisk` et
  `tests/media_writeback_logic.cpp`.

### Borne (kiosk)
- **Mode kiosk (borne / expo) — plein écran + menu in-game (2026-07-10)** : `--kiosk`
  (vrai plein écran EXCLUSIF, garde le focus, reste au-dessus de tout), `--kiosk-monitor N`.
  Config **figée** (`neost.cfg` jamais réécrit),
  souris capturée, joystick clavier activé. **Zoom adaptatif** (défaut, bascule F10) : cale
  la ZONE ACTIVE (rectangle matériel `activeTop`/`activeHeight`, jamais au pixel → zéro
  saccade) sur la hauteur écran ; quand la Glue signale une **bordure ouverte**
  (`Shifter::bordersOpen()` = `bordersTrick_` ou overscan V) on montre le buffer entier
  (hystérésis ~0,6 s anti-clignotement). **Menu in-game** (START/F9, jeu en PAUSE) : deux
  menus basculés G/D — liste des jeux triée par proximité (les phases B/C/D du jeu monté en
  tête via `neost::areSiblingImages`, `src/io/MediaScan.cpp`, préfixe+suffixe commun) et actions (Redémarrer / Clavier &
  souris / Quitter). Insérer une disquette = **échange à chaud SANS reboot** ; seul
  « Redémarrer » relance. **Page Clavier & souris** (SELECT/K, sans pause) : frappe brève
  (MAKE puis BREAK différé de ~4 trames) injectée au jeu qui tourne dessous. Navigation
  manette/clavier à **répétition temporelle** (400 ms puis 150 ms, indépendante du framerate
  à vide). Sorties : Alt+F4 ou Ctrl+Shift+Q (~0,7 s).
- **Menu kiosk — anglais, icônes FA, dossiers ROM & défilement rapide (2026-07-10)** :
  libellés du menu in-game passés en **anglais** (borne) + pictogrammes Font Awesome
  (gamepad, disque, clavier, dossier…). Nouvelle action **ROM FOLDERS** : gérer des dossiers
  de jeux/disques **additionnels** (scannés en plus de `disks/`), via un **navigateur piloté
  à la manette** parcourant tout le FS (chemin ABSOLU → « .. » remonte jusqu'à `/`) avec
  **raccourcis** racine / Home / **volumes montés** (portable : `/Volumes` macOS,
  `/run/media`·`/media`·`/mnt` Linux, filtrés par `is_directory`). Chaque dossier se retire
  d'une **croix ×** et est **auto-purgé** s'il n'existe plus ; liste **persistée** même en
  kiosk (`kiosk_romdir=` multiples, `saveConfig(force)`). **L1/R1** (ou Page↑/↓) = saut de
  page dans la liste des jeux. Footer « Roms found: N » (réserve calée sur le contenu, sans
  espace vide). Navigation manette/clavier à répétition temporelle sur toutes les pages.
- **Menu kiosk « Joysticks » : affectation des manettes hôte aux ports ST + boutons
  ESPACE/RETURN (2026-07-12)** : nouvelle action du menu in-game (START) — une ligne par
  manette détectée (pastille ● d'activité pour identifier physiquement chaque stick), le
  FEU fait tourner son rôle **AUTO → PORT 1 → PORT 0 → OFF** (AUTO = affectation
  historique 1ʳᵉ→P1/2ᵉ→P0 sur les ports libres ; plusieurs manettes épinglées au même
  port sont OR-ées). Persisté **par GUID** (`joymap=` dans neost.cfg, écrit même en kiosk
  comme ROM FOLDERS — le jid GLFW change au rebranchement, pas le GUID). Côté
  `io/JoystickInput.hpp` : `resolveAssign()` (partagé compose/menu), `compose(…, roles)`
  rétro-compatible (web inchangé). **Boutons X/Y = touches ESPACE/RETURN** (`readAux` /
  `composeAux`, make/break IKBD sur fronts, coupés pendant l'overlay) — X/Y sont retirés
  du FEU (A/B + gâchettes restent le feu) ; repli manette brute : boutons 2/3 (« standard
  mapping ») ou 1/2 (encodeur arcade). Les jeux « press SPACE » (EL…) se jouent 100 %
  manette. Vérifié sous Xvfb (page, cycle des 4 rôles, persistance/retrait `joymap=`,
  DS4 réel détecté) ; étalons `--tier fast` verts.

### Web
- **Web : démos embarquées** (2026-11-18) : sept démos (Blue Period retirée le 2026-11-25), chacune lancée dans la configuration où elle
  a été jouée sous EmuTOS FR (machine, RAM, 50 Hz) par `?demo=` + argv ; écartées celles qui n'y
  tournent pas. Banc `check_web_jspi.mjs --only demos`.
- **Web : commandes tactiles** (2026-11-18) : souris (pavé, tap, tap à deux doigts, L/R tenus), joystick
  8 directions + FEU/ESPACE, clavier ST à l'écran (libellés selon le pays du TOS), repli plein écran
  immersif pour Safari sur iPhone, sélecteurs de fichier sur appareil tactile. Grammaire de l'APK.
  Refait le 2026-12-16 pour le téléphone : un seul mode à la fois (Mouse | Joystick | Keyboard,
  gardé dans le navigateur), commandes autour de l'image et jamais dessus. Portrait : barre
  (logo, modes, ✕), image pleine largeur, pupitre dessous ; paysage plein écran : image centrée à
  pleine hauteur, commandes dans les marges. Joystick à pavé flottant, FIRE et bouton 2 (l'autre
  ligne de bouton de l'IKBD : bouton gauche si le joystick est au port 1, droit s'il est au port 0)
  et SPACE ; clavier compact à deux couches sur écran étroit. Tout ce qui est tenu se relâche au
  changement de mode, de port, d'orientation et à la perte du focus.
  Banc `check_web_jspi.mjs --only touch` (Chrome ; disposition seule sous Firefox). ⚠ Jamais
  essayé sur un vrai téléphone.
- **Web : save-states, ROM locale, capture** (2026-11-18) : *Save state* télécharge un `.state`, déposé
  sur l'écran il restaure (en-tête validé avant, refus motivé ; pendant un blit garé, sauvegarde refusée
  et restauration au déroulement de l'instruction). Une image TOS déposée (en-tête `$60` exigé) reste
  dans la page et rejoint le menu ROM. *Screenshot* : PNG de la vue affichée. Banc `check_web_jspi.mjs
  --only saves` (Chrome, Firefox). Idée reprise de la copie `ajfarrell75/atarist1`.
- **Web : disquettes gardées dans le navigateur** (2026-12-19) : l'image déposée et ce que l'Atari y écrit (`Fdc::writeBack`,
  compagnon `.wd1772` des `.stx`) reviennent dans A: et B: à la visite suivante. Case « Keep my floppies in this browser »
  (décochée = base effacée), bouton « Forget this floppy » (`neost_eject_disk`, puis effacement), stockage plein dit dans la
  page. Mécanisme et banc : [WebAssembly : médias gardés (IDBFS)](../DEV.md#webassembly--médias-gardés-idbfs)
- **Web : vrai processeur du clavier** (2026-12-19) : bloc « Keyboard processor » (simulé ou HD6301), ROM fournie par
  l'utilisateur (`neost_set_ikbd_rom`, `neost_remove_ikbd_rom`), refusée sinon avec retour au clavier simulé ; jamais livrée.
  → [Ce qui se bascule](LLE_HLE.md#ce-qui-se-bascule)

### libretro et Android
- **libretro, `.gemdos`** (2026-12-30) : dossier `.gemdos`, ou son archive, ouvert comme disque dur GEMDOS. → [LIBRETRO.md](LIBRETRO.md)
- **Libretro et Android : vrai processeur du clavier** (2026-12-19) : option `neost_ikbd` du module (ROM du joueur
  dans `system/neost/ikbd.rom`, états de l'autre clavier repris en changeant de mode, refus propre sans ROM ; cas
  `ikbd_*` de `run_libretro.py`) ; section KEYBOARD de la page ROM d'Android (sélecteur de fichiers du système, ROM
  copiée dans le stockage privé, `keyboard.cfg`). Jamais livrée : gardes de `packaging/libretro/package_libretro.sh` et `packaging/android/build_apk.sh`
  ([LLE ou HLE](LLE_HLE.md#ce-qui-se-bascule)).
- **TT030 et Falcon030 sur tous les frontends** (2026-12-04) : EmuTOS
  512 Ko (`etos512us`, `etos512fr`) embarqué dans les paquets de bureau, le paquet libretro
  (`firmware2` du `.info`), l'APK et le paquet web. Android : entrées TT030 et Falcon030 de la
  page ROM, réglages RAM, moniteur et sortie écoutée (`machine.cfg`). Web : `?machine=tt|falcon`,
  RAM du modèle, `?monitor=vga|rgb|tv`. Borne : `machine=` de `neost.cfg`. Image du VIDEL et du
  TT à taille variable sur GLES2, aspect commun au bureau, au web et à la borne. Bancs :
  `check_web_jspi.mjs --only machines`, `smoke_package.sh` (phase 2b), étape CI du job `pixel`.
  Détail propre au TT030 (EmuTOS 512 Kio embarqué, `etos512us.img` et `etos512fr.img`, GPL) :
  - **Paquets** macOS, AppImage, Windows et Raspberry Pi (`packaging/stage_free_data.sh`) et paquet libretro (`system/neost`, entrée `firmware2` du `.info`).
  - **Android** : entrées « EmuTOS 512K US  -  TT030 » et « EmuTOS 512K FR  -  TT030 » de la page ROM (`src/android/AndroidRoms.hpp:44-45`) ; réglages RAM (2, 4, 10 Mio), TT-RAM (aucune, 4, 16, puis 32 à 1 024 Mio pour les cartes de tiers, 2026-12-05 ; `kTtFastRamMiB` de `src/android/AndroidRoms.hpp:159`, relu le 2027-01-01), moniteur (VGA couleur, mono 1280 × 960) et sortie écoutée ; page DRIVES : disque dur sur la cible SCSI 0, disque compact sur la cible 6 ([README du paquet](../packaging/android/README.md#réglages-du-tt030-et-du-falcon030)).
  - **Web** : `?machine=tt`, RAM 2, 4 ou 10 Mio (défaut 4), TT-RAM `?ttram=0|Nm` (N multiple de 4 jusqu'à 256, grammaire de `neost.cfg` ; liste de la page de 4 à 256 Mio, une taille hors liste de l'URL garde son entrée ; `kWebTtRamMaxMiB = 256` de `src/web/main_web.cpp:1885` et `web/shell.html:492`, relus le 2027-01-01), bouton *Screen* pour le moniteur mono ; *Hard disk image…* (SCSI 0) et *CD image…* (SCSI 6).
  - **Borne** : `machine=tt` dans `neost.cfg` ([KIOSK.md](KIOSK.md#tt030-et-falcon030)).
  - **Débogage** (2026-12-04) : fenêtre *Chips* (PMMU avec traduction d'une adresse, FPU, MFP et second MFP, SCU, SCC, 5380 et DMAC, NVRAM du MC146818 éditable), fenêtre CPU 68030 (piles, VBR, CACR), débogueur et explorateur de bitmaps en adresses 32 bits (TT-RAM). Headless : `--inspect-at N VUES`, `--translate HEX` ([DEV.md](../DEV.md#débogage-headless-loutil-n1)).
  - Le quartz est partout celui du headless : `resolveQuartz` impose l’oscillateur unique de 32,215905 MHz.
- **Dongles sur les trois frontends** (2026-11-12) : pages du web et d'Android, format `dongles.cfg` partagé.
  **Anneau MIDI** réglable dans la page MIDI du GUI (`midi_net=`).
- **Frontière libretro** (2026-11-24, [libretro](LIBRETRO.md)) : `Machine::switchTos`,
  `armAudioClocks`, `freezeHostClocks`, `setJoysticks` (recettes que les frontends
  recopiaient) ; journaux du cœur détournables (`neost::log::setSink`) ; verrous du cadrage
  tenus par l'appelant (`FramingLatch`) ; annonce de géométrie et de cadence
  (`pacing::AvTracker`) ; bits joystick sans GLFW (`io/StJoyBits.hpp`) ; option `NEOST_PIC`
  (cœur PIC à visibilité cachée, lié dans une `.so` par `neost-shared-probe`, CI Linux).
- **Cœur libretro `neost_libretro`** (2026-11-25, `src/libretro/neost_libretro.cpp`,
  `-DNEOST_PIC=ON -DNEOST_BUILD_LIBRETRO=ON`) : 25 `retro_*` exportés ; zoom adaptatif par
  rognage et `SET_GEOMETRY` ; cadence du TOS annoncée d'emblée ; TOS choisi dans
  `system/neost/` ; machine automatique (redémarrage sur le matériel qu'un programme lit sans
  gestionnaire) ; copies privées des disquettes, `.m3u`, disquettes sœurs, R3 ; chargement
  accéléré moteur allumé ; autorun des disquettes non amorçables ; programmes sur C: ;
  états autonomes complétés à une borne ; souris au stick droit ; options v2. Disquette
  de sauvegarde FAT12 par jeu, 11,025 à 96 kHz, filtres de sortie et activation indépendante
  des entrées hôte. Légendes et temporisations du clavier virtuel, pixels carrés et 4:3 fixe. Shaders slang
  dans `packaging/libretro/shaders/`. Bancs `tools/run_libretro.py`, `tools/check_slang.py`
  (CI « Cœur libretro »). Détail et limites → [Fonctions du module et cas du banc](LIBRETRO.md#fonctions-du-module-et-cas-du-banc).
- **Options libretro du 2026-12-07** : options matérielles, configuration par liste M3U, lecteurs A et B,
  Disc Control en pause, disquette suivante en B, redémarrages, cadrage, témoins de disquette, compteurs de
  performance, état de réveil vidéo, souris relative, directions.
  [Fonctions du module et cas du banc](LIBRETRO.md#fonctions-du-module-et-cas-du-banc)
- **Cœur libretro pour la chaîne de libretro** (2026-12-17) : `.gitlab-ci.yml` sur les modèles
  CMake de libretro, `-DNEOST_LIBRETRO_ONLY=ON`, `.info` contrôlé, EmuTOS britannique intégré
  pour ST et STE. Programmes et dossiers `.gem` montés depuis une copie privée ; écritures
  GEMDOS suivies par un journal (`GemdosHd::setHostJournal`) que défont l'anticipation, le
  retour arrière, le netplay et les reprises de la session (copie de secours dans
  `saves/neost/undone/`, tout ou rien) ; racines de C: rebasées au chargement d'un état pris
  ailleurs ; carte mémoire gardée valide après un redémarrage automatique. Détail et limites →
  [libretro](LIBRETRO.md).
- **Android, restes de la chasse (2026-11-12)** : page ROM Android, clavier essayé sur émulateur arm64.
  Récit : [archive du CHANGELOG 0.6](archive/CHANGELOG_0.6.md), « Restes de la chasse ».

### Mode serveur et MCP

- **Mode serveur et pilotage externe déterministe** (headless, [serveur § 4](SERVER.md#4-observer----probe---probe-every---hash-ram)) :
  `--probe NOM=ADR:LEN` (répétable, 1/2/4 octets big-endian), `--probe-every N`,
  `--hash-ram ADR:LEN` → une ligne `probe frame=… screen=<hash> ram=<hash> NOM=0x…` par
  échantillon sur **stdout** (les journaux restent sur stderr). Lecture `Bus::peek8` :
  **aucun effet de bord**, donc l'espace I/O se lit `$FF`.
- **Mode serveur** (`--server`, [serveur § 5](SERVER.md#5-le-mode-serveur----server)) : boucle de commandes texte sur stdin/stdout — `run N`,
  `play SCRIPT`, `joy`, `key`, `mouse`, `peek`, `observe`, `save`/`load` sur des
  emplacements d'état **en mémoire**, `export`/`import`, `probe`, `shot`, `slots`,
  `insert`/`eject` (disquette changée à chaud, vue par le TOS à toutes les phases VBL —
  `tools/check_server_media.py`).
  `run`/`play`/`load`/`observe` répondent avec les champs d'observation : un rollout = UN
  aller-retour. Équivalence avec la boucle `--frames` vérifiée au palier `fast`
  (`tools/run_server_equiv.py`), verdict MUTATION-TESTÉ.
- **Débogage au tuyau** (`--server`, 2026-12-19) : `break` (adresse ou symbole), `watch`
  (grammaire de `--watch`, symbole permis), `breaks`/`delete` (identifiants stables), `cont`
  (raison de l'arrêt en jetons `stop=`), `step`, `next`, `finish`, `regs`, `poke` (RAM
  seulement, tout ou rien), `disasm`, `symbols FICHIER auto` (base du processus courant lue
  dans `os_run`), `sym`, `heat` (cellules les plus sollicitées), `shot` en PNG. Un arrêt au
  tuyau laisse le même état, au bit près, que `--break` dans la boucle `--frames` ; s'arrêter
  et repartir ne change rien à la suite. Fuzz court au palier `fast`. → [Commandes de débogage](SERVER.md#commandes-de-débogage).
- **Serveur MCP** (`tools/neost_mcp.py`, 2026-12-19) : pont stdio JSON-RPC 2.0 au-dessus de
  `--server`, aucune socket ; 23 outils (lancer un programme, points d'arrêt, exécution, pas,
  registres, mémoire, désassemblage, symboles, capture PNG, carte de chaleur). Médias copiés
  avant montage. Scénario d'agent rejoué au palier `fast` (`tools/run_mcp_bridge.py`).
  → [Serveur MCP](SERVER.md#12-serveur-mcp--toolsneost_mcppy).
- **Point d'entrée unique** `tools/drive.py` (menu : `server`, `memdiff`, `explore`,
  `oracle`, `compile`, `equiv`, `hatari`, `doc`) et **`tools/drive_memdiff.py`** : trouver
  les variables d'un jeu en RAM par diff d'états pilotés par le serveur (candidats = « change
  avec l'entrée » − « change avec le temps »), 512 Ko en 0,4 s. Spécification du protocole
  serveur, indépendante du langage, dans [Spécification du protocole](SERVER.md#spécification-du-protocole-pour-écrire-un-client).
- **Oracle différentiel NeoST↔Hatari** (`tools/drive_oracle.py`) : le même script
  d'entrées rejoué des deux côtés, images comparées, décalage de boot mesuré en deux
  passes. Repose sur `tools/hatari_neost_oracle.patch` (script joystick daté par VBL +
  graine `HATARI_SEED`) et sur `--joy-script-compile`. Client Go-Explore d'exemple :
  `tools/drive_explore.py`.

### Headless et bancs
- **`neost-headless`** : trace d'instructions façon MAME, registres, IRQ (`--irq`), capture
  PPM, injection clavier (`--keys`) / souris (`--walk-mouse`), bouclage (`--loopback`).
  C'est l'outil de débogage principal.
- **Headless — `--sound-dump F.wav`** : dump audio 48 kHz stéréo s16 de la boucle `--frames`,
  même chaîne que la GUI (YM2149 horodaté modèle push + DMA STE + gains/tonalité LMC1992,
  débit exact sans asservissement d'anneau) → l'A/B audio contre l'oracle Hatari (WAV) ou
  entre configs devient scriptable (profil RMS par seconde). → [Dumps son](../DEV.md#dumps-son---ym-dump---sound-dump)
- **`tools/trace_diff.py`** : aligne une trace NeoST et une trace Hatari sur un PC commun
  (`--align-pc`) et localise la première divergence (flux PC + registres). Recette :
  [cartouches de diagnostic, `--loopback`, `trace_diff`, oracles Hatari](../DEV.md#recettes--cartouches-de-diagnostic---loopback-trace_diff-oracles-hatari)
- **Suite étalons headless** : manifeste `tools/etalons.json`, `fetch_etalons.py`, `run_etalons.py`, `compare_screenshot.py`,
  `hatari_oracle.sh` (oracle PNG, `--oracle`). → [Suite headless NeoST](TEST_SOFTWARE.md#suite-headless-neost-toolsrun_etalonspy)
- **Horloge IKBD figée en headless** (`Ikbd::setClock`, 1ᵉʳ jan 2026 12:00:00 comme la RTC) : EmuTOS affiche la date/heure du
  bureau depuis l'horloge IKBD (commande `$1C`), pas la RTC ; figée, l'étalon `etos_ste_boot` est déterministe.
  → [Le contrat de déterminisme](SERVER.md#1-le-contrat-de-déterminisme)
- **Frontends et outils, chasses du 2026-11-12** (12 chasses en lecture seule, puis 9 lots de correction ; format
  d'état v64) : 12 tables clavier par pays ; `neost.cfg` sans variables d'environnement ni chemins rognés ; options
  headless strictes ; mode serveur pendant un blit garé ; outils Python sans faux vert ; CI (rejeux, `hdiutil`,
  PGO Pi, smoke GEMDOS). Récit : [archive du CHANGELOG 0.6](archive/CHANGELOG_0.6.md), « Deux chasses aux bugs, neuf lots de correction », et
  ses autres entrées du 2026-11-12.

## Logiciels et ROM validés de bout en bout

Ce qui garde chaque titre aujourd'hui ; le mécanisme est dans la section de la puce, le récit dans
[CASE_STUDIES.md](CASE_STUDIES.md).

| Titre | Ce qui le garde | Où lire |
| --- | --- | --- |
| Chaque TOS présent jusqu'au bureau, Mega ST compris (2026-11-04) | étalons `boot_tos*` de `tools/etalons.json` | [Suite headless NeoST](TEST_SOFTWARE.md#suite-headless-neost-toolsrun_etalonspy) |
| **Arkanoid** (Imagine 1987) : jouable sous TOS 1.00 US/UK, boucle sur `$31736` sous TOS 1.02 comme Hatari | aucun étalon ni parcours, le disque n'est plus dans le dépôt | ligne « Arkanoid » du tableau de [CASE_STUDIES.md](CASE_STUDIES.md) ; modèle FDC rotationnel, § Disquette |
| **Diagnostic ST « Field Service » v4.4** (cartouche) : batterie Z (RAM/ROM/Clavier/Audio/MFP-Glue-Timing/BLiT) = Pass ; Floppy → Test Speed = ~200 ms/tour (300 RPM) | aucun étalon trouvé dans `tools/etalons.json` | § RTC RP5C15 (batterie Z), § Disquette (Test Speed) |
| **Enchanted Land** (Thalion 1990) : logo et pluie conformes à l'oracle Hatari, jeu jouable après une touche | aucun étalon trouvé dans `tools/etalons.json` | § Vidéo (machine Glue LIVE dans `videoCounter()`) ; ligne « Enchanted Land » de [CASE_STUDIES.md](CASE_STUDIES.md) |
| **The Cuddly Demos** : menu fullscreen statique stable, conforme aux briques d'Hatari | étalon `cuddly_demos` | § Vidéo (VDE_On live) ; ligne « The Cuddly Demos » de [CASE_STUDIES.md](CASE_STUDIES.md) |
| Lemmings (cracktro), Out Run (répertoire) : chargent depuis la disquette | aucun étalon cité | § Disquette |

`--disk-at` change la disquette en cours.
