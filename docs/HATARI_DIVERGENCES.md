# Divergences NeoST ↔ Hatari — inventaire par sous-système

**But.** Inventaire des écarts entre NeoST et la **référence comparative Hatari**, rangé par
sous-système : ce qui diffère aujourd'hui, pourquoi, et ce qui le tranche. Le comportement
du vrai Atari prime : un écart peut venir d'un défaut d'Hatari, et l'égalité avec Hatari ne
prouve pas la fidélité (`CLAUDE.md`, `docs/REFERENCE_LADDER.md`). Le récit des audits qui ont
produit ces entrées (onze passes, de juin à août 2026) est aux archives du CHANGELOG ([0.5 et avant](archive/CHANGELOG_0.5_et_avant.md),
[0.6](archive/CHANGELOG_0.6.md)), à leur date ;
ici ne vit que l'état. Dix-sept sections : §§ 1 à 15 pour ST, Mega ST, STE et Mega STE (avec le SCSI du TT au
§ 4 et les patchs TOS d'Hatari au § 14), § 16 pour les extensions, § 17 pour le Falcon030, où sont aussi
rangés deux relevés comparés avec Hatari, NemBench 2.1 et DSPBench 3.0b.

## Mode d'emploi

**Une entrée = un écart**, sous son sous-système, une seule fois. Quand un écart change de
statut, on réécrit son entrée ; on n'en ajoute pas une seconde. L'entrée la plus récente
fait foi ; le détail de l'enquête va au `CHANGELOG.md`.

Forme d'une entrée :

```
- **[ID] Titre court** · statut · sévérité · date — ce qui diffère, ce qui le tranche.
  NeoST : `Classe::méthode` (`Fichier.cpp:ligne`). Hatari : `fonction` `fichier.c:ligne @ révision`.
  Preuve : [grade] source. Garde : étalon, test ou banc.
```

Chaque sous-système a la même charpente, pour qu'un ajout soit évident :

1. une ligne **Concordant** : ce qui a été comparé et trouvé identique ;
2. **Écarts ouverts** : un défaut ou une incertitude de NeoST, non tranché ;
3. **Écarts voulus** : NeoST suit une source de rang supérieur à Hatari (fiche, document
   Atari, ROM, netlist, RTL) ou fait un choix de modèle assumé — **ne pas réaligner** ;
4. **Refermés** : écarts qui ont existé et que NeoST a fermés, une ligne chacun, pour qu'on
   ne les redécouvre pas ;
5. **Faux positifs** : écarts annoncés puis réfutés — ne pas rouvrir.

Une rubrique vide ne s'écrit pas : une ligne sous « Concordant » dit lesquelles sont vides
(« Écarts ouverts, faux positifs : aucun. ») ; deux rubriques des §§ 4 et 5 portent encore l'ancien « — ».
Chaque sous-titre porte le nom de son sous-système
(« ### MFP — écarts ouverts », « ### Blitter — écarts voulus (ne pas réaligner) », « ### Blitter — refermés »,
« ### Blitter — faux positifs » ; préfixes des §§ 7 à 15 : Bus, Blitter, SCC et SCU, RTC, FPU, CPU, GEMDOS HD, TOS,
E/S), pour que `grep -n '^#'` dise de quelle puce il s'agit.

**Statuts.**

| Statut | Sens |
|---|---|
| **ouvert** | défaut ou incertitude de NeoST, à trancher |
| **voulu [B]**, **[C]**, **[D-RTL]** | NeoST suit une fiche, un document Atari, une ROM ou une netlist/un RTL contre Hatari |
| **assumé** | choix de modèle sans source supérieure, documenté ; un [F] dit ce qui le trancherait |
| **extension** | comportement que ni le matériel ni Hatari ne définissent (confort, médias) |
| **refermé** | NeoST aligné ou corrigé, à la date dite |
| **faux positif** | écart réfuté |

**Sévérité** : **haute** = casse un logiciel ou un boot · **moyenne** = fidélité visible ou
audible · **basse** = cas-limite, cosmétique, ou sans logiciel connu qui l'exerce.

**Identifiants.** Le préfixe nomme le sous-système : `M`, `MC` MFP, `V`, `WS` vidéo, `D` FDC,
`S` son, `BU` bus, `BL` blitter, `SC` SCC, `CPU` 68000 ; au § 17, `FS` socle, `F40` 68040, `DSP`, `XB` Crossbar,
`FI` IDE, `FR` horloge DS1287, `FC` SCSI, `VD` VIDEL ([FO1] et [FO2], fermés le 2026-12-04, sont retirés ; [DSP17]
est nouveau). Les entrées Blitter s'appelaient
`B1`/`B3`/`B4` jusqu'au 2026-08-25 (commits antérieurs). La 6ᵉ passe (2026-07-12) avait
numéroté ses restes par **sévérité** (`M3`, `B1`…`B15`, sans rapport avec `BL1`…) : ces
numéros sont conservés, suffixés « (6ᵉ p.) ».

**Ancres.** Les `fichier:ligne` NeoST sont des **ancres** : c'est le **symbole** cité qui fait
foi (`grep`, pas `sed -n`) ; `tools/check_doc_anchors.py` (palier `fast`) vérifie que chaque
`Classe::méthode` cité existe. Lignes NeoST revérifiées le **2026-11-12**. Côté Hatari, une
citation vaut pour la révision qu'elle nomme : `@ f0736b24` a été lue à l'épingle d'alors
(v2.6.1-devel du 2026-08-18) et n'a pas été relue depuis, `@ 36a8acf0` et `@ a03cd7c3` à ces
révisions ; une citation sans révision date des passes de juin à août 2026 (arbres `c9906f1`
puis `981f291`) et peut avoir glissé de quelques lignes. Épingle courante :
[Installer et épingler l'oracle](HATARI_AUTOMATION.md#installer-et-épingler-loracle--toolssetup_hatarish).

**Hors périmètre** (non comptés comme écarts) : moteur FDC `_MFM`/DPLL (KFS ; l'IPF et la SCP sont
converties au montage par un décodeur libre, § FDC), VME, FPU « not found » sur Mega STE (correct :
Hatari n'émule pas le VME), USART relayée vers un tty hôte, son en mode headless. Mega STE :
schéma rév. 2 là où il est cité, Hatari ailleurs.

Les deux documents qui précédaient celui-ci, `docs/IKBD_HATARI_DIFF.md` et `docs/SOUND_HATARI_DIFF.md`,
sont supprimés : ils listaient comme absents des comportements implémentés depuis (verdicts repris en § 6 et § 5).

## Bilan par sous-système

| § | Sous-système | Fidélité | Ouverts (moyenne / basse) |
|---|---|---|---|
| 1 | MFP 68901, USART | très élevée | 0 / 2 |
| 2 | Vidéo (GLUE, MMU, Shifter) | très élevée | 1 / 8 |
| 3 | FDC WD1772, DMA, STX, IPF | très élevée | 0 / 3 (+ D1/D2 assumés) |
| 4 | ACSI, et SCSI du TT en sous-section (`TtScsi.cpp` ↔ `ncr5380.c`) | élevée | 0 / 2 |
| 5 | Son (YM2149, DMA STE, LMC1992) | très élevée | 0 / 0 |
| 6 | ACIA 6850, IKBD HD6301, MIDI | très élevée | 0 / 1 |
| 7 | Bus, mémoire, bus error | très élevée | 0 / 0 |
| 8 | Blitter | très élevée (données byte-identiques) | 1 / 0 |
| 9 | SCC Z85C30, SCU (Mega STE) | élevée | 0 / 3 |
| 10 | RTC RP5C15 | élevée | 0 / 0 |
| 11 | FPU 68881 | très élevée | 0 / 0 |
| 12 | CPU 68000 et intégration | très élevée | 0 / 0 |
| 13 | GEMDOS HD | élevée (écarts voulus nombreux) | 0 / 0 |
| 14 | TOS et configuration | — | 0 / 1 |
| 15 | E/S : imprimante, pads, joysticks | élevée | 0 / 0 |
| 16 | Extensions NeoST (`UltraSatan.cpp`, `Isp1160.cpp`, sans équivalent Hatari) | hors fidélité | — |
| 17 | Falcon030 — socle, 68040, DSP56001, Crossbar, IDE et NVRAM, SCSI, VIDEL (`Bus.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔ `ioMemTabFalcon.c`, `falcon/*.c`) | profil Falcon030 | 0 / 0 |

Les fichiers comparés sont dans le titre de chaque section ; la correspondance fonction par
fonction est dans [HATARI_MAPPING](HATARI_MAPPING.md). Les décomptes suivent les rubriques
« Écarts ouverts » ci-dessous ; un écart voulu n'est pas compté. Aucune divergence connue ne casse un boot EmuTOS (ST, STE, Mega STE) ni un boot
disquette `.ST` normal.

---
## 1. MFP 68901 — `Mfp.cpp` ↔ `mfp.c`, `rs232.c`

**Concordant** : chaîne d'interruption (IER/IPR/IMR/ISR/VR, délai de 4 cycles vers le CPU
`kIrqDelayToCpu` ≙ `MFP_IRQ_DELAY_TO_CPU` ([D] `mfp.c:374 @ f0736b24`), IACK, fin d'interruption automatique ou logicielle,
antidatage), timers datés, compteur vivant, comptage d'événements Timer A/B. NeoST rend le
vecteur parasite `$60` qu'Hatari laisse en TODO.

### MFP — écarts ouverts

- **Retombée de l'IRQ immédiate** · ouvert, suivi · basse — identique à Hatari aujourd'hui ;
  Hatari porte un TODO pour un délai mesuré. NeoST : `Mfp::updateIrq` (`Mfp.cpp`).
  Hatari : `mfp.c:789`.
- **Phase de l'horloge des timers à la mise sous tension** · ouvert [F] · basse — front 0 au
  cycle 0 (cf. « Départ des timers » ci-dessous). Tranché par : une mesure de la phase
  XTAL/CPU sur machine.

### MFP — écarts voulus (ne pas réaligner)

- **Compteur gardé en quittant le mode délai** · voulu [B] · basse · 2026-12-03 — passer un Timer A ou B
  en marche du mode délai au comptage d'événements ou au mode pulse, ou l'inverse, garde le compteur
  vivant (`Mfp::writeTimerCtrl` ; [B] MC68901 § 5.1.1 p. 5-1, § 5.2.1 p. 5-5 : seules l'expiration et
  l'écriture de TxDR timer arrêté rechargent). Hatari ne le fige qu'à l'arrêt
  (`MFP_TimerACtrl_WriteByte`, `mfp.c @ 36a8acf0`) : le compteur y revient à sa valeur de départ. Le
  prescaler changé en marche, délai à délai, reste à part (TODO § 3.2, « Fiche contre code, restes de l'audit »). Test : `mfp_mode_change_logic.cpp`.
- **TAI gardée par le /RESET** · voulu [B] · basse · 2026-11-27 — Hatari remet `TAI = 0` dans
  `MFP_Reset` (`mfp.c:565 @ 36a8acf0`). TAI est une broche ([B] MC68901 § 5.1.3 p. 5-4) : sur STE, la
  ligne XSINT du son DMA, qui joue à travers le /RESET. NeoST la garde (`Mfp::resetChip`) et ne la
  remet à 0 qu'à la mise sous tension ; sinon un Timer A en comptage perd le front suivant.

- **BREAK reçu par l'USART** · voulu [B] · basse · 2026-11-12 — Hatari ne reçoit pas de BREAK ; NeoST
  pose B et l'IRQ de fin de BREAK en bouclage ([B] MC68901 fig. 6-3, § 6.2.3, `Mfp::receiveSerialBreak`).

- **Quartz maître au choix** · extension · basse · 2026-11-12 — NeoST permet le quartz STF NTSC
  (32 042 400 Hz) ou STE NTSC (32 215 905 Hz) ; Hatari définit ces valeurs
  (`clocks_timings.c:138,144 @ f0736b24`) mais garde le PAL (`:178`). Au défaut, aucun écart. Le YM
  du STE et du Mega STE suit SCLK chez les deux depuis le 2026-12-26 ([B] schéma STE C300780-001 f. 2 et 3).

- **Lecture du compteur dans le dernier cycle MFP fractionnaire** · voulu [B] · basse ·
  2026-11-12 — `Mfp::liveTimerCount` (`Mfp.cpp`) rend `ceil(reste / prescaler)` sur le
  reste EXACT (sous-cycles CPU), plafonné au compte de départ de la période. [B] MC68901
  janv. 1984 § 5.1.1 p. 5-1 : chaque impulsion décrémente, à 01 la suivante recharge — une
  donnée non nulle ne se relit jamais $00. Tronquer d'abord le reste en cycles MFP entiers
  (ce que faisait NeoST, comme `MFP_CYCLE_TO_REG` `mfp.c:393 @ f0736b24` sur un reste déjà
  entier) rendait un cran trop bas pendant la fraction de cycle MFP qui précède chaque
  décompte, et $00 juste avant l'échéance. Le plafond couvre la fraction de cycle MFP d'un
  départ frais, avant que le prescaler n'attaque. `mfp_poll` (snapshot) recalé : 352 px sur
  25 lignes, toutes TADR = ancien + 1, IPRA inchangé, dont les deux lignes qui relisaient $00
  (y = 51 et 100) et relisent $01. Test : `testMfpTimerLiveRead` (selftest).
- **Arrêt dans le dernier intervalle de prescaler** · voulu [B], titre à l'appui · moyenne ·
  2026-11-10, complété le 2026-12-05 — `Mfp::storeStoppedCounter` (`Mfp.cpp`) conserve 1
  à l'arrêt au lieu de recharger.
  [B] *MC68901 Advance Information*, janv. 1984, § 5.1.1 p. 5-1 et Fig. 5-3 p. 5-6/5-7
  (`MC68901_Jan84.pdf`, SHA-256 `5441a092…`) : le compteur reste à 01 jusqu'à l'impulsion
  suivante ; l'arrêt inhibe le comptage et perd seulement le résidu du prescaler. Hatari
  `mfp.c:1645-1657 @ 36a8acf0` (`MFP_ReadTimer_CD`, même règle dans `MFP_ReadTimer_AB`)
  recharge depuis TxDR tout timer arrêté dans son dernier intervalle (commits `be1be10e`,
  2008, « Froggies Over The Fence », alors à 256, et `621ffc94`, 2025, « ST Connexion demos to
  save/restore MFP state »). **Le titre cité contredit la règle** : la routine `$4F50` de
  ST Connexion passe avec l'arrêt littéral et se **bloque** avec la règle d'Hatari (essai NeoST du
  2026-12-05) :
  [Punish Your Machine : ST Connexion sauve le MFP par impulsions de Timer A](CASE_STUDIES.md#punish-your-machine--st-connexion-sauve-le-mfp-par-impulsions-de-timer-a-2026-12-05).
  Le décompte qu'un vrai 68901 fait pendant une impulsion courte est modélisé à part (« Décompte
  engagé à l'arrêt », ci-dessous). Froggies Over The Fence : disquettes absentes de ce poste, non
  rejoué. Garde : `tests/mfp_pulse_logic.cpp`, quatre timers, quatre dates avant expiration,
  lecture, arrêt, attente arrêté et reprise (64 assertions), et la boucle de ST Connexion en puce
  nue. Pas une capture sur machine.
- **Décompte engagé à l'arrêt** · [D] RTL · moyenne · 2026-12-05 — `Mfp::storeStoppedCounter`
  (`tickLatched`, arrêt par TxCR = 0) : un arrêt dans la dernière horloge des timers avant un
  décompte n'annule pas ce décompte ; à 01, recharge et fin de comptage. [D] RTL MiSTery
  `atarist/mfp_timer.v:119,145-177,202 @ a00deb5` : `timer_tick` bascule au div-ième front, le
  décompte a lieu au front suivant, `delay_mode` reste vrai à l'arrêt. Hatari n'a pas ce
  mécanisme : il date le départ du timer en arrière (`pending_cyc`, trace `mfp_start` de la
  boucle de ST Connexion : chaque impulsion de 12 cycles y décompte exactement un). Les dates
  d'un timer qui court ne changent pas. [F] à 01 : MiSTery (l. 122-124, « from Hatari ») laisse
  00 sans recharge ; NeoST suit la fiche § 5.1.1 (recharge). [C] contrat : la boucle `$4F50`
  exige qu'une impulsion de 3,68 horloges des timers (/4) décompte au moins parfois ; avant,
  écran noir définitif. Tranché par : une mesure d'impulsions courtes sur un 68901. La fin de
  comptage est datée du front du décompte (`timerDueSub_`), comme celle d'un timer qui court,
  pas de l'écriture. La retombée de TAI/TBI en mode impulsion, elle, perd le décompte engagé :
  [F] lu dans [B] § 5.1.2 p. 5-2 (l'entrée arrête aussi le compteur principal), sonde
  `mfp.pulse_gate_fall_drops_latched_count`, tranché par la même mesure sur une retombée de TAI.
- **Élection par priorité fixe** · voulu [B] · moyenne · 2026-11-10 — MC68901 janv. 1984
  § 3.1 et § 3.1.1 p. 3-1, MK68901 p. 9 : seule la priorité fixe choisit le canal.
  `Mfp::checkPendingInterrupts` (`Mfp.cpp`) la suit ; le front IRQ reste daté de la plus
  ancienne requête éligible (`Mfp::earliestEligible`, `Mfp.cpp`), d'où l'élection
  groupée `Mfp::flushIrqUpdate` (`Mfp.cpp`), gardée pour cette date. Hatari
  `mfp.c:998 @ f0736b24` n'élit que la requête la plus ancienne d'une même instruction
  (règle de 2013 pour les Fuzion CD Menus 77, 78 et 84). Les trois menus tournent sous NeoST :
  `docs/CASE_STUDIES.md` § Fuzion.
- **Impulsion de comptage au changement d'AER en event-count** · voulu [B] · basse ·
  2026-11-10 — MC68901 janv. 1984 § 5.1.3 p. 5-4 (« changing the state of the edge bit while
  the timer is in the event count mode may produce a count pulse ») et § 4.2.2 note p. 4-2
  (détecteur = XOR du bit de front et du tampon d'entrée) : l'impulsion naît quand l'entrée
  vaut déjà le nouveau bit. NeoST la compte pour le Timer A (TAI, AER bit 4, `Mfp::write8`,
  `Mfp.cpp`) et le Timer B (DE, AER bit 3, `Machine::retargetTimerB`, `Machine.cpp`),
  datée à l'écriture. Hatari `mfp.c:2742-2810 @ f0736b24` déplace seulement le front du
  Timer B. Gardes : 5 assertions Timer A (`tests/mfp_pulse_logic.cpp`), 6 Timer B
  (`tests/machine_timer_b_aer_logic.cpp`). Aucun logiciel du corpus ne l'exerce (56 étalons
  identiques à l'octet par `cpu_swap_gate.py`, 19 parcours verts) ; un titre réel qui
  divergerait primerait sur la fiche, qui dit « may ».
- **Départ des timers sur l'horloge des timers** · voulu [B] · moyenne · 2026-11-10 —
  MC68901 janv. 1984 § 5.1.1 p. 5-1 : le prescaler compte l'horloge XTAL (2,4576 MHz),
  asynchrone du CPU ; un départ frais attend le front suivant, son délai varie d'une fraction
  de cycle MFP selon la phase de l'écriture (`Mfp::scheduleTimerAt`, `Mfp.cpp`). Hatari
  démarre au cycle CPU exact et n'imite la gigue que par un aléa de ± 2 cycles MFP réservé à
  Lethal Xcess (`mfp.c:1386-1392 @ f0736b24`). Effets : Lethal Xcess STE garde sa bordure haute
  en partie (`docs/CASE_STUDIES.md`) ; `mfp_poll` et `blitter_hog` passent de `hatari` à
  `snapshot` ; `dmasnd_poll` reposé ; `nocooper` capture une trame plus tard, à 0 px.
- **Reset du MFP** · voulu [B] · basse · 2026-11-04 — TADR…TDDR et les compteurs restent ;
  SCR, UCR, RSR s'effacent et l'USART s'arrête. [B] MC68901 § 2.2.3 p. 2-8, MK68901 p. 13,
  MC68HC901 § 3.3 p. 3-3. Hatari `mfp.c:538-546 @ f0736b24` fait l'inverse sur les deux points.
  NeoST : `Mfp::reset` (`Mfp.cpp`).
- **Modes pulse des timers A/B** · voulu [B] · basse · 2026-11-03 — NeoST suit MC68901
  § 5.1.2 ; Hatari les traite en mode délai (`MFP_StartTimer_AB`, `mfp.c:1358-1371
  @ f0736b24`, qui se dit lui-même incomplet).
- **GPIP bits 6 (RI) et 3 (GPU_DONE) au repos** · voulu [A]/[B] · basse · 2026-10-20 —
  `$FFFA01` au repos (moniteur couleur, CTS/DCD actives) vaut **$F9** sur ST sans blitter et
  **$F1** avec blitter (Mega ST, STE, Mega STE) ; Hatari rend **$B1**. `Mfp::gpipInput`
  (`Mfp.cpp`) : bit 6 = 1 tant que RI n'est pas assertée (`riLine_` faux au repos),
  bit 3 = 1 sans blitter (`hasBlitter_`, posé par `Machine` via `machineHasBlitter`), 0 au
  repos avec blitter et 1 pendant un blit ; les deux bits suivent leur ligne (détecteur de
  front de `Mfp::gpipSetLine` intact). Sources : *STe Field Service Manual* (C302481-001,
  § 2.12.5 — CTS/DCD/RI entrent par un récepteur 1489, U207) ; fiche TI MC1489 (SLLS095D —
  entrée ouverte, sortie haute) ; MAME `rs232.cpp` (RI = 1 sans appareil) ; lecture sur STFM
  réel `$E9` (exxosforum t=3992 p. 49, 2022 — bits 6 et 3 à 1, CTS/DCD à 0 cohérents) ;
  agranlund/STBlitter_RevA (pull-up R4 de l'INT blitter). Le 0 d'Hatari est un artefact :
  `MFP_Reset` pose GPIP = 0 (`mfp.c:523`) et rien ne relève le bit 6 (le bit 3 attend le
  premier `Blitter_Start`). Conséquences : un diff de trace sur `$FFFA01` contre Hatari est
  attendu (enquête Closure :
  [dossier](CLOSURE_CHANTIER.md#cycles-1-à-4-2026-08-11-et-12--pourquoi-lécran-restait-noir), journal du cycle 3 dans
  [l'archive](archive/CLOSURE_CHANTIER_2026-08.md)). Le bouton Ultimate Ripper
  (`PortDevices::pressButton`) asserte RI (bit 6 → 0), effet sur le logiciel non vérifié.
  Validé : selftest MFP ($F1/$F9), test S Field Service (ST_Diagnostic v4.4, `--machine st`,
  loopback), Mega STE suite Q 11/11. [F] bit 3 au repos AVEC blitter (0 supposé, INT = copie
  de BUSY) : non mesuré.
- **Registre VR, bits réservés** · voulu [B] · basse · 2026-10-19 — bits 2-0 lus à zéro et
  ignorés en écriture, selon Motorola MC68HC901UM § 4.1.3 et MAME `REGISTER_VR`. Base
  vectorielle et bit S inchangés ; anciennes valeurs sauvegardées masquées à la lecture (pas de
  changement de format v44). Hatari garde les bits.
- **Jitter Lethal Xcess et « PATCH TIMER D »** · assumé · basse — non portés : le premier
  est un aléa codé sur le PC du jeu (le départ sur l'horloge des timers en donne la
  physique, ci-dessus), le second un raccourci de performance inutile ici.
- **Lignes RS-232 CTS/DCD/RI levées directement** · assumé · basse — `raise()` direct,
  voulu pour la fiche de bouclage du diagnostic. NeoST : `Mfp::setRs232Cts` (`Mfp.hpp`).

### Écarts voulus — USART (`Mfp.cpp` ↔ `rs232.c`, MAME `mc68901.cpp`)

Hatari tient l'USART en puits instantané ; NeoST suit le manuel MC68901UM et MAME.

- **TX asynchrone** · voulu [B] · 2026-10-18 — TDR/TSR, Buffer Empty au chargement du TSR,
  émission et bouclage en fin de caractère. La désactivation laisse finir le TSR ; underrun et
  EOT distingués. Cadence selon UCR, phase rationnelle sauvegardée avec SERIAL_TX. Référence :
  [B] MC68901 (Motorola, janv. 1984, SHA-256 `5441a092…`) § 6.3 p. 6-6 et fig. 6-4 p. 6-7 ;
  [D] MAME `mc68901.cpp:958-1015,1387-1432 @ ce391499d37d`. Phase du premier front TC, framing synchrone et forme
  d'onde BREAK approximatifs ; le puits hôte n'a pas d'horodatage.
- **Bouclage interne** · voulu [B] · 2026-10-19 — TSR H/L = 11 relie TX à RX sans fiche
  externe ; SI/RC hôte déconnectés, même si TE = 0. SO reste observable, RE qualifie la
  réception, la prise externe ne double pas la livraison. Motorola § 2.10.1/§ 2.10.3/§ 7.3.2,
  MAME `rc_w/tc_w`. Commutation évaluée au stop abstrait du mode courant, sans phase de bit ni
  reconstruction des trames qui traversent une bascule H/L.
- **Overrun RX différé** · voulu [B] · 2026-10-19 — un octet non lu reste ; le suivant est
  perdu, mais OE et RXERR attendent la lecture d'UDR. Lire RSR avant UDR n'acquitte pas
  l'erreur en attente ; une fois OE publié, les données sont ignorées jusqu'à la lecture de
  RSR. RE = 0 et reset annulent les deux étapes, sans effacer une IRQ déjà pendante.
  MC68HC901UM § 7.2.2 p. 7-5, MAME `REGISTER_UDR` / `rx_async_frame_complete`. Remplace le
  modèle du 2026-10-18 qui signalait RXERR immédiatement. Étape en attente sauvée en v44.
- **Durée et phase RX** · voulu [B] · 2026-10-18 — format asynchrone d'UCR, retenue
  rationnelle et échéance ancrée sans dérive ; configuration en vol conservée jusqu'au
  caractère suivant ; RXFULL daté au stop même si le callback est servi en retard ; RXERR
  d'overrun daté de la lecture d'UDR qui publie OE. UCR7 choisit /1 ou /16 sans arrondi tty ni
  plancher (MC68901UM § 7.1.3) ; le rapport Timer D/UCR exact cadence TX et RX, même aux
  débits non entiers, fraction conservée aux reconfigurations ; diviseur effectif sauvegardé
  en v30. Le débit entier exposé reste informatif ; ST=00 supprime start et stops (MC68901 fig. 6-2). Hatari
  `rs232.c:329-365`.
- **RX désactivé, UDR persistant** · voulu [B] · 2026-10-18 — RE = 0 efface RSR, Buffer Full
  et overrun, sans effacer la donnée ni les IRQ pendantes ; UDR lit toujours le registre RX,
  jamais le dernier octet TX ([B] MC68901 fig. 6-3 p. 6-5, RE : « the receiver will be immediately
  disabled. All flags will be cleared » ; [D] MAME `mc68901.cpp:920-926, 539-555 @ ce391499d37d`,
  `REGISTER_RSR/UDR`). Réacquisition après RE bas puis haut
  au milieu d'un caractère approximative, faute de bits de câble.
- **Underrun mémorisé** · voulu [B] · 2026-10-18 — UE reste posé lors des écritures et
  rechargements d'UDR ; les fins de caractère suivantes ne redemandent pas TXERR ; lecture de
  TSR et TE = 0 le réarment. Délai minimal d'une horloge TX avant effacement par lecture porté
  (seuil sur la phase TX engagée). Délais de trame et d'UE sauvegardés en v36 ([B] MC68901
  fig. 6-4 p. 6-7 : UE effacé par la lecture du TSR ou l'arrêt de l'émetteur, « does not need to be cleared before
  writing to the UDR » ; [D] MAME `mc68901.cpp:1409-1417, 530-537 @ ce391499d37d`, `tx_clock` et `REGISTER_TSR`,
  où le délai d'une horloge n'est qu'un commentaire, l. 532).
- **END et auto-turnaround au repos** · voulu [B] · 2026-10-18 — TE coupé sans caractère en
  vol pose END immédiatement ; AT active RE puis se désarme ; en vol, effet à la fin du
  caractère. IRQ END sur nouveau front seulement, datée à la fin d'accès MMIO ou au stop
  théorique (MC68901UM § 7.3.2, MAME `tx_clock`).
- **Droits d'écriture de RSR** · voulu [B] · 2026-10-18 — seuls RE/SS, plus F/S en
  synchrone ; les écritures ne créent ni n'effacent les bits de statut (MC68901UM § 7.2.2,
  MAME `REGISTER_RSR`).
- **Mots courts en RX** · voulu [B] · 2026-10-18 — octet hôte aligné à droite et masqué à
  5..8 bits ; largeur mémorisée au début du caractère (état v31). Aucune erreur de parité ou
  de framing synthétisée depuis un octet hôte ([B] MC68901 § 6.1.1 p. 6-1 : « followed by zeros in the unused
  bit positions » ; [D] MAME `mc68901.cpp:1134, 1309-1320 @ ce391499d37d`, `rx_frame_start/rx_clock`).
- **BREAK selon le mode** · voulu [B] · 2026-10-19 — B n'agit qu'en asynchrone (MC68901UM
  § 7.3.2, MAME `tx_clock`) ; en mode synchrone il ne bloque ni TDR ni UE, et un
  changement d'UCR libère le TDR retenu. BREAK asynchrone cadencé par caractère (MC68HC901
  p. 7-8), TSR préservé, BE antérieur conservé ; TE coupé finit à la frontière sans stop ;
  reprise avec un stop d'une période TX (durée déduite), puis TDR ou UE. Pas de protocole
  synchrone complet, ni de phase TC initiale, ni d'onde physique.

### MFP — refermés

- **[M1] Fronts des lignes GPIP** · moyenne · `bc15a67`, 2026-07-03 — machine de fronts
  centralisée, AER/DDR respectés, l'écriture d'AER re-déclenche les fronts : `Mfp::gpipSetLine`
  (`Mfp.hpp`), `Mfp::gpipUpdateInterrupt` (`Mfp.cpp`) ≙ `MFP_GPIP_Set_Line_Input` /
  `_Update_Interrupt` (`mfp.c:1143-1219`, AER `mfp.c:2787-2790`). Tous les appelants y passent
  (IKBD et MIDI en OU câblé ≙ `MFP_Main_Compute_GPIP_LINE_ACIA`, FDC par `Mfp::setFdcLine`, blitter ;
  depuis le 2026-10-19, GPIP0 BUSY par `Mfp::setBusyLine`, XSINT soumis à DDR7, et GPIP7 composé, XSINT et
  bouton Multiface, dont le front est détecté après le calcul complet du niveau : plus d'IRQ parasite sous un
  bouton tenu). Câblage : [GPIP](IMPLEMENTED.md#gpip).
- **[MC] Conversion MFP→CPU sans reste accumulé** · moyenne-basse · 2026-08-14 — échéances
  absolues en 1/256 de cycle CPU (`Mfp::timerPeriodSubCycles`, `Mfp.cpp` ;
  `timerDueSub_`), même `CYCINT_SHIFT = 8` qu'Hatari (`cycInt.c:26-45`) ; plafond appliqué à
  la seule frontière du Scheduler, fraction gardée pour le rechargement suivant ; Timer C
  200 Hz = 40 106,238 cycles sans dérive ; phase en save-state v11.
- **Timer B en comptage d'événements** · basse · `bc15a67` — garde `tbCounter_ == 0`
  supprimée, bouclage 0 → 255, antidatage `firingDue()` : `Mfp::hblankAt` (`Mfp.cpp`) ≙
  `MFP_TimerB_EventCount` (`mfp.c:1297-1320`).
- **`MFP_UpdateTimers` avant tout accès registre** · moyenne · 2026-09-02 — `Mfp::updateTimers`
  (`Mfp.cpp`) → `Scheduler::runMfpTimersTo` en tête de `Mfp::read8` / `Mfp::write8` ;
  verrou `NEOST_MFP_UPDTIMERS` (défaut ON). Cas nommé par Hatari (`mfp.c:135`, Super Hang-On).
  Le dispatch est ciblé sur les sources `TIMER_*` : un `syncTo` nu réactiverait le modèle
  sync-driven réfuté (deadlock Enchanted Land).
- **Compteur vivant lu sur l'échéance arrondie** · moyenne · 2026-09-02 — `Mfp::readTimerData`
  (`Mfp.cpp`) part de l'échéance sous-cyclique `timerDueSub_`, et non du plafond entier vu par le
  Scheduler (TADR un cran trop haut sur 6 lignes sur 100 de `mfp_poll`, 80 px) ;
  `Mfp::storeStoppedCounter` de même. `mfp_poll` est redevenu `snapshot` le 2026-11-10 (départ
  sur l'horloge des timers, ci-dessus).
- **Élection chronologique par lot** · basse · 2026-09-02, lot inter-callbacks fermé le
  2026-09-03 (A42) — `Mfp::raiseAt` (`Mfp.cpp`) arme `irqUpdateNeeded_` ;
  `Mfp::flushIrqUpdate` élit au calcul d'IPL et en fin de `Mfp::updateTimers` (≙ `mfp.c:689`,
  `mfp.c:1084-1087`) ; verrous `NEOST_MFP_BATCH`, `NEOST_IPL_BATCH`. Depuis le 2026-11-10 le lot
  ne sert plus qu'à dater le front (élection par priorité fixe, ci-dessus).
- **Cycles d'écriture dans `MFP_IRQ_Time`** · basse · 2026-09-02 — une IRQ née d'une écriture
  registre est datée à la fin de l'accès (+2, `Mfp::writeEventTime`, `Mfp.cpp`), comme
  `Cycles_GetInternalCycleOnWriteAccess` (`mfp.c:113`, « properly fix Super Hang On »). Aucun
  effet pixel démontré à la valeur juste (`+0` et `+2` identiques sur Super Hang-On) ; le
  chemin pilote l'émulation (`NEOST_MFP_WRITE_END=40` déplace 24 773 px).
- **Délai de 4 cycles sur la montée d'IRQ** · déjà porté — `kIrqDelayToCpu`, source
  `Scheduler::MFP_IRQ` armée à `irqTime_ + 4`, cas « délai déjà écoulé » (≙ `MFP_ProcessIRQ`,
  `mfp.c:107`).
- **Bit pending posé deux fois avant l'IACK** · correct par construction — HBL/VBL sont des
  booléens (`hblPending`/`vblPending`, `Cpu68k.cpp`) lus comme un niveau ; Hatari y
  arrive par un code dédié (`video.c:320`).
- **Repositionnement du Timer B à l'écriture d'AER bit 3 en cours de ligne** · 2026-10-19 —
  fronts déjà échus servis avant la mutation, puis recalage sur le prochain front strictement
  futur de la ligne courante, sinon de la suivante (`Machine::retargetTimerB` ≙
  `Video_AddInterruptTimerB`). Banc synthétique 50/60/mono ; ne vaut pas validation de Seven
  Gates of Jambala.
- **Timer B événementiel lu pendant une instruction** · 2026-11-04 — les accès MFP servent le
  front DE déjà échu avant de lire le compteur (l'exclusion de `TIMER_B` dans
  `runMfpTimersTo` rendait la valeur précédente). Le flux des 25 491 instructions du délai
  vidéo initial de TOS 2.06 concorde avec Hatari (`docs/CASE_STUDIES.md`, cas TOS 2.06).
- **Bouchon RS-232 hors de l'état sauvegardé** · v51 — `Mfp::loopback_` n'est plus dans l'état :
  réglage du frontal, comme les bouchons MIDI et SCC.

### MFP — faux positifs

- **Wait-states des accès MFP** — appliqués par le `Bus` (`Bus::rdMfp`, `Bus.cpp` ;
  `Bus::wrMfp`, `Bus.cpp`, qui appellent `Cpu68k::addMfpWaitCycles`), pas par `Mfp.cpp`.

---
## 2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`

**Concordant** : cœur GLUE du STF transcrit presque ligne à ligne
(`VideoGlue::updateGlueState`, `VideoGlue.cpp` ≙ `Video_Update_Glue_State`, branche STF ;
branche STE depuis V1), constantes de wakestate (WS3 par défaut), compteur vidéo, bordures
haute, basse, gauche et droite à 50/60 Hz, Spectrum 512 (seuil 1, `kSpec512Threshold`,
`Shifter.cpp` ≙ `spec512.c:140-143`), scroll fin du STE, masquage de palette par
machine, restart du compteur vidéo (`Shifter::restartVideoCounter`, `VideoCounter.cpp`
≙ `Video_RestartVideoCounter`, événement `VC_RESTART`), filtre des écritures freq/res
redondantes (`Shifter::recordSyncWrite`, `VideoGlue.cpp` ≙ `ShifterFrame.Freq/Res`).

### Vidéo — écarts ouverts

- **STE : écriture 60 Hz aux cycles 32-36** · ouvert · moyenne · 2026-10-22 —
  `blankline_blank_ste` : 0 px à la phase 28, mais aux phases 32/36 du cycle de 5 trames
  NeoST rend une image (10 714 px, signature d'un décalage d'une ligne) qu'aucune des 61
  trames de l'oracle ne produit (`--oracle-check`). Préexistant, masqué par la phase ; l'étalon
  est recalé sur la phase 28. À analyser : branche 60 Hz `<= Preload_Start_Low_60` (36) et
  fenêtre NO_DE (36,40] de `VideoGlue.cpp` contre `video.c` et la netlist. (Le décalage de
  4 px d'une ligne `left+2` à ces phases, lui, est un écart voulu : « Lignes 60 Hz isolées »
  ci-dessous.)
- **Rendu par ligne daté à la frontière d'instruction** · ouvert · basse→moyenne · 5ᵉ passe —
  `Shifter::renderLine` (`Shifter.cpp`) part après l'instruction qui enjambe DE_end
  (376) : une écriture palette dans `[376, 376+carry)` est vue par la ligne y (Hatari : y+1).
  Intermittent par nature.
- **`lineSnap_` capturé seulement sur les trames à écritures freq/res** · ouvert · basse —
  une trame sans trick mais en course avec le faisceau est relue en fin de trame ; Hatari copie
  toujours ligne par ligne.
- **Spectrum 512 : pas d'échelonnement des écritures `move.l`/`movem`** · ouvert · basse — ni
  stagger de +4 cycles des écritures au même cycle, ni bouclage de fin de ligne
  (`Spec512_StoreCyclePalette`, `spec512.c:185-199`). 0 px revendiqué sur le diaporama
  Spectrum 512.
- **Datation des écritures couleur Spectrum 512** · ouvert · basse — offset calibré (−25,
  `kSpec512AlignCyc`) distinct de la datation freq/res (+2, `kSyncWriteOffsetCyc`) : fonctionne par
  calibration séparée, fragile. Valeurs et origine : [Spectrum 512 et palette](IMPLEMENTED.md#spectrum-512-et-palette).
- **V2, restes** · ouvert · basse — hack « TEMP » DOLB d'Hatari (`video.c:1841-1854 @ 36a8acf0`,
  reniflage de PC, non portable, média absent) ; rendu med 640 natif dans une trame mixte
  (buffer 416, réduction ×2 documentée). Les deux hacks Closure (WS2, STE) sont remplacés par
  une fenêtre de cycles le 2026-12-05 (écarts voulus, « Closure : ligne stabilisée en haute résolution seule »).
- **Shifter arrêté (res 3), incertitudes** · ouvert [F] · basse · 2026-10-20 — l'arrêt lui-même est établi sur ST :
  les deux bits à 1 ferment les trois portes de l'horloge pixel ([D-schéma] ijor, Shifter de STFM relevé sur la puce,
  Atari-Forum p333893). Restent : noir franc ou couleur 0 ; lecture OCTET de `$FF8261` (alias complet conservé) ; trick sur STE (modèle STF
  appliqué, comme Hatari) ; persistance du décalage aux trames suivantes (TODO
  `video.c:1915` ; NeoST garde la trame courante, comme Hatari). Non modélisés : pixels noirs
  pendant un arrêt bref, résolution Shifter ≠ GLUE (0/1/2) au rendu, géométrie de trame à
  res 3 via `$FF8260`, chemin `PrevSize` partiel. Aucun logiciel réel connu ne l'exerce.
- **V3, réserve** · ouvert · basse — le cas décisif (la DERNIÈRE ligne `lpf_-1` change de
  fréquence) n'est établi que par lecture des gardes, jamais mesuré ; la ligne raccourcie
  observée est la 34.
- **Haute résolution sur moniteur couleur : trame noire** · ouvert [F] · basse · 2026-11-18 —
  une trame qui démarre en résolution 2 avec un moniteur couleur est présentée NOIRE (`Shifter.cpp`,
  `finishFrame`) ; synchros, compteur vidéo et lignes restent ceux du mode mono, que le GLUE produit
  quel que soit le moniteur ([B] ST-4081 f. 10, MDE0/MDE1). Hatari rend ces lignes en basse
  résolution avec la palette (`video.c:3734 @ f0736b24`, repli qu'il juge lui-même incertain).
  Ni l'un ni l'autre n'est mesuré : tranché par le schéma des sorties RGB du Shifter ou une capture
  sur moniteur couleur. Exhibiteur : chargements de Transbeauce 2.

### Vidéo — écarts voulus (ne pas réaligner)

#### Bordures et lignes truquées (GLUE)

- **HSYNC manqué, droite ouverte** · voulu [A] rapporté · 2026-12-30 — haute résolution posée avant HSYNC, rendue pendant : DE continue sur la
  ligne suivante, noire, 460 octets en tout (ljbk, STF, et modèle GSTMCU). [D] Hatari `video.c:2667-2841 @ f0736b24`, lu, non exécuté :
  226 + 186. Bascule répétée, droite fermée : une ligne vide sur deux, et non toutes. [Relevé](ATARI_FORUM_MESURES.md#hsync-manqué).
- **Ligne de 14 octets** · voulu [A] · 2026-12-30 — gauche ouverte en haute résolution, basse rendue entre 32 et 54 (cycles de NeoST ;
  34 à 56 dans les dates du classeur, en WS3 et WS4) :
  14 octets et une ligne noire, relevés sur deux STF. [D] Hatari garde 186 octets (`video.c:2244-2438 @ f0736b24`, lu, non
  exécuté). La règle ne vaut que si la haute résolution était tenue jusque-là : une stabilisation moyenne/basse aux mêmes cycles laisse
  la gauche ouverte (Closure, No Cooper). [Relevé](ATARI_FORUM_MESURES.md#la-ligne-de-14-octets-et-le-classeur-de-2013).
- **Neuf lignes de fond au-dessus de la bordure haute ouverte** · voulu [A] · 2026-12-11 —
  Le test vertical OSSC de DHS observe neuf lignes de fond sur STfm et STE, zéro dans la
  capture Hatari de 2017. Le rendu PAL de NeoST inclut les écritures de palette du début
  de trame dans ces neuf lignes. Le banc `run_ossc_overscan.py` contrôle également le
  cadre présenté en zoom adaptatif. [Relevé et limites](HARDWARE_SOURCES.md#les-captures-ossc-des-bordures-doverscan).
- **Overscan PAL à 230 et 224 octets** · voulu [A] · 2026-12-11 — L’essai OSSC de DHS
  mesure 48/44 px pour Hatari du 2017-08-13 à 230 octets, et 40/48 px à 224 octets.
  NeoST reproduit les largeurs relevées sur STfm, wakestate par wakestate, et sur STE.
  Dans The Overscan Demos, Suretrip 49 % et shforstv, les colonnes 410–411 des bandes
  stabilisées en WS3 prennent la couleur du fond (la 409 est la dernière colonne dessinée).
  Le comparateur y exige le dernier pixel de la même ligne de l’oracle ; il compare
  les deux captures Hatari entre elles dans leur forme originale. Voir
  [les largeurs, le protocole et les limites](HARDWARE_SOURCES.md#les-captures-ossc-des-bordures-doverscan).
- **Closure : ligne stabilisée en haute résolution seule** · voulu [D-RTL]/[F] · basse · 2026-12-05 —
  `hi@0 · 50 Hz@8 · lo@16` (STE) ou `hi@4 · 50 Hz@12 · lo@20` (WS2) sur une ligne à retrait gauche :
  NeoST la reconnaît par la seule fenêtre de cycles (`VideoGlue::updateGlueRes`, `HI_STAB`) ;
  Hatari par l'opcode `$32883088` à PC−4 (`video.c:1811-1839 @ 36a8acf0`), rustine non portée.
  Recopie STF identique à Hatari (stab moyen ; `closure_ws2` à 0 px). Recopie STE : Hatari écrit
  `VideoOffset = -6` et un scroll de −10 (`STF_PixelScroll -= 10`, `video.c:3986-3992 @ 36a8acf0`, « should be measured on
  real STE »), soit −4 octets de source et un décalage de −6 dans le repère de NeoST, qui prend
  −4 octets et −7 : valeur du banc au pixel fx68k + GSTMCU + Shifter corrigé de son avance de 2 à 4
  cycles (mesurée sur la ligne plein écran classique). `closure_ste` égale Hatari à 1 px près.
  Dans le repère d'Hatari, NeoST a donc la même source (`medSrcBytes = VideoOffset + 2`, `shEff = 4 + scroll`,
  `Shifter::renderGlueFrame`) et un décalage de −7 contre −6.
  [F] tant qu'aucune capture d'un vrai STE ne tranche (écrit le 2026-12-05, avec l'enquête du
  [Cycle 8](CLOSURE_CHANTIER.md#cycle-8-2026-12-05--ste-mega-ste-et-ws2--la-ligne-stabilisée-en-haute-résolution-seule)).
  Mesuré depuis, le 2026-12-12, sur la capture d'un vrai STE (VideoDB de DHS n° 799, « Capture source : Atari STe
  composite video », YouTube `w1h-LmqgGZU`, 1080p à 50 images/s) : écart de 0,15 à 0,2 px avec −7, 0,8 px avec la
  géométrie d'Hatari. Grade A rapporté ; le grade de cette entrée n'a pas été révisé depuis, à arbitrer.
  [F] Pixel absolu par rapport à la synchro : le composite ne le donne pas.
  [Cycle 9](CLOSURE_CHANTIER.md#cycle-9-2026-12-12--mesure-sur-la-capture-dun-vrai-ste).
- **Résidu STOP_MIDDLE de trois pixels** · voulu [D-RTL] · basse · 2026-10-19, tranché le 2026-11-12 — le
  bord de fin de NeoST concorde au modèle GSTMCU au pixel (`run_stcpu_raster`, cas `hi_96_460`) ; les captures ST/STE
  de `blankline_stop_*` diffèrent d'Hatari de trois pixels au dernier groupe de plans, premier
  écart `(156,65)` du buffer 416×276 ; chacune des 61 captures Hatari 350-410 est identique.
  `Video_CopyScreenLineColor` (`video.c @ f0736b24`) recopie 54 octets puis efface la suite du
  buffer planaire, laissant décoder un dernier groupe partiel ; NeoST limite les pixels par la
  fin DE à 164 cycles (normalisée). Les autres lignes et l'adresse accumulée concordent.
  En cours de ligne (2026-11-12), `tools/run_stcpu_raster.py` rejoue des cas fixes sur fx68k + GSTMCU, verdicts dans
  `tests/reference/stcpu_raster_cases.json` : les impulsions haute résolution de `blankline_stop_ste` (108 → 204,
  STOP_MIDDLE) et de `blankline_node_late_ste` (56 → 104), aux mêmes cycles, sortent identiques au pixel, sauf 3 px à
  la colonne de l'écriture, où le Shifter du modèle sort du monochrome le temps de la bascule. Le bord de fin de
  STOP_MIDDLE concorde au modèle, pas aux trois pixels de plus d'Hatari. Ces deux étalons sont montés en `rtl`
  (`tools/etalons.json`, « MONTÉ EN RTL le 2026-11-12 » ; [CHANGELOG de la 0.6](archive/CHANGELOG_0.6.md)), leur
  référence reste la capture NeoST ; `blankline_stop_st` reste en `snapshot`. Aucun n'est une référence Hatari
  tolérée ; la capture Hatari est
  conservée (`tests/reference/blankline_stop_oracle.png`, ST et STE identiques à l'octet).
  Reproduction : `python3 tools/make_blankline_test.py /tmp/blankline_stop.st`, puis
  `bash tools/hatari_oracle.sh roms/etos192fr.img /tmp/blankline_stop.st 435 380
  /tmp/blankline_stop.png st fastfdc 0`. Ni [Paulo Simoes](https://alive.atari.org/alive11/oscan2b.php)
  (groupes de quatre plans, modèle simplifié) ni les [notes Tattersall/Troed](https://github.com/tattlemuss/atari_st_wiki/wiki/StevesVideoNotes)
  ne tranchent ces trois pixels : une mesure du bord sur Atari est requise.
- **GLUE du STE, trois seuils** · voulu [D-RTL] · basse · 2026-11-04 — `Line_Set_Pal` à 58,
  haute résolution à 4 sans retrait gauche, haute résolution dans (40, 48] retirée à 56 sans
  `NO_DE`. [D] gstmcu @ `4a6db7cc`, bloc « fort », `tools/run_glue_sweep.py` : 1654
  impulsions sur 1664 en accord. Hatari `video.c @ f0736b24` garde 56, ≤ 4 et `NO_DE`.
  → `docs/GLUE_SWEEP.md`.
- **STE : impulsion hi-res tardive (40,56] = « no DE » + ligne 224** · voulu [D-netlist] ·
  basse · 2026-10-22 — Hatari (`video.c:2503`) borne la détection no-DE à
  `Preload_Start_Low_50` = 40 sur STE et rend STOP_MIDDLE + ligne 512 entre 40 et 56 ; la
  netlist SYNC.PIN (4081P26 SYM 18-31 : longueur de ligne = f(MDE1) au rechargement du
  compteur HSC, bord au cycle ~56 ; 4081P29 SYM 38-40 : HDE jamais posé si MDE1 = 1 à ~44 puis
  MDE1B = 0 à ~56) donne no DE + 224 jusqu'à 56, comme le STF. `VideoGlue.cpp`, branche 71 Hz :
  `<= HDE_On_Low_50`. Étalon `blankline_node_late_ste` en snapshot. Réserves : cycle 56 à ±4 ;
  fenêtre (40,44] (DE précoce prédit à ~48) non portée ; aucune mesure STE.
- **Prise des HBL et VBL sur STE** · voulu [D-RTL] · basse · 2026-11-04 — broche levée au
  cycle exact et vue par `POLL_IPL`, au lieu du commit au dispatch (`intlev_load →
  ipl_fetch_now`). [D] fx68k @ `0602ee46` + gstmcu @ `4a6db7cc`, `tools/run_stcpu_bench.py` :
  MULU 256/256 contre 63/256, boucle courte 256/256 contre 216/256. Sonde `timer_b_event` à
  14 cycles de première IRQ, consigné. ST inchangé, faute de modèle.
- **Couleur des lignes masquées** · voulu · 2026-12-26 — BLANK et VBLANK sortent NOIRS chez NeoST ([B] schémas
  C070231 f. 2, C070787 f. 3, C300780-001 f. 4 ; STe Field Service Manual p. 10), couleur 0 chez Hatari, qui note
  lui-même « really display a black line » à faire. NO_DE et STOP_MIDDLE gardent la palette 0 ([F]).
  ⚠ La page OSSC de DHS suppose du fond sur les lignes 308 et 309 :
  [le litige](HARDWARE_SOURCES.md#les-captures-ossc-des-bordures-doverscan).

#### Shifter et pixels

- **Trames truquées du ST : état du Shifter** · voulu · 2026-12-13 — même modèle que sur STE (item suivant), avec
  deux phases possibles du diviseur du Shifter à la mise sous tension (`NEOST_SHIFTER_STATE=1|2`, défaut 2). Hatari ne
  connaît que l'état de réveil. [A] rapporté : vidéo d'un
  vrai ST et deux autres témoins ([État du Shifter du STF à la mise sous tension](HARDWARE_SOURCES.md#état-du-shifter-du-stf-à-la-mise-sous-tension)). Étalons `omega_ws2` et `omega_ws2_filmed`.
- **Pixels des trames truquées du STE** · voulu · 2026-12-12 — `src/core/ShifterMixed.cpp` suit le Shifter période par
  période (transcription de `gstshifter.v` et `shifter_video.v` @ 4a6db7cc, logique relevée sur la puce décapsulée), là
  où Hatari recopie des octets avec un décalage par type de ligne (`video.c:3850-4423 @ 36a8acf0`). Basse et moyenne
  résolution sur une même ligne, plans après une ligne sans stabilisateur, état gardé d'une trame à l'autre, bord
  gauche avec scroll fin. [A] rapporté : VibeCoding contre la capture OSSC de son auteur ; [D-RTL]
  `tools/run_stcpu_lines.py`, 32 cas, trame entière identique. Hatari annonce VibeCoding, Double Rez Trouble et Snork mal
  rendus (doc/compatibility.html). `NEOST_SHIFTER_MODEL=0` rend l'ancienne recopie.
- **Hardscroll 4 px LO/MED/LO de Paulo Simoes** · voulu [D-RTL] · basse · 2026-11-12 — porté selon le
  modèle du Shifter (`shifter_video.v @ 4a6db7cc`) ; la loi (phase −D px modulo 16, plans tournés, compteur
  vidéo intact, jusqu'à la fin de la trame) est dans [Bordures et GLUE](IMPLEMENTED.md#bordures-et-glue).
  Hatari (`video.c:1772-1803 @ f0736b24`) rend +13/+9/+5/+1 px, recule `pVideoRaster` et décale toute
  la ligne de bascule ; le modèle et le seul témoin tiers (ljbk, atari-forum t=24855 : 0/4/8/12 px ;
  [relevés sur deux STF](HARDWARE_SOURCES.md#le-hardscroll-de-4-px-de-paulo-simoes-relevé-sur-deux-stf))
  le contredisent. Aucun titre de la collection. Garde : étalon `rtl_lomedlo`, cas fixes de
  `tests/reference/stcpu_raster_cases.json`.
- **Écritures palette du blitter sur la 1ʳᵉ ligne d'un blit HOG lancé après un MULU** · voulu [A] ·
  basse · 2026-12-10 — `BLT_STE2` de Cyprian, rangée 5 : le blit part hors de la grille de 4 cycles,
  après un MULU de 62 cycles. NeoST montre ses écritures dès cette ligne (y=73, x≥265) ; Hatari
  `36a8acf0` y laisse le bleu posé par le CPU jusqu'à la fin de la ligne (139 px), puis rend les
  lignes suivantes du même blit comme NeoST. [A] photo du STE réel de Cyprian
  (`BLT_STE2_HW.JPG` de `BLIT_TST.zip`, sha256 `d3f631d0…`) : à droite de la ligne, l'écart
  bleu−rouge vaut 33, comme le motif de la rangée 4 (30), contre 100 sur le tracé bleu à gauche.
  La cause côté Hatari n'est pas cherchée. Garde : `tools/run_cyprian_blitter.py`
  (`docs/CASE_STUDIES.md` « Tests BLiTTER de Cyprian »).
- **Shifter arrêté (res 3)** · assumé, ligne noire en extension · basse · 2026-10-20 —
  `Shifter::writeShifterRes` (`VideoGlue.cpp`) ≙ `Video_WriteToShifterRes`, `video.c:1888-2006` : un
  `move.b` vers `$FF8261` change la résolution du Shifter seul (`ioMemTabST.c:71`,
  `ioMemTabSTE.c:120`) ; un `move.w` vers `$FF8260` donne l'octet haut aux deux ; res 3 posée au
  cycle-ligne ≥ 64, retour ≥ 72 et ≤ 32 cycles après → lignes suivantes décalées de 0/4/8/12 px,
  compteur −0/−2/−4/−6 octets (`vc_.stopInc`). Deux écarts :
  - **Arrêt et retour sur la MÊME ligne** · assumé — Hatari ne compare que des
    cycles-ligne (`ResPosStop_Shifter.LineCycles`) : un arrêt posé ligne N et levé ligne N+1
    passe son « ≤ 32 » ; sur une durée négative il réécrit `DisplayPixelShift = 0` aux lignes
    suivantes, sur une durée positive qui chevauche le HBL il arme un décalage. NeoST n'arme rien
    dans les deux cas (avant le correctif, la normalisation modulo 16 donnait −4/−8/−12 px et
    −2/−4/−6 octets par ligne). Le trick Troed/Sync décrit un arrêt de 8 à 32 cycles ([D] `video.c:1907-1920 @ f0736b24` :
    « at least 8 cycles », « max 32 cycles ») ; un arrêt plus long n'est pas documenté.
  - **Ligne noire** · extension — une ligne est noircie
    (aire active seulement) si un intervalle res 3, en cours ou le dernier terminé, couvre toute
    sa fenêtre DE (`Shifter::lineStoppedOver`, `VideoGlue.cpp`). Hatari n'affiche pas de
    noir. Un arrêt partiel (8 à 32 cycles) ne noircit rien, comme Hatari (TODO `video.c:1914`).
  Ce qui n'est pas mesuré (noir franc ou couleur 0, entre autres) : « Shifter arrêté (res 3),
  incertitudes », écarts ouverts.
- **Polarité monochrome** · voulu · 2026-12-26 — bit 0 du registre 0 seul ([B] Engineering Hardware
  Specification 1986, p. PDF 10 et 29) ; Hatari teste `& 0x777`. Écart visible sur une valeur comme `$770`.

#### Registres du STE (scroll, compteur, RESET)

- **Compteur vidéo du STE, bordure gauche ouverte** · voulu [D-RTL] · moyenne · 2026-12-12 — le retrait long ouvre
  le DE au cycle 4 (0 avec préchargement) et le retrait court 40 cycles plus tôt qu'une ligne ordinaire
  (`VideoCounter::read`). Hatari part du cycle 0 et retire 2 octets (`video.c:1566-1569 @ 36a8acf0`) : 2 octets de
  moins une fois le DE fermé. Avec scroll fin ou mode 336 px, le retrait long précharge 2 octets (`Shifter::prefetchBytes`) ;
  Hatari le fait sur la ligne de 230 octets avec scroll fin seulement. Banc `tools/run_stcpu_counter.py`.
- **Compteur vidéo du STE écrit pendant l'affichage** · voulu · 2026-12-12 — l'écriture agit aussitôt : les mots
  restants de la ligne viennent de la nouvelle adresse, puis LINEWID s'ajoute ; la relecture rend la nouvelle valeur
  (`Shifter::writeVideoCounterByte`). Hatari (`video.c:5177 @ 36a8acf0`) garde l'adresse absolue dès la fin nominale du DE.
  [B] *STE Developer Addendum*, 25 mai 1989, « Video Modifications » ; [D-RTL] `tools/run_stcpu_counter_write.py`,
  36 cas identiques au pixel. Kryos retrouve son défileur et POV 136 reconnaît le STE, que Hatari donne en défaut.
- **Quirks E605/Tekila sur `$FF8205/07/09` pendant DE** · voulu · 2026-12-12 — Hatari reconnaît les opcodes
  (`video.c:5321-5343 @ 36a8acf0`, FIXME). NeoST date le mot préchargé et le retour en basse résolution
  (`Shifter::renderGlueFrame`) : les deux écrans s'affichent sans rustine ([inventaire](RUSTINES.md)). Sur Big Wobble,
  même ligne, Hatari affiche d'autres plans. [D-RTL] `tools/run_stcpu_shifter.py` ; [A] rapporté pour Tekila.
- **`$FF8264/65` écrit en plein DE (STE)** · voulu [D-RTL] · basse · 2026-11-12 — NeoST décale aussitôt
  le reste de la ligne, comme le modèle (banc `--kind scroll` 60/64) ; Hatari attend la ligne
  suivante (`video.c:5876 @ f0736b24`). `$FF8207` reste à la ligne suivante (TODO).
- **NOSCROLL du STE, sans fenêtre de temps** · voulu [B] · basse · 2026-11-12 —
  `$FF8264/65` sont deux registres dans deux puces : le décalage (Shifter) suit toute
  écriture ; NOSCROLL (GST MCU, prefetch) ne suit que les accès qui activent LDS (`$FF8265` en
  octet, `$FF8264` en mot) et vaut « octet bas nul ». [B] ST-4081 feuille 3 (P3051 :
  SCRLSEL = `$FF8264-5` ET ILDS) et feuille 10 (latch PA017) ; [D] `gstmcu.v:233,340
  @ 4a6db7cc`. Hatari (`Video_HorScroll_Write`, `video.c:5876 @ f0736b24`) ne pose le latch
  336 px que si `$8264=0` suit `$8265>0` de 40 cycles au plus dans la même VBL, et rend un octet
  `$8264>0` toujours sans prefetch. Banc fx68k + GSTMCU, écart de 48 et 100 cycles : 62 913 px
  faux avant, une ligne après. A/B de 11 titres STE (Obsession v1.0 et v1.1, Pacemaker et
  Pacemaker 1 Mo, Just Musix 2, More or Less Zero, Cernit Trandafir, Double Rez Trouble, E605,
  Stardust, Eliminator ; 452 captures sur 12 000 trames) : 0 image changée ; Obsession et
  Pacemaker écrivent `move.w #1,$FF8264` puis `clr.b $FF8264` 16 à 20 cycles plus tard.
  `scroll_336_late` passe à `rtl`. Depuis le 2026-12-30, relire `$FF8265` recharge aussi NOSCROLL avec la valeur lue
  ([B] mêmes feuilles : le verrou ne regarde pas R/W) ; Steem et le RTL font de même, pas Hatari.
- **Instruction RESET sur STE** · voulu [B] · basse · 2026-11-12 — RESB efface aussi
  `$FF820F`, la base vidéo, et remet NOSCROLL à 1. [B] ST-4081 feuilles 10 et 12 (PA016/PA017,
  PC075…, PC085…, PC094…, PC102…) ; [D] `gstmcu.v:340,401-405 @ 4a6db7cc`. Hatari
  (`customreset`, `cpu/hatari-glue.c:54 @ f0736b24`) ne touche qu'à `$FF820A/60`. TOS 1.62 et
  2.06 ne réécrivent ni `$FF820F` ni `$FF8264/65` à l'amorçage : sans ce reset, une largeur de
  ligne laissée par un programme survivait au RESET. Le son DMA est coupé (§ 5, 2026-12-05).
  Décalage du Shifter gardé ([F]).
- **Relecture de `$FF820A` sur STE, bit 0** · voulu [B] · basse — la synchro externe est
  mémorisée et relue, comme chez Hatari. [B] ST-4081 feuille 10 : bascule EXTS (PA034) relue
  sur ID8 par PA037. `gstmcu.v:375-380 @ 4a6db7cc` relit `{pal, 0}` : MiSTery omet la synchro
  externe, ne pas s'aligner sur le RTL.

#### Hatari en défaut (A40, A41, VBL)

- **Lignes 60 Hz isolées `left+2 / right-2` (A40)** · voulu (défaut d'Hatari) · basse ·
  2026-08-30, revu le 2026-10-22 — même état GLUE des deux côtés (trace Hatari
  `video_border_h` : `detect left+2 / right-2 60Hz 53<->373` ; `H_DE 53<->377 border=2`, DE
  52→376), mais `Video_CopyScreenLineColor` (`video.c:4041-4056`) recopie 160 octets à un
  offset fixe et range les 2 octets left+2 dans le plan 3 du groupe x = 32-47 : le groupe à
  cheval sort avec des plans mixtes. NeoST émet depuis DE = 52, plans alignés, décalés de
  4 px — compteur de pixels du Shifter réarmé au premier LOAD après DE (decap Cwik,
  `shifter_video.v` ; [D] MiSTery `gstmcu/hdl/shifter_video.v:76-79, 96-106 @ a00deb5b` : `load_d1` retombe hors DE et
  remonte au front de LOAD, `pixCntr` tenu à 4 jusque-là ; le fichier ne nomme pas le decap), principe qu'Hatari applique lui-même à LEFT_OFF
  (`DisplayPixelShift = -4`, `video.c:2277` et `:2475` @ 36a8acf0). Sur `overscan_top`, c'est tout l'écart : **144 px**
  (4 lignes × 32 px + 1 ligne × 16 px ; chez Hatari, 16 px de `$333` en x = 32..47 et 16 px de
  `$555` en x = 352..367), stable sur les 61 trames du balayage, limité aux 5 premières lignes
  (celles qu'ouvre le retrait de bordure haute, lui conforme), indépendant de la ROM et du numéro
  de trame. Contre-épreuve : `scroll_8264` et `scroll_8265`, mêmes conditions, à 0 px.
  Conséquences : `overscan_top` reste `snapshot` **définitivement** ;
  `blankline_blank_st` en snapshot à la phase 32 (bit-identique à la phase 28), remonté en
  `hatari` le 2026-11-10 (le programme se verrouille sur le compteur vidéo et écrit au
  cycle 28) ; `blankline_blank_ste` (STE, phases 32/36 : 204 px sur la ligne buffer 65)
  capture la phase 40. Mesure pixel par pixel : « A40 est FERMÉ » (2026-08-30),
  [CHANGELOG de la 0.6](archive/CHANGELOG_0.6.md).
- **Première ligne quand la bordure haute est retirée (A41)** · voulu (défaut d'Hatari) ·
  basse · 2026-09-01 — Hatari amorce sa palette avec des écritures pas encore faites :
  `Spec512_StartFrame` (`spec512.c:233`) fait `nScanLine += OVERSCAN_TOP` sous
  `V_OVERSCAN_NO_TOP`, les `CyclePalettes` des scanlines 0 à 28 ne sont jamais rejouées, et
  l'amorce vient de `pHBLPalettes[]`, que le `pHBLPalettes -= OVERSCAN_TOP` de `video.c:3429`
  (« FIXME useless ? ») a garni d'écritures postérieures. Mesuré sur Closure : l'amorce est le bloc
  que la démo écrit aux cycles 438-508 de la ligne 34, 380 cycles après les pixels qu'il colore.
  NeoST applique les écritures à leur cycle. `closure` reste `snapshot`
  **définitivement** (27 px irréductibles, minimum sur 70 trames voisines : 27 ou 43). Mesure :
  « A41 — les 27 px de Closure sont à Hatari » (2026-09-01), [CHANGELOG de la 0.6](archive/CHANGELOG_0.6.md).
- **Origine de la VBL du témoin Hatari** · voulu (ne pas porter) · basse · 2026-11-04 —
  `video.c:4984-4993 @ f0736b24` soustrait un dépassement mesuré sur l'horloge immédiate à
  l'horloge globale sans les cycles internes du CPU : les traces TOS 2.06 montrent des périodes
  PAL raccourcies de 12 cycles sans changement de mode. Une contre-épreuve dans une copie
  temporaire d'Hatari restaure les origines et périodes de NeoST. À phases d'index imposées
  identiques, 60 cycles d'écart restent à AUTO ; la collision de pile TOS 2.06 n'est pas fermée
  (§ 14, `docs/CASE_STUDIES.md`).

### Vidéo — refermés

- **Dates des écritures palette du blitter** · moyenne · 2026-12-10 — milieu d'accès pour le CPU
  comme pour le blitter (`recordColorWrite`), et accès du blitter hors grille de 4 cycles daté au
  créneau suivant sans propagation (`applyShifterBusAlignment`) : cinq tests de Cyprian à 0 px
  d'Hatari, `BLT_STE2` à 139 px (écart voulu ci-dessus). [A] photos de Cyprian ;
  [D] `cycles.c:173,182 @ 36a8acf0`. Les tests :
  [Tests BLiTTER de Cyprian](TEST_SOFTWARE.md#tests-blitter-de-cyprian-2026-12-10).
- **[WS] Hybride WS1/WS3** · moyenne · 2026-07-08 — tranché WS3 complet (≙
  `VIDEO_TIMING_DEFAULT = WS3`, `video.c:624`) ; ancres de rendu, compteur et spec512 fixes 56/376
  (≙ `LINE_START/END_CYCLE_*`, `video.h:91-95`, hors table WS) ; `NEOST_WS=1..4` pour l'A/B. Détail :
  [Bordures et GLUE](IMPLEMENTED.md#bordures-et-glue), « État de réveil du STF : WS3 par défaut ».
- **[V1] Branche STE de la GLUE** · moyenne · 2026-07-08 — table STE de `glue::Timing`
  (preload MMU 0/36/40, `Line_Set_Pal` 56, HSync −52/−12, Remove 500, HBL à cpl, inc 0),
  `LEFT_OFF_2_STE` (+20 o, −8 px), ligne NO_DE freq dans (36,40], latch res sans le −1 STF
  (`video.c:2224`) ; ≙ `Video_Update_Glue_State` branche STE (`video.c:2442-2652`). Le menu
  Cuddly casse sur NeoST-STE comme sur un vrai STE (196/250 trames = oracle Hatari-STE) : un
  « menu cassé en STE » est fidèle, vérifier la machine avant de conclure. Latch 336 px
  (`bSteBorderFlag`, `steBorderFlag_`) porté le 2026-10-18 (cinq étalons `scroll_336*`).
- **[V2] Tricks par changement de résolution** · moyenne · 2026-07-08 —
  `VideoGlue::updateGlueRes` (`VideoGlue.cpp`) ≙ détections `video.c:1637-1753` de
  `Video_WriteToGlueRes` : overscan med-res, `LEFT_OFF_MED` (+26 o), variante STE
  `LEFT_OFF_2_STE_MED` (+20 o, −16 px), stab med, scrolls hardware 13/9/5/1 px, rendu
  multi-résolution par ligne (≙ `Video_StoreResolution`). No Cooper greetings 0 px. Écriture de
  `$FF8261` et Shifter arrêté (res 3) portés le 2026-10-20 : « Shifter arrêté (res 3) », écarts
  voulus. `NEOST_V2` ne gate plus que le raccourcissement HBL (opt-in). Restes : rubrique
  « ouverts ».
- **[V3] Attribution de ligne à la grille réelle** · basse · clos le 2026-09-01 —
  `NEOST_LINELEN_ATTR` (ON, `ShifterInternal.hpp`) et `NEOST_LINELEN` (ON, `Shifter.cpp`)
  ; longueur de ligne persistante (≙ `nCyclesPerLine`) ; exhibiteur `freq_switch` : 18/18
  écritures freq à la même ligne et au même cycle qu'Hatari, `=0` fait rougir l'étalon.
  Closure n'exerce pas V3 (bit-identique avec et sans, 2026-08-30). Réserve : rubrique
  « ouverts ».
- **NO_DE / BLANK / STOP_MIDDLE sans palette** · moyenne · 2026-10-19 — `Shifter::finishFrame`
  (`Shifter.cpp`) lance `Shifter::renderGlueFrame` aussi sur NO_DE/BLANK/STOP_MIDDLE, et plus
  seulement sur bordure élargie, écriture palette ou VBlank ; `glue_.bordersTrick` garde son sens
  de cadrage. ≙ `Video_CopyScreenLineColor @ f0736b24` : NO_DE
  saute la lecture et l'avance RAM, BLANK efface après lecture, STOP_MIDDLE raccourcit.
  `BORDERMASK_EMPTY_LINE` et `BORDERMASK_BLANK_LINE` ne sont plus produits à ce pin : aucun
  port de leurs branches mortes. Gardes : onze contrôles GLUE, sondes `blankline_*`
  ([Sondes `blankline_*` : lignes masquées](TEST_SOFTWARE.md#sondes-blankline_--lignes-masquées-blank--no_de--stop)).
- **NO_SYNC / SYNC_HIGH** · gardes ajoutées le 2026-10-19 — les branches correspondaient déjà
  à `Video_Update_Glue_State @ f0736b24` (impulsion hi-res avant HSYNC ou pendant, masque
  NO_DE/NO_COUNT sur la ligne suivante, extension d'une ligne de la fenêtre basse ; retour
  avant le comparateur = annulation ; NO_COUNT protège NO_DE au retour SYNC_HIGH). Générateur
  `make_blankline_test.py` (quatre séquences, ST et STE) ; 52 contrôles GLUE (masques
  live/replay, pas de tic Timer B sur la ligne vide, stride nul puis normal, extension basse,
  32 000 octets consommés). Ne démontre pas la forme d'onde HSYNC/VDE réelle.
- **Longueur de la ligne qui commence = registres LIVE** · 2026-10-22 — `Machine::onHbl`
  (`Machine.cpp`) replanifiait sur la longueur verrouillée à `beginFrame` (`cpl_`) alors
  que le Timer B suivait la GLUE réelle (Super Hang-On : HBL à 508 contre lignes de 512, −4
  cycles par ligne, première VBL 1 048 cycles trop tôt). Désormais `Shifter::liveLineLength`
  (`Shifter.hpp`) à chaque HBL (≙ `Video_StartHBL` + `Video_HBL_GetDefaultPos`,
  `video.c:3541/3134` ; mux du compteur `hsc`, `gstmcu.v:779-801`) — fréquence seule (512/508)
  ; les lignes 224 restent décidées par le verrou de trame et les Freq_match 71 Hz. Restart du
  compteur reposé sur la grille réelle quand des lignes sont raccourcies. Effet : phase E-clock
  tournée d'un cran, étalons `spec512_*`, `cuddly_demos`, `nocooper`, `dmasnd_poll`,
  `blankline_blank_st/ste` recalés sur une trame bit-identique.
- **Événement échu servi à la frontière d'instruction** · 2026-10-22 — un `MFP_IRQ` posé « à
  now » après la boucle de `runTo` laissait `Machine::runFrame` exécuter une instruction de
  plus (tic Timer B dans un `bra.s` : exception 4 cycles après Hatari). Servi désormais avant
  toute instruction (une passe, anti-livelock), comme la boucle CPU d'Hatari.
- **Fin de trame et dernière ligne** · 2026-10-22 — `Machine::syncFrameEnd_`
  (`Machine.hpp`) recalcule la fin de trame dès que la longueur de la ligne en cours est
  connue (trame de reset 60 Hz passée à 50 Hz : 4 cycles trop courte ; sonde `timer_b_event`
  Δ = 6 au lieu de 2). ≙ VBL posée depuis le dernier HBL réel (`video.c:3370`).
- **Fin de trame sur ligne raccourcie** · 2026-10-22 — `lineCarry_` cumulé sans raccourcir
  `frameEnd_` : VBL servie avec le retard du raccourcissement (224 cycles après une ligne
  « no DE » hi-res tardive). `blankline_node_late_st` : 10 714 → 0 px.
- **STE : écarts refermés par les démos DHS** · 2026-11-03 — exhibés par Double Rez Trouble et
  Sea of Colour (`doublerez_ste`, `doublerez_tall_ste`) : `pVideoRasterDelayed` manquant
  (compteur écrit en bordure droite), trame démarrée en moyenne résolution décodée entière en
  moyenne, placement des lignes `LEFT_OFF_2_STE` et `LEFT_OFF_2_STE_MED`, fenêtre verticale
  nominale au lieu de `nStartHBL`/`nEndHBL`, attente du CPU facturée aux accès du blitter.
  Hatari fait foi ici au grade D seulement : aucun relevé sur machine.
- **Datation res 3 sur la grille réelle** · 2026-10-20 — `Shifter::realLinePos`
  (`VideoGlue.cpp`) date sur `glue_.lineStart` (≙ `Video_ConvertPosition`, `video.c:1224`) ;
  l'ancienne grille nominale `fc/cpl` dérivait de 4 cycles par ligne de 508. Avec
  `NEOST_LINELEN_ATTR=0`, retour à la grille nominale.
- **`$FF8260`/`$FF8261` en lecture** · 2026-07-09 — port de `Video_Res_ReadByte`
  (`video.c:5281`) : bits 2-7 forcés à 1 sur STF/Mega ST, à 0 sur STE ; `$8261` rendait `$FF`
  (void). `Shifter::read8` (`Shifter.cpp`).
- **[B15 (6ᵉ p.)] Compteur vidéo sur 22 bits** · 2026-10-20 — `kVideoAddrMask` = $3FFFFF
  (`Shifter.hpp` ≙ `Video_GetAddrMask` / `DMA_MaskAddressHigh`) à l'avance de ligne, au
  restart, en lecture/écriture `$FF8205/07/09`, à la capture et sur chaque mot fetché ;
  glue-selftest « b15 ».
- **`$FF8264` du STE relit la valeur écrite** · `bc15a67` — ≙ `Video_HorScroll_Read_8264`
  (`ioMemTabSTE.c:122`).
- **`VoidRead_00`** · commit `88ec84a` — Hatari ne rend 0x00 que sur `$FF820B`,
  `$FF8262-63`, `$FF8266-7F` du STE (`ioMemTabSTE.c:98,121,124`) ; NeoST exactement là, 0xFF
  ailleurs.
- **Scroll fin du STE par ligne au re-rendu** · 2026-08-07 — `Shifter::renderGlueFrame`
  appliquait le scroll de fin de trame à toutes les lignes ; capture par ligne
  (`lineScrollSnap_`, même datation que `lineSnap_`), save-state v9.
- **Compteur vidéo qui reculait entre deux lectures** · 2026-08-06 — `Shifter::videoCounter`
  (`VideoCounter.cpp`) créditait `line-offset+prefetch` aux lignes NO_DE, incohérent avec
  le commit `endVideoLine`.
- **Seuil Spectrum 512 à 512 accès** · 2026-07-12 — ramené à 1 comme Hatari : plus de
  bascule de chemin de rendu d'une trame à l'autre.
- **VBlank** · 2026-10-18 — comparateurs 50/60 Hz et remise à ON au VSYNC
  (`video.c:3443-3487`) ; lignes masquées à la palette 0 (noires depuis le 2026-12-26, « Couleur des lignes masquées ») sans avancer la base vidéo ; étalons
  `vblank_on/off` (640 → 0 px). Le compteur intra-ligne garde le calcul d'adresse d'Hatari.
- **Grille des lignes au rendu** · refermé · 2026-12-13 — palette, scroll et modèle du Shifter lisent la vraie date
  de chaque ligne (`Shifter::renderLineStart`) : une ligne à 60 Hz dure 508 cycles. Même exhibiteur que « Trames truquées du ST : état du Shifter » (écarts voulus).

### Vidéo — faux positifs

- **« CyclesPerVBL ±4 »** (2026-08-25) — l'affectation pleine de `CyclesPerVBL` n'existe chez
  Hatari que dans la branche VDI (`video.c:4937-4942`) ; en mode normal la VBL vient de la
  chaîne `ShifterLines[].StartCycle` (`video.c:3354, 3370-3374`), que `lineCarry_` /
  `beginFrame_` reproduisent. Mesuré sur No Cooper : longueurs de trame {160256 : 6788,
  160252 : 10, 133604 : 3}, 160252 = 313×512−4.
- **Filtre « écriture redondante » absent** (2ᵉ passe) — présent : `Shifter::recordSyncWrite`.
- **« Bordures en basse résolution seulement »** — l'overscan med-res est porté depuis V2.
- **`CopyScreenLineMono` « sans GLUE »** (cartographie 2026-07-08) — la fonction d'Hatari n'a
  aucune gestion de tricks non plus.

---
## 3. FDC WD1772, DMA, STX, IPF — `Fdc.cpp`, `StxImage.cpp`, `WrittenTrack.cpp`, `IpfImage.cpp` ↔ `fdc.c`, `floppies/stx.c`, `msa.c`, `dim.c`, `ipf.c`

**Concordant (dans le périmètre décrit)** : machines à états type I-IV, bits de statut par
type, timings (spin-up, head-load, index), `NextSectorID`, FIFO DMA de 16 octets et stall CPU
de 32 cycles bus par flush (`Fdc::billDmaCycles`, `Fdc.cpp` ≙ `fdc.c:1340,1396`), wait
states de 4 cycles CPU à l'écriture de `$8604/$8606` et à la lecture de `$8604` hors SCREG,
aucun sur la lecture de `$8606` ni les adresses (`Fdc::registerWait`, `Fdc.cpp`, depuis le
2026-10-18), densité `$FF860E` (Mega STE seulement ; 4 cycles CPU facturés comme Hatari, à
mesurer), fuzzy bits et timings STX, persistance `.wd1772` (conteneur lisible par Hatari,
extensions NeoST qualifiées ci-dessous), sélection lecteur/face poussée à chaque écriture du
port A du PSG (`Fdc::refreshDriveSide`, `Fdc.cpp` ≙ `psg.c:419-420` → `FDC_SetDriveSide`),
FORCE INTERRUPT et IRQ forcée, reset FIFO DMA par bascule du bit 8 (statut d'erreur conservé,
octets restants annulés ; seul le reset matériel efface l'erreur, ≙ `FDC_Reset`/`FDC_ResetDMA`),
retenue des bits 7/15 de `$FF860B/0D` sur ST et Mega ST puis masque d'adresse (STE/Mega STE
sans retenue ; garde `tests/fdc_register_logic.cpp`). La conversion Mega STE 16 MHz suit
Hatari (2 cycles bus), sans mesure physique.

### FDC — écarts ouverts

- **Secteur sans données (`pData == NULL`) sans RNF** · ouvert · basse — lu 512 × `0x00` avec
  statut OK (image de bord). NeoST : `Fdc::readSectorStx` (`Fdc.cpp`,
  `sec.pData ? … : 0`).
- **Signal Disk Change → GPIP4** · ouvert · basse — non émulé (TT seulement chez Hatari) ;
  le modèle WPRT est distinct.
- **Face omise d'un fichier `.st`** · ouvert [F] · basse · 2026-11-10 — Hatari
  `fdc.c:5184-5205 @ f0736b24` synthétise des ID selon la géométrie du lecteur, puis la lecture
  de données échoue ; NeoST garde cette convention. Le fichier ne dit pas si la face d'origine
  était vierge ou formatée : tranché par un dump de cette face ou une convention de
  représentation, sans confondre ce manque avec le délai du 1772.

### FDC — écarts voulus (ne pas réaligner)

#### WD1772 : fiche et relevés sur disquettes

- **READ TRACK : premier octet de synchro** · voulu [A] · 2026-12-30 — NeoST rend `$14 $A1 $A1`, Hatari trois `$A1`
  (`fdc.c:5445`, `FDC_ReadTrack_ST` @ 36a8acf0). Sur 26 images STX prises sur de vraies disquettes, aucun premier octet ne vaut
  `$A1`. → `FIRST_SYNC_READ`, `Fdc.cpp`.
- **Synchros en nombre anormal devant un ID** · voulu [A] rapporté · 2026-12-30 — sur une piste écrite puis relue, quatre synchros cachent
  l'ID et sept le montrent (J. Louis-Guérin, « Atari Floppy Disk Copy Protection » rév. 1.4, § 4.6.5). → `WrittenTrack.cpp`.
- **[D3] Cadence disque indépendante du vol de bus CPU** · voulu [B] · 2026-11-04 — les 32
  cycles par bloc DMA sont facturés au CPU et au Scheduler, mais retirés du réarmement FDC :
  4 096 cycles pour 16 octets MFM au lieu de 4 128 (`Fdc::billDmaCycles`, `Fdc::onFdcEvent`,
  `Fdc.cpp`). [B] WD177X-00 p. 1-1, 1-5, 1-13 : flux série continu, indépendant du bus
  RAM. Hatari (`fdc.c:2332,2388 @ f0736b24`) conserve le stall après compensation du retard.
  L'attente d'index, calculée depuis l'horloge live, est réarmée depuis cette même horloge. Le
  banc vérifie séparément cadence, travail CPU et fin de commande ; les captures Hatari sont
  intactes. (Avant le 2026-11-04, « due + stall + delay » prouvait seulement l'accord avec
  Hatari.)
- **WD1772, six points de fiche** · voulu [B] · 2026-11-04 — WD177X-00 : Restore pose DR à 0
  et le sens vers la piste 0 (p. 1-7) ; Seek Error après 255 pas seulement si V = 1 (p. 1-8) ;
  STEP sortant en piste 0 : TR passe à 0 (p. 1-7) ; au repos, `$Dx` efface RNF et CRC
  (p. 1-16) ; CRC d'ID faux : bit CRC posé, RNF+CRC au final (p. 1-10, p. 1-18), et il survit
  à la lecture du statut en type I (p. 1-8). Hatari fait autrement sur tous ces points. 80
  disques joués au clavier et au joystick, images identiques avant et après.
- **WD1772, écriture** · voulu [B] · 2026-11-04 — INTRQ 24 µs après le dernier CRC d'un Write
  Sector, et `$F7` compté pour deux octets avec une seule DRQ en Write Track (WD177X-00
  p. 1-12, 1-13, 1-15). Hatari finit ~1 µs après le CRC (`fdc_write`, écart accepté de 184
  cycles dans `run_timing_oracle.py`) et compte `$F7` pour un octet.
- **ID sans champ de données** · voulu [B] · 2026-11-11 — WD177X-00 p. 1-9 (Read Sector) :
  sans marque de données dans les 43 octets qui suivent le CRC d'ID, la puce recherche l'ID à
  nouveau, RNF après cinq tours ; un doublon porteur de données est donc lu au passage. Write
  Sector ne cherche pas de marque : il écrit la sienne 22 octets après le CRC d'ID (p. 1-12).
  Hatari (`stx.c:1626-1627, 1731-1732 @ f0736b24`) rend RNF aussitôt, en lecture comme en
  écriture. NeoST relance la recherche (`Fdc::foundIdHasNoData`, `Fdc.cpp`,
  `RUN_RS_TRANSFER_START`) ; Write Sector donne au secteur un champ neuf, persisté dans le
  `.wd1772`. Même règle sur une piste `.ST` réécrite (`FloppyDisk::stOverride`). A/B du
  2026-11-11, binaire avant contre après, captures toutes les 250 trames (19 STX de
  `disks/stx`, Ivanhoe et The Union Demo en ST, TOS 1.04 UK, 4 000 trames ; Lethal Xcess en jeu
  sur 23 000 trames) : tout identique ; seul ID sans données de la collection : Lethal Xcess
  disque 1, piste 79 face 1, secteur 1, non lu par la recette — effet attendu : RNF au
  cinquième index (~1 s) au lieu d'immédiat.
- **Registre de données relu** · voulu [B] · 2026-11-11 — WD177X-00 p. 1-3 : chaque octet
  transféré passe par le DR ; relu en `$FF8604` (A1A0 = 11), il rend le dernier octet lu ou
  écrit. NeoST (comme Hatari) le laissait à la dernière valeur écrite par le CPU.
- **Piste sans ID : cinq index avant RNF** · conforme [B] · 2026-11-10 — l'organigramme
  type II de WD177X-00 p. 1-10 (SHA-256 du PDF
  `a2b267094ec9af10c0f4d68fbc5c6ea94ec873897ad9b129a2ff607ad7fe8388`) exige cinq impulsions d'index
  (la prose p. 1-9 dit « four revolutions ») ; `testFdcTrackIdLocation` formate une piste en
  `$4E` seulement et vérifie READ et WRITE SECTOR : aucune IRQ avant cinq index, RNF seul,
  aucun octet DMA (178 contrôles) ; les impulsions sont observées par le puits public
  `FdcSound::Index`, sans accès aux états privés. Le cœur satisfaisait déjà ce cas ; aucun
  timing modifié. Pas une mesure physique du lecteur ni de la phase exacte d'INTRQ.
- **READ ADDRESS : CRC d'ID après le sixième octet** · voulu [B] · 2026-10-19 — selon WD1772 et
  MAME ([B] WD177X-00, Western Digital, SHA-256 `a2b26709…`, p. 1-13, « Read Address » : six octets, CRC compris,
  « the CRC error status bit is set if there is a CRC error » ; [D] MAME `wd_fdc.cpp:1919-1923 @ ce391499d37d`) ;
  Hatari partageait l'omission. CRC de données sans effet ici.
- **WPRT après la montée en régime** · voulu [B] · 2026-10-20 — WRITE SECTOR teste la
  protection dans `RUN_WS_MOTORON`, après le spin-up (6 index si h = 0) et le délai E, avant la
  recherche d'ID, et à chaque secteur d'un multi-secteurs ; WRITE TRACK dans `RUN_WT_MOTORON`,
  avant l'attente de l'index. [B] WD177X-00 p. 1-9 (organigramme type II) et p. 1-14 (type III, WRITE TRACK) ; [D] MAME
  `wd_fdc.cpp:1005-1012, 883-890 @ ce391499d37d` (`SETTLE_DONE` → `wpt_r`). L'organigramme p. 1-9 écrit « h = 1 » sur la
  branche qui attend les six index, à l'inverse de la table des drapeaux p. 1-6 (« H = 0, Enable Spin-up Sequence »)
  que suit ce texte. Hatari faute WRITE SECTOR dès le premier événement et WRITE TRACK
  après l'index (jusqu'à un tour trop tard). Test : `tests/fdc_media_change_logic.cpp`.

#### STX et `.wd1772`

- **[D1] WRITE TRACK STX réinterprété** · assumé · moyenne — NeoST relit le flux MFM écrit et
  le rend aux lectures (`StxImage::reinterpretSaveTrack`, `StxImage.cpp` ;
  `Fdc::writeTrackStx`, `Fdc.cpp` : `$FE` → ID, `$FB/$F8` → données). Depuis le 2026-11-11 l'analyse est celle de la puce
  (`wdtrack::parse`, `src/io/WrittenTrack.cpp`) : marques derrière trois `$F5`, CRC relus,
  drapeaux Pasti posés d'après les défauts (CRC d'ID → RNF+CRC, ID sans données → RNF, CRC de
  données → CRC, `$F8` → RECORD TYPE) ; une piste formatée avec des CRC faux les garde.
  L'ancien « CRC régénéré, statut neutralisé » ne vaut plus. Hatari ne relit pas
  (`FDC_WriteTrack_STX`, `stx.c:2027-2134`, `pDataRead = NULL`, TODO « convert pDataWrite
  into pDataRead »).
  Impact : utilisable par les formateurs ordinaires ; à arbitrer pour les protections
  « formate puis relit » (Copylock).
- **[D2] READ TRACK STX rend la piste réécrite** · assumé · moyenne — après WRITE TRACK,
  `Fdc::readTrackStx` repart du flux écrit et applique les écritures de secteurs suivantes.
  [D] Hatari utilise le dump d’origine ou des écarts standard entre secteurs
  (`src/floppies/stx.c:1893-1910` @ 36a8acf0). La fidélité physique reste à mesurer.
- **Densité HD/ED du STX** · voulu (NeoST plus cohérent) · basse — `BitPosition` recadré sur
  la densité (`Fdc::densityFactor`, `Fdc.cpp`), identique en DD ; depuis le 2026-10-20 la
  durée de lecture standard d'un secteur (`ReadTime` nul) vaut 32 µs/octet ÷ `densityFactor()`
  (16 µs en HD, 8 en ED), cohérente avec `Fdc::nextSectorIDStx`. Hatari garde la constante DD :
  un secteur HD y dure deux secteurs et le suivant coûte un tour.
- **CRC de données STX réinscriptible** · voulu [B] · 2026-10-20 — un WRITE SECTOR sur un
  secteur à CRC de DONNÉES faux (statut Pasti CRC sans RNF) écrit un champ neuf au CRC juste ;
  la relecture ne signale plus de CRC. Le WD1772 ne contrôle que le CRC d'ID ([B] WD177X-00 p. 1-9 : « If the ID field CRC is correct, the data field
  is located and is either written into, or read from » ; [D] MAME `wd_fdc.cpp:1028-1043, 2290-2313 @ ce391499d37d`,
  `write_sector_continue` puis `live_run`). Hatari refuse ce cas (`stx.c:1735`, contre son propre
  commentaire « ID field CRC » ligne 1704) et annonce un succès sans rien écrire. Un CRC d'ID
  faux reste refusé. Test : `tests/stx_data_crc_write_logic.cpp`.
- **STX : piste absente formatée** · voulu [B] · 2026-11-12 — un WRITE TRACK sur une piste
  que l'image ne décrit pas (au-delà de la dernière, 80-82 compris ; face 1 d'une STX simple
  face) crée la piste (`StxImage::addTrack`, `StxImage.cpp`) puis suit D1/D2. [B] WD177X-00
  p. 1-13 : formater = placer la tête et lancer Write Track, LOST DATA ne signale qu'un
  registre non servi. Hatari rend LOST DATA et perd l'écriture (`stx.c:2036-2042 @ f0736b24`).
  Persistance par blocs `NTRK`/`NSCT` (dispositions de TRCK/SECT, hors compteurs d'en-tête),
  parce qu'Hatari rejette le `.wd1772` entier quand un TRCK ou un SECT ne trouve pas sa piste
  (`stx.c:677-685`, `648-657`) et saute les blocs inconnus (`stx.c:692-699`). Test :
  `tests/stx_absent_track_logic.cpp`.
- **`.wd1772` : secteurs d'une piste réécrite** · assumé · basse · 2026-11-12 — Hatari ne
  réinterprète pas un TRCK (« TODO : compute interpreted track », `stx.c:771 @ f0736b24`) et ne
  place un SECT que sur un secteur d'origine (`STX_FindSector_By_Position`, `stx.c:1377-1396`) :
  un SECT écrit sur une piste réécrite faisait rejeter tout le fichier. NeoST écrit ces secteurs
  en `NSCT`, qu'Hatari saute ; Hatari relit donc les secteurs d'origine de ces pistes :
  divergence de contenu assumée, plus de rejet. Test : `tests/stx_sector_dam_logic.cpp`.
  Même étiquette pour les blocs qu'un montage ne sait pas rattacher (compagnon d'un autre dump
  du même nom) : gardés et récrits, là où Hatari rejette le fichier. Test :
  `tests/media_writeback_logic.cpp`.
- **STX : WRITE SECTOR A8/A9, F8 persistant** · extension · 2026-10-19 — bit 0 choisit FB
  normal ou F8 supprimé ; statut RECTYPE et CRC du READ TRACK reconstruit cohérents. F8
  persiste dans un supplément SECT `NDAM` + marque ; un SECT ancien sans métadonnée vaut FB.
  Hatari lit les données mais ignore la métadonnée ; une réécriture par Hatari ou un ancien
  NeoST peut la perdre. WRITE TRACK conserve aussi la marque supprimée (RECTYPE à la lecture,
  READ TRACK sur le flux écrit), avec le CRC du formatage. Hatari rend le flag en READ
  SECTOR mais son READ TRACK reconstruit encore FB. ST/MSA/DIM sans DAM persistante.
- **STX : READ TRACK sur image décodée** · extension · 2026-10-19 — fusion locale des
  overlays SECT dans une copie du dump, y compris les champs coupés par l'index : parcours
  circulaire strictement inférieur à un tour, synchronisation zéro, ID aligné dans le dump,
  données non fuzzy et CRC concordants ; seuls DAM/données/CRC remplacés, longueur, timings et
  octets extérieurs conservés ; collisions, ambiguïtés, champs incomplets et traversée d'une
  fin de dump écrêtée refusés. Aucune reconstruction de secours ni mutation du dump.
- **STX : piste effacée** · extension · 2026-10-19 — un WRITE TRACK sans secteur exploitable
  remplace la vue des secteurs par une vue vide ; les anciennes données ne réapparaissent pas,
  même après remontage du `.wd1772`.

#### Images `.ST`, `.MSA`, `.DIM` et IPF

- **Marques d'une piste écrite (`.ST`)** · voulu [B] · 2026-11-11 — WD177X-00 p. 1-13 : en
  MFM, seul `$F5` écrit un A1 de synchro ; `$FE`, `$FB`, `$F8` ne sont des marques que derrière
  trois A1 (p. 1-18 ; [D] MAME `wd_fdc.cpp:1853-1880 @ ce391499d37d`) ; `$F7` écrit le CRC.
  `Fdc::parseWrittenTrack` (`Fdc.cpp`) relit la piste comme la puce : CRC d'ID faux → ID
  ignoré (RNF+CRC), CRC de données faux → S3, marque hors fenêtre → ID sans données. Seule une
  piste entièrement saine va dans le `.st`, le reste en mémoire. `Flopfmt` + `Floprd` vérifiés
  sous TOS 1.04 et EmuTOS (pistes 0-2 relues en `$E5`). Chaque `$F5` précharge `$CDB4` ; après `$F7` le CRC vaut 0 et
  l'octet suivant s'écrit tel quel ; `$FC-$FF` valent un ID, `$F8-$FB` des données ([A] rapporté, 2026-12-26 : J. Louis-Guérin,
  « Atari Floppy Disk Copy Protection » rév. 1.4, p. 10, 35 et 72, pistes relevées au KryoFlux). Dragonflight en dépend
  pour ses sauvegardes, Z-Out pour ses pistes `$FD`.
- **WRITE TRACK `.ST`, emplacement des ID** · voulu [B] · 2026-10-19, révisé le 2026-10-22 et
  le 2026-10-24 — un flux qui colle à la géométrie de l'image (C/H = tête et face, numéros
  1..spt uniques, 512 o) est écrit dans le `.st` ; un flux non représentable n'est plus rejeté
  par LOST DATA (LOST DATA = DRQ non servie, `fdc1772.v:885`) : la piste est gardée en mémoire
  (`FloppyDisk::stOverride`, volatile, hors `.st` ; portée par les seuls états avec médias) et relue selon ses ID
  (READ SECTOR/ADDRESS/TRACK, WRITE SECTOR, recherche d'ID) ; un WRITE TRACK standard la rend
  au `.st`. Depuis le 2026-12-19, si toutes les pistes et faces adoptent une nouvelle géométrie
  régulière reconnue au remontage, NeoST remplace l’image entière (par exemple de 720 à 800 Ko).
  Hatari refuse tout WRITE TRACK ST (LOST DATA, TODO). Corrige le test F de
  STE_Test v1.9 (secteurs 10-18 sur la piste 79, « Disk A: DS / Disk B: DS », Pass). Les ID
  n'actionnent ni STEP ni SIDE. Le 2026-10-24 : READ/WRITE SECTOR et READ ADDRESS servent le
  champ ID trouvé sous la tête (`Fdc::ovSecIdx_`) et non le premier du même numéro (pistes à
  ID dupliqués) ; READ ADDRESS ne compare plus l'octet de taille brut à ses bits 0-1 ; les
  positions angulaires comptent `$F7` pour deux octets (`fdc_track_id_location_logic.cpp`).
- **IPF sans libcapsimage** · assumé · 2026-10-22 — Hatari délègue l'IPF à libcapsimage
  (licence SPS non libre, chargée dynamiquement) et la lit par son moteur `_MFM`/DPLL. NeoST
  la lit par un décodeur libre, une fois au montage, et monte le résultat sur le chemin STX
  ([Disquette (FDC WD1772 + DMA)](IMPLEMENTED.md#disquette-fdc-wd1772--dma), « Images IPF »). Identique pour les protections « secteurs » (ID non standard, CRC voulus,
  chevauchements, pistes longues, densité variable, weak bits sur les données) ; divergent pour
  ce qui exige un DPLL vivant (perte de synchro aléatoire, ID instables d'un tour à l'autre).
  Non comparable à l'oracle local (bâti sans capsimage).
- **MSA/DIM en écriture directe** · assumé · 2026-08-01 — NeoST écrit à chaque secteur
  (`.ST` et `.DIM` in situ, en-tête 32 o préservé ≙ `dim.c:134-149` ; `.MSA` ré-encodé en entier
  et atomiquement, tmp + rename, `encodeMsa` ≙ `MSA_WriteDisk`/`MSA_FindRunOfBytes`
  `msa.c:275-420`) ; Hatari n'écrit qu'à l'éjection (une coupure y perd la sauvegarde).
- **`.DIM` « secteurs utilisés » de FastCopy** · porté · 2026-11-26 — reconstruit d'après la
  seconde FAT comme `dim.c:262-306 @ 36a8acf0` (`decodeDimUsed`, `Fdc.cpp`), avec deux écarts :
  la taille du fichier doit tomber juste sur le dernier cluster utilisé (détection par contenu,
  cf. `decodeDim`), et l'image est montée en lecture seule, ses secteurs n'ayant pas d'offset
  fixe. Hatari teste en `dim.c:234 @ 36a8acf0` la signature `$42 $43` au lieu de `$42 $42`
  (commit `42f3b642`, 2026-11-12) et refuse ainsi toute `.dim` : régression amont, non suivie.

#### DMA

- **Compteur de secteurs DMA appliqué à l'ACSI** · voulu [C] · 2026-10-20 — transfert borné à
  count × 512, rien à compte nul (données en attente jusqu'à un compte programmé et un retour
  en mode DMA), décompte par bloc de 512 octets (`$8606` bit 1 = 0 après un transfert complet ;
  une queue < 512 le laisse). Même puce DMA que la disquette ; le diagnostic Field Service
  vérifie ce bit. [B] *Atari ST Engineering Hardware Specification*, 7 janvier 1986, p. 28 (p. 30 du PDF, SHA-256
  `93b1670a…`) : `$FF8606` lu, bit 1 = « _Sector Count Zero Status ». [C] MegaSTE_Diagnostic v1.5 (SHA-256 `352d4b87…`),
  test « D DMA Port », `$FA39AC`-`$FA39B6` : `move.w (a0),d0` (A0 = `$FF8606`, posé en `$FA390C`), `andi.w #7,d0`,
  `cmpi.w #1,d0`, sinon « D3 DMA not responding » (chaîne `$FACC9A`). Hatari (`hdc.c`, `Acsi_DmaTransfer`) ignore le compteur. Test :
  `tests/fdc_acsi_logic.cpp`.
- **Compteur DMA en écriture** · assumé [F] — décrémenté au 33ᵉ rechargement de 16 octets
  ([D] Hatari `fdc.c:1421-1426 @ f0736b24`) quand MiSTery décompte au 32ᵉ
  (`atarist/dma.v:342-387 @ a00deb5b`) ; aucune source primaire de la puce DMA du ST.
  Commentaire à `Fdc::fifoPull` (`Fdc.cpp`).
- **DMA en écriture sur STE** · voulu · 2026-12-28 — NeoST précharge les deux banques
  de 16 octets ([A] [STE de C. Zietz](SILICIUM_MESURES.md#dma-et-acsi)). Le rechargement
  par 16 octets de `FDC_DMA_FIFO_Pull` ([D] `fdc.c:1421-1426` @ f0736b24) ne suffit pas
  pour rendre l’avance initiale du pointeur. Le front de décompte reste à mesurer.

### FDC — refermés

- **[D0] `.MSA`/`.DIM` montées en lecture seule, WPRT présenté au programme** · moyenne ·
  2026-08-01 — Hatari ne dérive WPRT que du réglage et de `stat()`, jamais du format
  (`floppy.c:205-225`, `Floppy_IsWriteProtected`) ; NeoST de même depuis : dispatch de
  `Fdc::writeBack` (`Fdc.cpp`) par format, `!raw` ne subsiste que là où l'on ne sait pas
  ré-encoder (STX, en-tête reconnu mais indécodable). Garde : `neost-headless --msa-selftest`
  (étalon `msa_selftest`, palier `fast`), 44 cas. L'ancienne mention « conformes (vérifiés
  ligne à ligne) » était fausse et avait masqué l'écart.
- **Sélection lecteur/face poussée par le PSG (`D-PSG`)** · moyenne · 2026-08-25 — chemin
  manquant : un programme qui écrivait sa commande avant de sélectionner le lecteur restait à
  `driveSel_ = -1` (Stardust STE : gel noir). Cf. « Concordant ».
- **Phase INDEX des médias** · 2026-10-18 — éjecter le lecteur actif coupe l'INDEX ; insérer un
  média moteur lancé amorce une nouvelle phase ; le lecteur non sélectionné ne change pas la
  phase active (≙ `FDC_EjectFloppy/FDC_InsertFloppy`). Les bits « ready » ne correspondent à
  aucune entrée WD1772 câblée sur le ST et ne produisent pas de transition chez Hatari.
- **Sélection live et secteurs** · 2026-10-18 — les primitives ST/MSA/DIM vérifient secteur
  non nul et ≤ secteurs/piste sur le lecteur réellement actif ; un changement de lecteur entre
  ID et données ou pendant le DMA rend RNF si le secteur manque (≙
  `Floppy_ReadSectors/Floppy_WriteSectors`). STX garde sa délégation.
- **Changements rapides de média** · 2026-10-19 — première action puis dernière action
  opposée, la répétition de la première annulant la seconde ; remplacement direct = éjection
  puis insertion, comme `Floppy_DriveTransitionSetState` (deux phases, v41) ; 18 VBL réels par
  phase (fenêtre historique de 18 durées de trame), même lors d'un changement PAL/NTSC/mono
  (compteur et fins VBL en v43). Le compteur survit au reset FDC ; aucune équivalence du reset
  global d'Hatari (`Video_Reset` remet `nVBLs` à zéro) revendiquée. Remplace l'ancien écart
  « hot-swap en 1 phase contre 2 » (`floppy.c:438-514`).
- **Secteur long et sélection STX→ST** · 2026-10-19 — un WRITE SECTOR engagé sur un ID STX de
  1 024 octets puis terminé sur un lecteur ST est limité à 512 octets (≙ `FDC_WriteSector_ST` /
  `Floppy_WriteSectors`, un secteur logique par appel).
- **INTRQ doublée** · vérifié sans défaut, 2026-07-09 — le `raise(SRC_FDC)` doublé a disparu
  à la refonte M1 ; chemin unique `Fdc::fdcSetIrq` (gardé par front) → `Fdc::setIntrqLine` →
  `Mfp::setFdcLine` → `Mfp::gpipSetLine` (`if (line == active) return` + front AER) ; une INTRQ
  maintenue ne régénère aucune IRQ, aucun chemin ne contourne `gpipSetLine`.
- **Bornes du parseur STX** · vérifié sans lecture hors bornes, 2026-08-06 —
  `StxImage::parse` (`StxImage.cpp`) rejette une image tronquée qu'Hatari monterait ; une
  piste simple tronquée pose `sectorsCount = 0` (le contrôle de taille `dataBytes` échoue avant
  `buildSectorsSimple`), les quatre
  consommateurs bornent sur `sectorsCountView()` (RNF après 5 tours) ; clamp de
  `TrackImageSize` (`7fe14bb`) et borne `stxNextSector_` 0..255 au save-state.
- **Reste de la 2ᵉ passe (2026-06-15)** — `dmaResetFifo` ne remettait pas
  `bufPos_`/`dmaBytesToTransfer_` : couvert par le reset FIFO du 2026-10-18 (octets restants
  annulés) ; recalcul de densité à chaque lecture du statut : coût sans effet ; absence
  d'`indexCheckUpdate` avant la commande : l'équivalent existe aux points de consommation
  (`Fdc::indexCheckUpdate` en tête de chaque événement et à la lecture de STR).

### FDC — faux positifs

- **[D4] Piste de 6 268 contre 6 250 octets** (revérifié le 2026-10-18) — le
  `FDC_TRACK_BYTES_STANDARD` actif d'Hatari vaut 6 268 (`fdc.c:~410`, la formule 6 250 y est
  commentée) : identique.
- **`FDC_UpdateAll` avant chaque accès registre** (cartographie 2026-07-08) — équivalent aux
  points de consommation ; moteur arrêté = sans effet.

---

## 4. ACSI — `Acsi.cpp`, `Fdc.cpp` ↔ `hdc.c`

**Concordant** : réception des paquets (A1/ICD/LUN) ; toutes les commandes SCSI (TEST UNIT
READY, REQUEST SENSE, READ/WRITE 6 et 10, INQUIRY, READ CAPACITY, MODE SENSE 00/04/3F, SEEK,
FORMAT, SHIP, REPORT LUNS) ; géométrie de MODE SENSE ; table de partitions DOS et Atari ;
incrément et masque de l'adresse DMA ; court-circuit FIFO.

### ACSI — écarts ouverts

- **[B7 (6ᵉ p.)] `dmaWrite_` remis à faux à chaque commande** · ouvert · basse — Hatari le
  garde jusqu'au transfert (refus d'un sens contradictoire). NeoST : `Acsi.cpp`.
- **[B8 (6ᵉ p.)] Octet ACSI sans image** · ouvert · basse — Hatari ignore l'octet
  (`$FF8604` = 0) ; NeoST pose status = 2 (la sonde du TOS est identique).

### ACSI — écarts voulus (ne pas réaligner)

- **WRITE(10) de zéro bloc** · [B] Sur un LBA valide, la cible termine avec
  GOOD sans phase de données. Le banc TT vérifie le statut par le NCR5380 et
  compare l'image après exécution. Hatari renvoie WRITEERR dans ce cas
  (`hdc.c:592–603 @ 36a8acf0`). [Manuel SCSI Seagate, rév. B, § 8.56, note 6](https://www.seagate.com/support/disc/manuals/scsi/75789509b.pdf#page=332)
- **Délai d'IRQ après le DMA** · conforme à l'oracle, non mesuré · 2026-10-18 —
  `Fdc::acsiDmaTransfer` (`Fdc.cpp`) efface la source HDC puis programme
  `Scheduler::ACSI_IRQ` après 1 000 cycles CPU (`Fdc::onAcsiIrq`, `Fdc.cpp`), comme
  `ACSI_TRANSFER_MIN_CYCLES` (`hdc.c`) : 1 000 cycles bus à 8 MHz, 500 à 16 MHz ; une bascule de
  vitesse garde les cycles CPU restants. Données et adresse DMA mises à jour immédiatement ;
  l'acquittement des octets reste immédiat. Le reset annule l'échéance, le DMA suivant la
  remplace. Délai de l'oracle, pas une mesure ni un test Idris OS : [D] `hdc.c:85,1265 @ 36a8acf0` ;
  [F] durée réelle inconnue, tranchée par une capture de l'IRQ ACSI (GPIP5) après le dernier octet DMA d'un disque réel.
- **Taille au montage** · assumé · 2026-10-19 — images de plus de UINT32_MAX secteurs
  refusées avant conversion (maximum NeoST 2 Tio − 512 o, limite des compteurs, pas du
  matériel). Slot UltraSatan conservé sans carte.
- **Borne signée grande capacité** · 2026-10-19 — compte READ/WRITE comparé aux secteurs
  restants sans conversion signée : le début d'une image de plus de 1 Tio est accessible (banc
  sparse POSIX, sauté sous Windows ou FS non sparse).
- **Destination d'un WRITE différé** · 2026-10-19 — cible et secteur figés avant l'ouverture
  du DMA, comme le FILE engagé par Hatari ; une nouvelle sélection pendant le paquet suivant ne
  redirige pas l'écriture (v45 ; v44 refusés).
- **Compteur de secteurs DMA** — § 3, « Compteur de secteurs DMA appliqué à l'ACSI ».
- **Coexistence GEMDOS / ACSI** · 2026-10-19 — dossier simple placé après le nombre de
  partitions ACSI, réévalué au montage et au reset ; lettres explicites C..Z inchangées ;
  ancien montage et handles conservés après refus d'un nouveau dossier ; table vidée au reset
  si aucune lettre libre, sans perdre la configuration ; retrait ACSI puis reset remappe le
  dossier ; l'interface n'annonce plus une collision C: systématique (masque GEMDOS réel).
  Limite commune à Hatari : comptage des racines DOS/Atari, pas d'exploration XGM.
- **GPIP5 partagée FDC/ACSI** · voulu [B] · 2026-11-26 — deux sorties câblées ensemble : la
  ligne est basse tant que l'INTRQ du WD1772 ou l'IRQ de la cible ACSI l'est (`Fdc::fdcSetIrq`,
  comme Hatari depuis `b83e3cc7`). Une IRQ ACSI ne remplace plus les sources disquette, la
  lecture du statut FDC n'efface plus la source ACSI. Écart : la lecture du statut ACSI relâche
  l'IRQ de la cible, au front de /CS ([B] Atari, notes d'application ACSI, 27 sept. 1985,
  p. 4-5, phases commande et état) ; Hatari @ 36a8acf0 ne la relâche qu'à l'octet de
  commande suivant, ce qui laisserait GPIP5 basse après chaque accès disque.
- **Queue ACSI de moins de 16 octets** · voulu · 2026-12-26 — elle reste dans la FIFO ([B] ACSI/DMA Integration
  Guide, 1991, p. 14 et 18) ; Hatari l'écrit tout de suite en RAM.

### ACSI — refermés

- **INQUIRY `buf[4]`** · moyenne · 2026-06-15 — « Additional Length » garde la valeur fixe 31
  de `inquiry_bytes[4]` (`hdc.c:218-246`) ; il était écrasé par `count()-5`.
- **Statut DMA inversé dans `writeAcsi` (H1, 6ᵉ p.)** · haute · 2026-07-12 — bit 0 de `$FF8606`
  rapportait « erreur » après chaque octet de commande accepté (`Fdc::writeAcsi`,
  `Fdc.cpp`).
- **[B6 (6ᵉ p.)] DMA ACSI hors plage** — statut READ ERROR et drapeau DMA corrigés sans
  toucher au sense disque ; la clause ROM WRITE ne s'applique pas aux configurations
  supportées (RAM ≤ 4 Mo, masque DMA $3FFFFE) ; sonde MMIO ST/STE/Mega STE, 12 contrôles
  ASan/UBSan.

### ACSI — faux positifs

—

### SCSI du TT

Sous-section du § 4 pour le TT : écarts voulus (ne pas réaligner) de `TtScsi.cpp` contre `ncr5380.c` ;
pas d'écart ouvert.

- **Résidu DMA SCSI** · voulu [B] · 2026-11-28 — les octets de fin qui ne
  complètent pas le long restent lisibles dans le registre résiduel. Le pilote
  les recopie depuis ce registre. Hatari `Ncr5380_DmaTransfer`
  (`ncr5380.c:743-757 @ 36a8acf0`) écrit directement tout en RAM et reprend
  l'alignement de l'adresse de départ pour calculer le résidu. NeoST
  `TtScsi::runDma` utilise l'adresse finale. Sources [B] *Atari TT030 Computer
  Field Service Manual*, C302483-001 rév. B, §2.2.7.1, et contrat invité dans
  Linux v6.1, `drivers/scsi/atari_scsi.c::atari_scsi_fetch_restbytes`.
  Garde fonctionnelle : `python3 tools/run_tt_scsi.py`, INQUIRY de 35 octets.
- **Interruptions NCR et DMAC au second MFP** · voulu [B] · 2026-11-28 — la
  cartouche Atari vérifie deux interruptions séparées après un DMA. Hatari
  `ncr5380.c:1178-1223 @ 36a8acf0` expose la ligne NCR mais ne lève pas celle
  du DMAC pour le compte zéro ; il le fait depuis `2e709630` et `ad468db6` (décembre 2026), d'accord avec NeoST. NeoST `TtScsi::syncIrq` pilote les deux lignes.
  Source [B] *Atari TT030 Computer Field Service Manual*, C302483-001 rév. B,
  §3 « SCSI TEST (I) ». Garde fonctionnelle : `tools/run_tt_scsi.py` vérifie
  les deux bits IPR et l'acquittement du NCR.

---

## 5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`

**Concordant** : générateurs YM (tons, bruit LFSR 17 bits, enveloppes, mixeur, masques,
latch de lecture), moteur 250 kHz, table DAC 32³, ET logique ton/bruit, demi-amplitude STE,
HPF, passe-bas C10 du STF (`YM2149::setStfLowPass`, appelé pour `!STE` ≙
`Config_IsMachineST`), rééchantillonneur 16.16, FIR anti-repliement du DMA, Microwire/LMC
(gains, panoramique), XSINT → GPIP7 + Timer A, resets froid et chaud, reset du port A.

### Son — écarts ouverts

—

### Son — écarts voulus (ne pas réaligner)

- **Attentes du YM2149 sur machine à 68000** · voulu [B] · 2026-12-26 — NeoST compte un cycle par cycle de bus
  (ST-4081 f. 8, P8015 et P8016 ; f. 3, P3018), puis l'accès RAM suivant se réaligne
  (`Cpu68k::addPsgWaitCycles`). Hatari (`psg.c:PSG_WaitState @ 36a8acf0`) compte quatre cycles par
  instruction, puis quatre tous les quatre accès d'un MOVEM. Les deux donnent les mêmes durées en RAM, sauf
  `clr.b` et `tas`, que la table d'Hatari relève elle-même à 20 et 16 cycles : NeoST les retrouve. Un code en
  ROM, sans créneau, n'attend plus qu'un cycle. TT et Falcon gardent l'ancien compte ([F]).
- **Haut-parleur interne du TT** · voulu [B] · basse · 2026-12-05 — NeoST rend le haut-parleur
  (mono, moyenne G+D) coupé quand PA6 du PSG vaut 1 ([B] schéma C301762-001 f. 3 : IOA6 →
  XSPKON ; f. 8 : U306B en inverseur → Q802 ; [C] TOS 3.06 $E000BA pose PA6 = 0,
  `AudioMix.cpp`). Hatari `psg.c:422-460 @ 36a8acf0` n'a ni haut-parleur ni coupure sur TT.
- **Fin de trame du son DMA sur STE** · voulu [B] · basse · 2026-11-12 — NeoST date XSINT et le
  Timer A au fetch du dernier mot, hors DE ([B] ST-4081 f. 20, `DmaSound::armFrameEnd`) ;
  Hatari au HBL (`dmaSnd.c:727-741 @ f0736b24`), jusqu'à 136 cycles plus tard. FIFO de quatre mots
  des deux côtés ([B] STE Developer Information Addendum, 25 mai 1989). Mega STE au HBL des deux côtés.

- **`$FF8921` relu sous le masque `0x83`** · voulu [B] · basse · 2026-11-11 — Hatari garde
  `0x8F` ; le manuel matériel du TT (Atari, « 8920 RW 0000 0000 a000 00bb ») et la
  transcription du STE Developer Addendum mettent les bits 2-6 à zéro, comme MAME et MiSTery.
  [B] *Atari TT030 Hardware Reference Manual*, « DMA SOUND SUBSYSTEM », p. 26 du PDF (SHA-256 `93c17bee…`) ; [D] MAME
  `atarist.cpp:589 @ ce391499d37d` (`data & 0x83`), MiSTery `gstshifter.v:125,159 @ a00deb5b`. La transcription de
  l'Addendum n'a pas été rouverte le 2027-01-01.
  NeoST : `DmaSound::write8` (`DmaSound.cpp`), case `0x21`. (Avant : `mode_ &= 0x8F`,
  masqué à l'écriture.)
- **`$FF8920`, octet pair relu `0x00`, écriture ignorée** · voulu [B] · basse · 2026-11-12 —
  Hatari (`ioMemTabSTE.c:162 @ f0736b24`, non intercepté) en fait un octet scratch relisible,
  que NeoST suivait depuis le 2026-10-19. [B] *Atari TT030 Hardware Reference Manual*, page
  « DMA SOUND SUBSYSTEM » (p. 26 du PDF, SHA-256 `93c17bee…`) : « 8920 RW 0000 0000 a000 00bb »,
  zéros explicites là où les registres voisins portent « ---- ---- » ; [D] MiSTery
  `gstshifter.v:96,125 @ 4a6db7c` ne pose que l'octet bas. Page du TT, bloc son DMA identique
  au STE : tranché pour le STE par une lecture de `$FF8920` sur le fer. Le champ v42 reste dans
  le flux de save-state, inerte.
- **Compteur du son DMA sur 22 bits** · voulu [D-RTL] · basse · 2026-11-11 — il boucle de
  `$3FFFFE` à `$000000` et ne lit que la RAM, [D] `sndcnt.v:8-9` et `gstmcu.v:137 @ 4a6db7cc`.
  Hatari (`dmaSnd.c:353-361 @ f0736b24`) compte sur 32 bits par `STMemory_DMA_ReadByte` : une
  fin inférieure au début y traverse ROM et cartouche.
- **Compteur du son DMA sur STE, hors DE** · voulu [B] · basse · 2026-11-04 — il avance hors
  de DE, mot par mot, pas seulement au HBL (`DmaSnd_STE_HBL_Update`). [B] ST-4081 feuille 20,
  [D] `mcucontrol.v @ 4a6db7cc`, `tools/make_stcpu_snd.py`. `dmasnd_poll` reposé.
- **Son DMA du STE d'après la netlist** · voulu [B] · basse · 2026-10-22 — `$FF8901` relu sur
  4 bits (`REGISTER.PIN`) ; fin `$FF890F-13` relue via l'étage SFT, figé à chaque début de
  trame pendant la lecture (4081P14, `DmaSound::read8`). Mega STE inchangé
  (`DmaSound::steNetlist`, posé par le Bus, `Bus.cpp`).
- **`$FF8920-3F` au créneau de la RAM, sur STE** · voulu [B] · basse · 2026-11-04 — [B]
  ST-4081 feuilles 19 et 21, CMAP par SMAPB. Hatari n'aligne que couleurs, résolution et
  `$FF8264/65`. Écart de 2 cycles au plus, seulement à une lecture ou écriture en phase 4n + 2.
- **Son DMA coupé par l'instruction RESET (STE)** · voulu [B] + déduction · basse · 2026-11-12, complété le 2026-12-05 —
  Hatari `customreset` (`cpu/hatari-glue.c:54-77` @ 36a8acf0) ne touche pas au son DMA.
  Schéma STe C300780-001 f. 1 : la broche RESET du MC68000 U100 est sur XRESET (7406 U210A à
  collecteur ouvert, R107) ; f. 4 : XRESET sur la broche RESET du GST MCU. Netlist ST-4081, relue
  en image : f. 9 plage /RESET → RESB, f. 7 NO2 P7032 + I2 P7034 (entrées RESB et ITESTB seules)
  → POR3BO, f. 1 quatre inverseurs → PORB. PORB suit donc la broche ; l'instruction RESET
  ([B] M68000UM rév. 8 § 5.5 p. 5-29, 124 périodes) efface SNDON et le contrôle (PD109, f. 13),
  SFB (le début), les deux étages de la fin (f. 14) et le compteur (f. 17) ; la lecture s'arrête : `DmaSound::resbReset`.
  `gstmcu.v:434-438` @ 4a6db7cc coupe aussi sur resb. Mega STE : même
  effet depuis le 2026-12-28, et l'instruction y remet aussi `$FF8E21` à 0 (8 MHz, cache coupé) et le SCC ([B] schéma rév. 2
  f. 1, 2 et 5, PAL SYSCTL et SCCCTL, `Bus::peripheralReset`) ; Hatari ne le fait pas.
- **Son DMA : début et fin à 0 au reset à chaud (« Brace »)** · [B] + déduction · basse ·
  2026-12-05 — Hatari `dmaSnd.c:250-256` @ 36a8acf0 le fait sans source (« ? », fix « Brace »
  de Diamond Design). Schéma STe C300780-001 f. 1 et 4 : le bouton passe par le 555 U104 et
  les 7406 sur XRESET, seule entrée de reset du GST MCU ; netlist ST-4081 f. 9, 7, 1 : PORB
  dérive de RESB. Le bouton efface donc SFB, la fin, le compteur et SNDON
  (`DmaSound::reset`). Mega STE : même broche sur le GST MCU U501
  ([B] schéma rév. 2 f. 1, 2 et 5) ; [F] sa révision, sonde `dmasnd.warm_reset_megaste`.
- **Sortie YM du STE** · [B] Atari C300780-001 rév. A, 3 octobre 1989, f. 5.
  NeoST intègre la réponse de R502 ∥ C506 sur les deux fronts (U507, τ = 10 µs).
  [D] Hatari `sound.c:468-494 @ f0736b24` laisse passer le front montant dans son filtre PWM.
- **Filtre C10 du STF** · voulu (défaut d'Hatari) · moyenne · 2026-11-04 — NeoST coupe à 7,7
  et 2,1 kHz, les valeurs du circuit que cite Hatari lui-même ([D] `sound.c:439-440 @ f0736b24` : 7693,7 et 2096,6 Hz ;
  composants du schéma : `YM2149.cpp`, `applyLpfStf250`) ;
  Hatari applique à 250 kHz des coefficients calculés pour 44,1 kHz, soit 43 et 11 kHz.
  NeoST : `YM2149::applyLpfStf250` (`YM2149.cpp`).
- **Bruit du YM à R6 = 0** · voulu (défaut d'Hatari) · basse · 2026-11-04 — NeoST rend R6 = 0
  égal à R6 = 1, comme Hatari dit l'avoir mesuré ([D] `sound.c:1046 @ f0736b24`, commentaire « As measured on a real YM2149 », sans machine
  ni protocole) ; son code tire le
  LFSR deux fois trop vite. Concordant avec le relevé de N. Pomarède sur STF (`per` = 0 ≡ 1
  pour le bruit et l'enveloppe ; [E] ici, pièce absente du dépôt et non rouverte le 2027-01-01 : gradé [A] dans `YM2149.cpp`,
  `updateFromRegs`, d'après atari-forum.com/viewtopic.php?t=31610&start=25, 9 juin 2017, lu le 2026-11-11).
- **Granularité du rechargement de la FIFO DMA** · voulu (Hatari non reproductible) · basse ·
  2026-09-02 — sur un poll serré de `$FF890B/0D`, NeoST rend le découpage par HBL idéal du
  débit : à 50 066 Hz stéréo, 100 132 o/s ÷ 15 650 lignes/s = 6,398 o/ligne, donc des sauts de
  6 avec 19,9 % de sauts de 8 (mesuré : 12 sauts de 8 pour 47 de 6, 20,3 %). Hatari jitte sur
  4/6/8/12 autour du même débit moyen, parce que sa consommation DAC passe par le
  rééchantillonnage vers le taux hôte, dont l'accumulateur court depuis le démarrage et dépend
  donc de la durée du boot, tirée au sort : deux runs Hatari identiques diffèrent de 664 à
  1 432 px (`--sound off` comme `--sound 50066`), et l'ancrage VBL n'y peut rien. Aucun oracle
  dérivable : `dmasnd_poll` en `snapshot`, premier étalon refusé à l'oracle pour
  non-reproductibilité d'Hatari. Confronté : sur la fenêtre des 100 polls, les deux avancent le
  compteur de 382 octets exactement.
- **Écritures R9/R10 au même pas 250 kHz que R8** · voulu · basse — 37,5 % des écritures d'un
  digidrum tombent dans un pas déjà occupé (R9 et R10, 8 et 28 cycles après R8) : les séparer
  synthétiserait des transitoires de 1 à 3,5 µs qui sont l'ordre d'écriture du 68000, que le
  passe-bas C10 efface ([F] déduit des coupures de 7,7 et 2,1 kHz, non mesuré ; tranché par une capture de la sortie
  audio d'un STF pendant un digidrum). Pas un reliquat.
- **Dernier échantillon DMA au repos** · assumé · basse — non tenu en continu (Hatari,
  `dmaSnd.c:557-577 @ 36a8acf0`, ajoute l'offset `FrameLeft/Right` tenu). Item du TODO « Tenue du
  dernier échantillon DMA ». À trancher avant tout diff WAV au bit près.
- **Niveau du son DMA** · voulu · 2026-12-27 — `kDmaGain = −0,087` au lieu de −0,1875, soit 6,7 dB de moins qu'Hatari face au YM
  (`dmaSnd.c:520-535` @ f0736b24, « 3/4 level »). [B] déduit : les schémas STE (f. 5), Mega STE (f. 6) et TT (f. 8) donnent
  0,29 à 0,40 du YM à trois voies ; [F] valeur exacte. `compare_sound` (NeoST contre Hatari) le montre dans `level_ratio`.

### Son — refermés

- **Fréquences du son DMA du TT** · moyenne · 2026-12-04 — un échantillon à 50 kHz sur 160 cycles
  du TT (32 215 905 / 640 = 50 337 Hz), comme Hatari `dmaSnd.c:219-222 @ a03cd7c3`, au lieu des
  fréquences du STE ; [B] schéma C301762-001, feuilles 2 et 8 ; le diviseur interne reste [D]
  (`DmaSound.cpp`, `dacRatio`). Garde : `testTtDmaSoundClock`. Détail :
  [Son DMA et cache des E/S](TT_BRINGUP.md#son-dma-et-cache-des-es).
- **[S1] Passe-bas STF jamais activé** · moyenne · 2026-06-15 — `setStfLowPass(!STE)` appelé
  par `Machine` ; ST et Mega ST passent par `YM2149::applyLpfStf250` (≙ `LowPassFilter`,
  `sound.c:1946-1951`) au lieu de rester en PWM.
- **[S2] FIFO de 8 octets et avance au HBL du DMA STE** · moyenne · 2026-07-07 — FIFO en anneau
  fetchée par mots (`DmaSound::fifoRefill`, `DmaSound.cpp` ≙ `dmaSnd.c:342`) à chaque HBL
  (`DmaSound::onHbl`, appelé par `Machine::onHbl` ≙ `DmaSnd_STE_HBL_Update`, `video.c:3322`) ;
  consommation datée au reste fractionnaire (`DmaSound::updateDac`), qui capture les octets au
  fetch (Mental Hangover, Power Up Plus) ; compteur `$FF8909` = adresse de fetch (≙
  `DmaSnd_GetFrameCount`) ; réalignement mono → stéréo (`DmaSound::fifoSetStereo` ≙
  `dmaSnd.c:419`). Étalon `tools/make_dmasnd_test.py` : 33,3 % d'octets B, oracle 33,2 %.
  Retouches du 2026-08-06 : `DmaSound::liveCounter`, `DmaSound::startNewFrame` (≙ `DmaInitSample`).
- **[S3] Gain LMC ×2 manquant (YM STE −6 dB)** · moyenne · 2026-07-07 — `kLmcMakeup = 2.0`
  (`DmaSound.cpp` ≙ ×2 de `left/right_gain`, `dmaSnd.c:1152-1153, 1460-1461`) ; cloche GEM
  ST contre STE : rapport RMS 1,000. Le niveau du canal DMA a été corrigé ensuite (ligne
  suivante).
- **Niveau et signe du canal DMA** · moyenne · 2026-08-07 — `kDmaGain = −0.1875`
  jusqu'au 2026-12-27 : le ÷4 d'Hatari (`dmaSnd.c:520-535`) couvre la demi-table STE et la
  pré-compensation du ×2 de `kLmcMakeup`, appliqué ensuite au mix entier. Signe ×−1 : les amplis
  op du STE mettent YM et DMA en opposition ([B] schéma f. 5). Le même schéma donne un DMA 5 à
  8 dB plus faible que ce ¾ : écart voulu depuis le 2026-12-27, voir « Niveau du son DMA ».
- **[S4] Table DAC** · moyenne · 2026-07-07 — la table MESURÉE est le défaut, comme
  `YM_TABLE_MIXING` (`configuration.c:807`) : mesures de Paulo Simoes 16³ vendorisées
  (`ym2149_fixed_vol.h`) et interpolées en 32³ (≙ `interpolate_volumetable`,
  `sound.c:505-543`) dans `YM2149::dacTable` (`YM2149.cpp`). Modèle de circuit sous
  `NEOST_YM_MIXING=model`.
- **HPF sous-sonique sur le mix STE** · 2026-08-07 — ST : HPF dans la chaîne YM
  (`sound.c:1744`) ; STE : YM brut dans le mix (`YM2149::setHpfBypass`), HPF sur YM + DMA
  (`DmaSound::applyHpfStereo`, `DmaSound.cpp`, et `applyHpfMono` ≙ `dmaSnd.c:699,706`),
  branché GUI, `--sound-dump` et WASM ; états non sérialisés. `Machine::reconfigure` repose
  `setHpfBypass` à chaud (2026-08-07) ; la chaîne LMC est gatée par la machine côté WASM.
- **Correcteur LMC1992 en plateaux Savinkoff** · 2026-08-07 — port exact de
  `DmaSnd_Bass_Shelf`/`DmaSnd_Treble_Shelf` (`dmaSnd.c:1366-1404`), coupures 118,2763 et
  8 438,756 Hz du 1ᵉʳ ordre, au lieu d'un RBJ 2ᵉ ordre 200/8000 Hz ; identité exacte à 0 dB.
- **Horloge YM 250 663 Hz** · 2026-08-07 — cadence du compteur YM (commentaire « Cadence du compteur YM » de `YM2149.hpp`) = MCLK
  32 084 988 ÷ 2 ÷ 2 ÷ 4 ÷ 8, même MCLK sur ST et STE chez Hatari (`clocks_timings.c`) ;
  l'ancien 250 000 jouait ~4,6 cents trop bas, et le « 250 332 STE » de la 5ᵉ passe était juste :
  STE et Mega STE sont à 250 331 Hz depuis le 2026-12-26.
- **Écritures YM rejouées sur la grille 250 kHz** · moyenne · 2026-09-02 — `synthesizeFrame`
  (`YM2149.cpp`) datait chaque écriture en échantillons hôte, d'où une décimation des
  digidrums (Super Hang-On : 897 instants sonores par trame, 61 % perdus). Grille 250 kHz comme
  Hatari (`Sound_Update` avant `Sound_WriteReg`, `psg.c:346`). Spectre sur 4 s contre l'AVI
  d'Hatari, bande 10-16 kHz : 0,5 % avant, 0,3 % après, 0,3 % Hatari. Instrument :
  `NEOST_YMEV_DIAG=1`.
- **Bruit : incrément 125 kHz, comparaison 250 kHz** · `bc15a67` — plancher `per = 1` retiré
  (≙ `sound.c:1050-1058`).
- **Masque haut `$3F` de l'adresse DMA** — porté pour les profils RAM ≤ 4 Mo (≙
  `DMA_MaskAddressHigh`, `dmaSnd.c:867,909,948`) ; requalifié le 2026-10-19.
- **`$FF8900`, octet pair** · 2026-08-07 — lit 0x00 (registre MOT, `ioMemTabSTE.c:142`) ;
  l'ancien 0xFF faisait échouer un `move.w $FF8900,d0`.
- **Microwire, octet DATA** · 2026-10-19 — fusion avec la valeur visible après décalage, sans
  réutiliser l'autre octet d'une commande ancienne ; déclenchements haut/bas isolés, staging
  mot/long, rejet occupé et état v45 conservés.
- **Microwire, retard** · 2026-10-19 — décalages dus rattrapés sur la grille de huit cycles,
  au plus seize fronts (principe `PendingCyclesOver` d'Hatari) ; Data/Mask actualisés avant le
  MMIO ; nouveau départ à `liveNow + 8`.
- **Chemin mono du DMA** · 2026-10-18 — la queue après STOP était drainée ; l'ancienne API mono
  perdait des demi-échantillons à la moyenne L/R entière (moyenne flottante désormais).
- **Reset du registre R7 du PSG** · 2026-10-19 — remis à zéro selon Hatari et MAME (l'ancien
  `$FF` est retiré) ; la déviation documentée de la lecture de `$FF8802` est inchangée.
- **Méthode : aucun son en headless** · levé — `--sound-dump F` (WAV 48 kHz stéréo s16 de la chaîne du GUI) et
  `NEOST_DMASND_TRACE=1` (format « DMA snd fifo refill » d'Hatari) :
  [Dumps son](../DEV.md#dumps-son---ym-dump---sound-dump) et
  [Sondes audio et base de temps](../DEV.md#sondes-audio-et-base-de-temps-neost_dmasnd_trace-neost_mw_trace-neost_qdelta_diag-neost_blit_trace).

### Son — faux positifs

- **`mode_` non masqué à la relecture** — masqué à l'écriture (puis `0x83`, ci-dessus).
- **« YM nu dès PLAY = 0 »**, **« kDmaGain 0,7 contre 0,75 »** (cartographie 2026-07-08) —
  périmés : drainage porté, gain repris le 2026-08-07.
- **Sens du port A du PSG** · pas d'écart, essai retiré le 2026-12-26 — la fiche met le port en entrée quand R7 bit 6 = 0
  ([B] YM2149 § (3) p. 6), mais `what.if.game` choisit ses lecteurs avec R7 = 0 et charge sur le fer. NeoST pilote donc
  les lignes quel que soit R7, comme Hatari (`psg.c:370-420 @ f0736b24`) :
  [CASE_STUDIES, tableau de tête, ligne « what.if.game »](CASE_STUDIES.md).

---

## 6. ACIA 6850, IKBD HD6301, MIDI — `Ikbd.cpp`, `MidiAcia.cpp` ↔ `acia.c`, `ikbd.c`, `midi.c`

**Concordant** : modèle TIE, master reset du 6850, overrun et cadence série, fenêtre critique
de reset, tampon borné, pause `$13`, commandes usuelles et rapports `$07-$9A`, les six
programmes 6301 propres de cinq titres (Froggies, Transbeauce 2, Dragonnels, Chaos A.D., Audio
Sculpture en deux variantes),
duplication feu/boutons (`IKBD_DuplicateMouseFireButtons` : le feu du joystick 1 compte comme
bouton droit en `$0D`, 2026-07-12).

### ACIA, IKBD et MIDI — écarts ouverts

- **Cadence du clavier pour les autres diviseurs de l'ACIA** · ouvert · basse — le 6301 émet à 128 µs par bit quel que soit
  le diviseur de l'ACIA ([B] HD6301, quartz de 4 MHz) ; Hatari dérive la cadence de `Clock_Divider`
  (`acia.c:800-804`, `ikbd.c:1027-1032 @ 36a8acf0`). Aux /16 et /1, NeoST livre l'octet entier au lieu d'erreurs de trame.
  Le break suspend les départs sans simuler la ligne physique basse ni les erreurs SCI.

### ACIA, IKBD et MIDI — écarts voulus (ne pas réaligner)

- **Souris relative, Y inversé (`$0F`)** · voulu [C] · basse · 2026-11-27 — Hatari borne Δy à
  [−128, 127] puis applique le sens (`ikbd.c:1395-1416 @ 36a8acf0`) : −128 sort `$80`, à rebours.
  NeoST suit la ROM 6301 : sens au décodage ($F41F-$F42D), saturation ensuite ($F4C4-$F4FE)
  (`Ikbd::sendRelMousePacket`).
- **IKBD `$19` selon la ROM** · voulu [C] · basse · 2026-11-12 — Hatari scrute toutes les ~1 ms avec des
  dixièmes de 100 ms et sans anti-rebond ; NeoST suit la ROM 6301 : dixièmes de 101 ms, prédiviseur par
  axe phasé à l'appui, anti-rebond de 4 ms (directions) et 9 ms (feu), bascule VX sans émission si TX=0,
  directions opposées ignorées (`Ikbd::sendKeycodeJoystick`).
- **Joysticks en `$14` et `$15` selon la ROM** · voulu [C] · moyenne · 2026-12-28 — Hatari rapporte l'état brut à sa
  scrutation, tous les 150000 cycles : de 0 à 19 ms de retard, et un appui bref vu ou perdu selon la phase. NeoST suit
  l'anti-rebond de la ROM (`$F681`, `$F186`) : direction rapportée au 4ᵉ tic de 1 ms, feu au 9ᵉ, tout appui plus court est
  filtré (`Ikbd::debounceJoysticks`). ROM exécutée aux mêmes phases : verdicts identiques, 0,8 ms de plus en moyenne en
  mode joystick (tour de boucle non compté). Les boutons de la souris restent rapportés sans ce filtre.
- **Liaison ACIA→SCI** · voulu [B]/[C] · basse · 2026-11-12 — Hatari émet toujours en 8N1 et ignore
  l'erreur de trame ; NeoST émet le format du CR ([B] MC6850 § Word Select) et applique le gestionnaire
  ORFE de la ROM ($FF40) et le reset par BREAK ($FE29/$F00B) (`Ikbd::sciFramingError`).

- **Octets impairs `$FFFC01/03/05/07` sur STE et Mega STE** · voulu [B] · basse · 2026-11-11, Mega STE 2026-12-28 —
  Hatari les tient « void » (`ioMemTabSTE.c`, `IoMem_VoidRead/Write`, sans attente). Le GST MCU
  sélectionne l'ACIA sans UDS/LDS et pose VPA sur tout `$FFFC00-$FFFDFF` ([D]
  `gstmcu.v:175,181 @ 4a6db7cc`) ; le 68000 recopie l'octet écrit sur D8-D15 ([D]
  `fx68k.sv:1783-1786 @ 0602ee46`). Un octet impair est donc un cycle de la puce : l'écriture
  atteint le registre pair (`move.b #3,$FFFC01` = master reset), la lecture a son effet (RDR
  consommé) mais rend `$FF` (D0-D7 non pilotés), avec l'attente E-clock ; le vide
  `$FFFC08-$FFFDFF` paie aussi l'E-clock. Câblage des MC6850 sur D8-D15, RS = A1, confirmé par
  le schéma du Sparrow (feuille 2/5). Le Mega STE porte le même GSTMCU (schéma rév. 2 f. 5, U501). ST et Mega ST inchangés (pas de netlist).
  Test : `tests/acia_odd_byte_logic.cpp`.
- **Récepteur tenu en master reset** · voulu [B] · basse · 2026-11-11 — tant que CR1-0 = 11,
  l'ACIA (clavier et MIDI) n'assemble aucun caractère ; l'octet arrivé entre-temps est perdu,
  sans RDRF ni overrun. [B] MC6850 § Counter Divide Select Bits p. 8 et § Interrupt Request
  p. 7 (`extern/datasheets/MC6850.pdf`). Hatari reçoit quand même (`acia.c:1038 @ f0736b24`).
  Auto-tests `ikbd-acia-init` et `midi-rx` mis à l'attendu de la fiche.
- **TDRE sous master reset ; reset à chaud du MIDI** · voulu [B] · basse · 2026-11-10 —
  MC6850 § Interrupt Request p. 6 (TDRE reflète le registre d'émission « except when inhibited
  by […] the ACIA being maintained in the Reset condition ») et § Counter Divide Select Bits
  p. 8 (le master reset « clears the Status Register ») : `Ikbd::read8` (`Ikbd.cpp`) et
  `MidiAcia::read8` (`MidiAcia.cpp`) lisent TDRE à 0 tant que CR1-0 = 11, à 1 dès la sortie ;
  Hatari `acia.c:681 @ f0736b24` le pose pendant le reset. Pin Assignment p. 1 : pas de broche
  de reset ; le reset à chaud de la machine ne touche plus l'ACIA MIDI
  (`MidiAcia::warmReset`), comme l'ACIA clavier (`Ikbd::resetHw`) ; un octet en émission part.
  Hatari `midi.c:110-122 @ f0736b24` efface tout. La mise sous tension (`Machine::hardReset`)
  garde l'état initial d'Hatari (la fiche ne le définit qu'après un master reset, que le TOS
  fait au démarrage).
- **Master reset : IRQ tenue haute** · voulu [B] · basse · 2026-11-04 — MC6850 § Master Reset
  p. 5, [D] `gen_uart.v:347-348 @ a00deb5b`. Hatari (`acia.c:727-730 @ f0736b24`) la lève sous
  `CR=%x01xxx11`.
- **Émission MIDI à la fin du caractère** · voulu · 2026-10-18 — Hatari `midi.c:277` écrit au
  backend dès l'accès CPU ; NeoST attend la fin du caractère (TDR/TSR, `MidiAcia::advanceTx`,
  `MidiAcia.cpp`, débit selon `midi.c`, transfert selon `acia.c::ACIA_Clock_TX`). TX suit
  les huit formats CR2..4 et /1, /16, /64. [B] MC6850 p. 8, les [changements
  de format](MC6850_MIDI.md) s’appliquent aux bits à venir (2026-12-29).
  BREAK retient le TDR, laisse finir le TSR et reprend au front du
  diviseur. RX hôte à 31 250 bauds 8N1 ; aucune erreur physique synthétisée.
  Format : côté NeoST, longueur, parité et stops (CR2–4) s'appliquent aux fronts à venir du caractère engagé
  ([B] MC6850, DS9493R4, 1985, p. 8). [D] Hatari `36a8acf0`, `src/acia.c:915–922`, prépare le format de son ACIA
  générique au chargement du TSR. Son chemin MIDI distinct (`src/midi.c:39–45`) n’expose que les indicateurs IRQ,
  TX vide et RX plein.
- **MIDI RX, registre unique** · voulu (référence `acia.c`) · 2026-10-18 — RDRF protège un seul
  caractère achevé ; les suivants sont perdus et posent RX_Overrun ; OVRN apparaît à la lecture
  de RDR puis s'acquitte à la lecture suivante de RDR ([B] HD6850, Hitachi U70, p. 514).
  PE reste lié au caractère non lu. L'IRQ suit RDRF et
  l'overrun pendant, en OU câblé avec le clavier. Le module MIDI simplifié d'Hatari ne modélise
  pas ce statut (bits OVRN/DCD/CTS/FE/PE absents de `midi.c:39-41`).
- **Reprise BREAK et phase TX** · voulu · 2026-10-18/19 — MIDI : phase issue du dernier
  changement CR0..1, selon le timer TX générique d'Hatari ; prochain front conservé (v38) ; les
  départs TDR ordinaires suivent la même phase ; changer le diviseur recadence les fronts TSR
  restants. Clavier : même phase CR pour les départs /64 8N1, les reprises BREAK et les TDR
  suivants ; un changement de diviseur recale le TDR en attente, un TSR engagé garde son stop.
- **Monitoring `$17` « entier ou rien »** · voulu (NeoST plus robuste) · basse — Hatari est le
  seul émetteur sans `CheckFreeCount` et peut déchirer un paquet à 1 octet libre
  (`ikbd.c:1484`). Observable seulement tampon plein.
- **État des programmes 6301 propres** · voulu · basse — réinitialisé à chaque reconnaissance
  (les `static` d'Hatari casseraient un second lancement).
- **Overrun du 6850 (clavier et MIDI)** · voulu [B] · 2026-12-26 — HD6850 (Hitachi, Data Book U70, 1985, fig. 14 et p. 514) et
  MC6850 p. 8-9 : le SR rend RDRF tant qu'OVRN est posé, l'IRQ RX tient, et la lecture de RDR seule acquitte. Hatari
  (`acia.c:856-881 @ f0736b24`) rend OVRN sans RDRF et exige SR puis RDR.
- **Horloge E propre à chaque machine** · voulu [B]/[C] · 2026-12-27 — Hatari garde bus/10 (0,8 MHz) partout
  (`acia.c:546-561`, `m68000.c:810-822` @ f0736b24). NeoST : horloge du 68000 divisée par 10 sur Mega STE, donc 1,6 MHz à
  16 MHz (M68000UM p. PDF 43, schéma rév. 2 f. 1 et 3), IACK autovectorisé compris ; 1 MHz libre sur TT (« TT MCU »,
  techpubs) ; CPUCLKB/8 = 2 MHz sur Falcon (schéma rév. L f. 3 et 13, GAL U62, U63 et U67 lues dans les puces).
- **Attente de l'E-Clock à chaque accès ACIA** · voulu [B] · 2026-12-26 — sur 68000 à 8 MHz, chaque cycle VPA attend E
  (M68000UM Rev. 8, annexe B, p. B-3 et B-4) ; Hatari (`acia.c:128-142 @ 36a8acf0`) ne le fait qu'au premier accès de
  l'instruction. Mêmes durées pour `move` et `movep`, dont les accès se suivent ; `clr.b` et `bset` diffèrent.
  Garde : `tests/acia_vpa_wait_logic.cpp`.
- **Vrai processeur du clavier** · extension · 2026-12-13 — Hatari reconnaît cinq titres à l'empreinte de leur programme 6301
  (six empreintes, Audio Sculpture en deux variantes ; `ikbd.c:362-430 @ 36a8acf0`) ; avec la ROM du clavier, NeoST les exécute (`src/io/Hd6301.cpp`, [B] fiche Hitachi 1989).
  [C] Le programme de *Froggies*, désassemblé, envoie `$7C` bouton relâché là où Hatari écrit `$FC` (`ikbd.c:3024`) : le
  modèle par défaut est corrigé.

#### IKBD d'après la ROM 6301

**IKBD calé sur la ROM 6301 désassemblée** · voulu [C] · 2026-10-22 — MiSTery
`ikbd/rom/IKBD.ASM` (révision tardive du clavier, dont la logique des commandes ne dépend a
priori pas). `Ikbd.cpp` :

- **Octets de mode** : `$C9` = souris activée (bit 7, `mouseOn_`), port 0 au joystick
  (bit 1, `port0Joy_`, posé par `$14/$15/$17/$18/$19` via `$FA47`, effacé par toute commande
  souris `$FBAF`), mode souris (bits 6-5) ; `$CA` = mode joystick et activation (bit 5,
  `joysticksEnabled_`). `$92` rapporte le seul bit 7 ; `$1A` n'efface que le bit 5 (`$94`
  répond toujours `$14`) ; une commande souris arrête `$17/$18/$19`.
- **Fenêtre de reset** (`$F010 sei … $F139 cli`) : un seul octet reçu pendant l'init attend
  dans le RDR et s'exécute après ; un second déborde et tout est perdu (`$FF40`). Remplace
  les quatre quirks d'Hatari (Barbarian `$08+$14`, Hammerfist `$12+$14`, `$12+$1A`, `$13`
  ignoré pour Just Buggin') : restent les défauts (souris relative + joystick 1 en
  événement ; jamais le joystick 0). Just Buggin' envoie `$80 $01 $11 $13` d'un trait, `$11`
  est retenu puis perdu avec `$13` ; Barbarian (Psygnosis) envoie
  `$80 $01 $08 $0B 03 03 $14`, tout est perdu, souris et joystick 1 répondent ensemble
  (`docs/CASE_STUDIES.md`).
- **Tampon de sortie de 21 octets** (`$D9-$ED` ; Hatari 1 024) ; les réponses d'état sont
  admises appel par appel (`$FCD7`) et peuvent être tronquées.
- **PAUSE `$13`** (`$F9AF`) : les octets déjà en file sortent encore ; seules les commandes
  qui sortent par `$F91B` lèvent la pause (pas les rapports d'état, ni `$0D` hors mode
  absolu, `$16` refusé, `$80 xx`) ; rapports d'état ignorés pendant la pause et pendant
  `$17/$18` ; décompte de `$17` gelé (`$FEAC`).
- **Souris absolue** : `$09` ne remet PAS la position à zéro (`$FACB` — Hatari avait raison,
  la doc du protocole a tort) ; position mise à jour en mode absolu seulement ; `$0D`
  (`$FB39`) ne répond qu'en mode absolu, avec les événements boutons CUMULÉS (`$C2`) qu'il
  efface ; `$07` bits 0-1 envoient les événements du passage ; `$0E` (`$FB5F`) passe en mode
  absolu ; échelle par défaut 1, 0 fige l'axe ; bornes 0/0 après boot.
- **`$07` bit 2** en relatif : un changement de bouton seul ne produit plus de `$F8`.
- **`$16`** refusé si joysticks désactivés ou hors modes événement/interrogation ; joystick 0
  lu à 0 si le port 0 sert la souris.
- **Émission « dès que la ligne est libre »** (`$F54A`) : paquets `$F8` envoyés quand la ligne
  se libère et que le cumul atteint le seuil, ou sur changement de bouton, ou au-delà de
  ±127 ; le cumul sous le seuil est gardé (Hatari scrute toutes les 150 000 cycles et abandonne
  le reliquat). Même règle pour les flèches `$0A` (une paire par axe, cumul effacé) et pour
  `$17` à taux 0.
- **`$18`** (`$F8A2`) : un échantillon du feu du joystick 1 par tour de boucle, 177 µs
  enfoncé / 180 µs relâché, +15 µs au 8ᵉ (octet écrit dans le TDR), attente 57 µs ligne
  occupée et 34 µs sous pause — cycles HD6301 comptés sur la ROM, hors interruptions du
  timer ; clavier non scruté. **`$19`** (joystick 0 en flèches, RX/TX/VX en dixièmes de
  seconde, feu `$74/$F4`) scruté toutes les 1 ms ; `$94` rapporte `$19` et ses paramètres.
  Hatari reconnaît `$18`/`$19` sans les émuler.
- **Valeurs extrêmes** : taux `$17` à 0, seuil `$0B` à 0 et pas `$0A` à 0 = flux continus au
  débit de la ligne ; mois 0 = horloge figée ; `$1B` recharge le compteur de ms.

Conservés (la ROM les confirme) : `$88` complété à 8 octets avec le dernier mode choisi,
`$9A` piloté par `$1A` seul.

### ACIA, IKBD et MIDI — refermés

- **Horloge IKBD amorcée sur l'heure hôte** · haute · 2026-12-19 — horloge à zéro et arrêtée à la
  mise sous tension, comme [D] Hatari (`ikbd.c:540-546` @ 36a8acf0) et [C] la ROM HD6301V1
  (`extern/mistery/ikbd/rom/IKBD.ASM` $F000-$F009 : $88 ≠ $AA → RAM $80-$FF effacée, horloge
  $82-$87 comprise) ; `setClock` (headless, rejeux) et le `$1B` de l'Atari la règlent toujours.
  L'heure de l'hôte n'était pas un confort sans effet : EmuTOS lit l'horloge (`$1C`) au démarrage,
  le RDR de l'ACIA garde les secondes, et à 39 s c'est `$39`, la barre d'espace, que Closure lit en
  `$FFFC02` sans regarder RDRF (écran noir une fois sur soixante).

- **Empreinte des programmes 6301 propres** · haute · 2026-10-20 — NeoST calculait un vrai
  CRC32, alors que la fonction d'Hatari (`utils.c:crc32_add_byte`) teste
  `(c & 0x80) ^ (crc & 0x80000000)` ; les valeurs de la table venant d'Hatari, aucun programme
  réel n'était reconnu (les cinq titres de « Vrai processeur du clavier », écarts voulus).
  Clé d'identification, pas du matériel : la fonction d'Hatari est reprise à l'identique,
  vérifiée contre son `utils.c` compilé.
- **Datation de l'IRQ clavier** · 2026-10-19 — front GPIP4 daté au transfert TDR → TSR ou au
  stop RX, au lieu du dispatch ; le rattrapage avant écriture CR/TDR publie le front au START ;
  propagation MFP de quatre cycles depuis ce front ; banc de 77 contrôles (dix échecs avant).
- **Date du front IRQ MIDI** · 2026-10-19 — RX hôte cadencé, transfert TDR → TSR et retour au
  stop de bouclage transmettent l'échéance série au détecteur GPIP4.
- **Phase MIDI RX** · 2026-10-18 — initialisée sur `liveNow`, puis échéance précédente + 2 560
  cycles ; resets et remplacement de source gardent une échéance active.
- **Délais des réponses IKBD et Froggies** · 2026-10-18 — attente firmware globale, comme
  `SCI_TX_Delay`, quantifiée à 1 024 cycles par bit ; valeur centrale déterministe des plages
  aléatoires d'Hatari ; une réponse en attente remplace le délai, l'octet en vol finit.
- **Transit CPU → IKBD** · 2026-10-18 — un TDR et un TSR, TDRE au chargement du TSR sur la
  grille de 1 024 cycles, commande reçue au stop ; une écriture CPU prématurée remplace le TDR ;
  TIE ne change que l'IRQ ; resets et phase sérialisés.
- **Autosend normal temporisé ; monitoring `$17`** · 2026-10-18 — timer libre de 150 000
  cycles ancré sur son échéance précédente ; `$17` : taux 0 ramené à 1, période en centièmes de
  seconde sur la base fixe 8 021 247 d'Hatari, phase sauvegardée ; MouseAction et mise à jour
  absolue précèdent le paquet (≙ `IKBD_SendAutoKeyboardCommands`, `ikbd.c:1688-1696`).
- **Break de l'émission clavier** · 2026-10-18 — CR bits 5-6 = 11 empêchent le départ d'un
  nouveau TSR sans tronquer celui engagé ; le TDR reste plein et repart au front suivant.
- **Capacité de sortie IKBD** · 2026-10-18 — les 1 024 octets ne comptent ni le SCI engagé ni
  le RDR ACIA (≙ `ikbd.h:44-45`, `IKBD_OutputBuffer_CheckFreeCount`, `IKBD_Check_New_TDR`) ;
  archives au-delà refusées. (Depuis le 2026-10-22, le tampon du firmware fait 21 octets,
  ci-dessus.)
- **PAUSE `$13`** · 2026-10-18 — seul le prochain départ SCI est bloqué ; l'octet engagé finit
  (≙ `IKBD_SCI_Set_Line_TX`, `ikbd.c:835-866` ; `IKBD_Check_New_TDR`, `:917-929`) ; v32. L'ancienne
  mention « deux octets » était fausse : Hatari ne charge TDR qu'en SCI IDLE.
- **Initialisation de l'ACIA clavier** · 2026-10-19 — sorties firmware rejetées avant
  l'initialisation du diviseur (≙ `IKBD_Send_Byte_Delay`) ; latch conservé aux resets, v46.
- **Registres ACIA et transit au reset matériel** · 2026-10-19 — CR/SR/RDR, erreurs, TDR/TSR et
  causes IRQ conservés (≙ `ACIA_Reset` sans broche) ; SCI sortant annulé par `IKBD_Reset`, puis
  boot ROM ; ligne IRQ republiée après le reset du MFP ; progression des bits ACIA conservée,
  SCI remis en attente de start.
- **[B9 (6ᵉ p.)] Reset de l'ACIA MIDI** · 2026-07-31 (`e499eba`) — `MidiAcia::reset` appelé
  par les resets chaud et froid, comme `reset.c:111` / `:124`. (Le reset à chaud ne touche plus
  l'ACIA MIDI depuis le 2026-11-10, ci-dessus.)
- **M-MIDI : RDRF distinct de la file** · 2ᵉ passe, 2026-06-15 — le master reset l'efface (SR
  → TDRE seul, ≙ `ACIA_MasterReset`) sans purger la file : l'octet reste relisible. Le câble
  OUT → IN est débranché par défaut depuis le 2026-08-21 (`--loopback` pour le diagnostic).
- **TDRE qui ne tombait jamais sans TIE (MIDI et clavier)** · 2026-10-18 — TDR et TSR
  distincts, TDRE tombe à l'écriture TDR et remonte au chargement du TSR, indépendamment de TIE.
- **Limites `$18`/`$19` du 2026-10-18** — périmées : émulées depuis le 2026-10-22 (ci-dessus).

### ACIA, IKBD et MIDI — faux positifs

- **Bits SR du MIDI (OVRN/DCD/CTS/FE/PE)** (5ᵉ passe) — `midi.c:39-41` ne les modélise pas
  non plus.

---
## 7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`

**Concordant** : MMU et banques ST contre STE (`ConfToBank` : banque 1 calquée sur la
banque 0 au STE), repliement RAS/CAS, trou MMU du STF (banque 0 = 128 Ko et banque 1 = 2 Mo :
`$40000-$7FFFF` void, `Bus::mmuTranslate`, `Bus.cpp` ≙ `memory_map_Standard_RAM`, quirk
mesuré sur STF ; [D] `cpu/memory.c:1622-1629 @ 36a8acf0`, dont le commentaire [NP] décrit le trou sans dire qu'il a été
mesuré), liste blanche des bus errors par modèle (octet par octet, patches Mega ST et
Mega STE, octets impairs du SCU ; un accès mot/long ne faute que si tous ses octets fautent),
fenêtres ROM, accès DMA (lecture 0, écriture ignorée en zone fautive), protection superviseur
`< $800`, zone RAM vide qui rend la dernière valeur du bus (`cpuDb`, ≙ `VoidMem_*`), zone
cartouche vide lue `$FF` (≙ `memset 0xFF`, `cart.c:117`), `$FF8001` remis à 0 au reset à froid
(`Machine::hardReset` ≙ `stMemory.c:93 @ f0736b24`, `bCold`). Décodage MMIO du MFP : octets pairs fautifs en accès octet, remplis
`$FF` dans les accès mot/long partiels, impairs `$FFFA31-3F` void (lus `$FF`, écriture absorbée,
sans wait-state ; ≙ `ioMemTabST.c:143-150`, `Bus::rdMfp`, 2026-08-07, requalifié le
2026-10-19). Ombres impaires du PSG en octet et `movep`, impairs mot/long ignorés
(`Bus::wrPsg`, `Bus.cpp`, requalifié le 2026-10-19). `$FC0000-$FEFFFF` faute avec un TOS
en `$E00000` (`memory.c:1784`, cas IK+ dans `docs/CASE_STUDIES.md`).

Écarts ouverts : aucun.

### Bus — écarts voulus (ne pas réaligner)

- **Décodage du STE d'après la netlist du GST MCU** · voulu [B] · 2026-10-22 — la netlist est
  le câblage du circuit. Sources : netlist texte Atari du 4081 (archive ASIC de Christian
  Zietz, chzsoft.de/asic-web, `ASIC/4081_COMBO/4081/PIN/4081.PIN` et `REGISTER.PIN`), sa
  transcription `gstmcu.v` (cœurs MiSTer/MiSTery). Le MCU ne donne DTACK, en lecture seulement,
  qu'à `$E00000-$EBFFFF` (/ROM2-/ROM0), `$D00000-$D7FFFF` (/ROM6, /ROM5), `$FE0000-$FE1FFF`
  (/ROMP) et au port cartouche (4081P2, porte AF8 `ROMXB`) ; le reste time-oute (`berr_cnt`,
  64 cycles à 8 MHz). NeoST, STE seulement (`Bus::romWindowSize`, `Bus.hpp` ;
  `Bus::steRomSelectVoid`, `Bus.hpp` ; `Bus::steCartWindow`, `Bus.hpp` ;
  `mmuBank0Size`, `Bus.cpp` ; `Bus::mmioRead8`, `Bus.cpp`) :
  - `$EC0000-$EFFFFF` faute (Hatari : fenêtre ROM de 1 Mo, lit 0) ;
  - /ROM5, /ROM6 et /ROMP lisent le bus ouvert (Hatari : `BusErrMem_bank`) ; le
    « `irom6 | irom6` » de `gstmcu.v` (sans /ROM5) est une coquille de transcription,
    présente depuis son premier commit ;
  - registre « gamecart » `$FF9000` (4081P10 : bascule `GAMECART`, D = ID8, effacée par
    RESB/PORB) : bit 0 de l'octet pair relu (bit 1 à 0, bits 2-7 flottants rendus à 1) ; à 1,
    /ROM4 et /ROM3 passent en `$D80000-$DBFFFF` et `$DC0000-$DFFFFF` (fenêtres de 64 Ko
    répétées) et `$FA0000-$FBFFFF` faute, en lecture comme en écriture (page 2 : IROM3BA et
    IROM4BA gardés par GCB ; `Bus::cartPortSelect`, seul décodage du port pour le CPU,
    l'hôte et la carte de chaleur). Les extensions NeoST du port cartouche (NE2000, ISP1160,
    clés) suivent le déménagement et voient la même adresse `$FAxxxx`/`$FBxxxx` (le port
    n'a que /ROM3, /ROM4 et A1-A15) ; la cartouche système du HD GEMDOS (absente d'un vrai
    STE) ne déménage pas : son trap #1 reste en `$FA002A` (`steCartRelocated`) ;
  - `$FF8001` relu sur 4 bits (`REGISTER.PIN` : latches ID0-3, IDB4-7 à VSS) ; banque 0
    configurée « 11 » = 2 Mo (4081P18 : RS3 = 1 prend le chemin 2 Mo quel que soit RS2). Confirme
    le modèle Hatari « banque 1 calquée sur la banque 0 » : RS0/RS1 ne pilotent rien ;
  - adresse DMA `$FF8609` sur 8 bits (feuille 16, et vecteurs d'Atari `COMB.PRN` : `$AA` écrit, `$AA` relu) ; Hatari en
    garde 6, d'après un relevé sur STF. Au-delà de 4 Mo, le cycle DMA est perdu (feuille 19, porte PJ002) au lieu de
    revenir à l'adresse 0 ; vaut aussi pour le Mega STE ;
  - pads `$FF9200-01`, `$FF9210-17`, `$FF9220-23` : acquittés en LECTURE seule
    (BUTR/PADR/PENR contiennent IRWZ) → toute écriture fait bus error (`Bus::wrStePads`,
    `Bus.cpp`) ;
  - sélection des pads : bascule JOYWE (`gstmcu.v:352-360`) mise à 1 au reset et par toute
    LECTURE de l'octet bas `$FF9203`, remise à 0 par son ÉCRITURE ; inactive, aucune rangée
    n'est sélectionnée et tout se lit au repos (`StePads::sel`, `StePads.hpp`). Hatari
    garde la sélection écrite indéfiniment ;
  - chien de garde `/BERR` (4081P11, compteur 7 bits à 8 MHz remis à zéro hors /AS) : une bus
    error arrive ~64 cycles après /AS, soit 64 cycles d'attente en plus d'un accès normal
    (`kBerrTimeoutWait`, `Cpu68k.cpp` ; 60 avant le 2026-12-28 ; [A] 802 erreurs de bus de Dio sur STE,
    863 rejouées (685 + 178), 679 + 123 de durée concordante, 61 hors compte, `tests/dio_ste_cases.inc` et
    `tests/dio_ste_logic.cpp` ;
    [tables](ATARI_FORUM_MESURES.md#résultats-de-neost-sur-les-tables-de-dio)). Hatari n'en compte aucun. Le délai de 64 cycles est
    aussi appliqué au ST et au Mega ST d'après un document Atari ([B] « Atari MegaST Bus », 9 mai 1991, DOIT_ST § 3.11,
    mikrosk.github.io/doitarchive/doit_st/030b.htm, sha256 334cd49d…, rouvert le 2027-01-01 : erreur de bus si AS reste bas « for more than 64 clock cycles » ; relevés de tiers du 2026-11-11, `TODO.md` § 5) ;
  - son DMA : § 5, « Son DMA du STE d'après la netlist ».
  Mega STE : le schéma rév. 2 f. 5 y place la même puce (U501, GSTMCU). Les écritures refusées en `$FF9200/10/20`, la
  sélection des pads et le cycle `/VPA` de `$FFFC08-$FFFDFF` s'y appliquent depuis le 2026-12-30 ; `$FF8001` et
  `$FF9000` restent à revoir. Garde : `--bus-selftest` sur STE
  (24 contrôles).
- **Vecteurs reset `$0-$7` servis par la ROM** · voulu [D-netlist] · basse · 2026-11-11 — toute
  lecture CPU de ces 8 octets rend la ROM, [D] `gstmcu.v:189-195 @ 4a6db7cc` (`rvec` → /ROM2,
  `iramc` exclut la RAM). Hatari (`cpu/memory.c @ f0736b24`, `SysMem_*get`) lit la copie RAM,
  qu'un alias MMU ou un DMA peut réécrire. Vidéo et son DMA (cycles RAM) lisent toujours cette
  copie (`Bus::ramCycleRead8`, `Bus.hpp` ; `Bus::ramCycleRead16`, `Bus.hpp`).
- **DMA disque et ACSI en cycle RAM** · voulu [D-netlist] · basse · 2026-11-11 — tout cycle DMA
  sélectionne la RAM, [D] `gstmcu.v:226 @ 4a6db7cc` (`iram = … | ~ixdmab`, `rom`/`rvec` exigent
  `ixdmab`). `Bus::dmaRead8` (`Bus.cpp`) et `Bus::dmaWrite8` (`Bus.cpp`) passent par
  les cycles RAM : jamais la ROM ni la cartouche, et `$0-$7` est la copie RAM, lue et écrite
  par le DMA. Hatari (`stMemory.c STMemory_DMA_ReadByte/WriteByte @ f0736b24`) lit le plan CPU
  (ROM lisible) et perd une écriture en `$0-$7`. Sans effet jusqu'à 4 Mo hors de `$0-$7` : le
  compteur DMA y tient sur 22 bits.
- **Blitter : accès mot vers le MFP** · voulu [B] · basse · 2026-11-11 — faute seulement si
  les deux octets fautent, comme pour le CPU ; [B] MC68901 § 2.1.3.2 et 2.1.3.4 (DS sur LDS,
  DTACK dès CS), [D] `gstmcu.v:176 @ 4a6db7cc`. Hatari juge l'octet pair seul
  (`stMemory.c:729 @ f0736b24`) : un blit vers `$FFFA00` y lit `$0000` et n'écrit rien.
- **`$FF8001` prérempli à la configuration** · assumé · basse — au constructeur et à
  `Machine::reconfigure`, NeoST pose `memConfigForBytes(ramBytes)` alors qu'Hatari laisse 0 et
  compte sur le test mémoire du TOS. Visible seulement pour du code exécuté avant le TOS (sonde
  MMIO : NeoST `$04`, Hatari `$00` sur 1 Mo) ; le TOS l'écrase au boot. Le reset à froid, lui,
  le remet à 0 comme Hatari.
- **RAM de 2 176 et 2 560 Ko (banques mixtes)** · conforme à Hatari, contre MAME · 2026-10-20 —
  `ramBanks` (`Bus.cpp`) découpe 2048+128 et 2048+512 Ko comme `STMemory_RAM_SetBankSize` ;
  `memConfigForBytes` (`MachineType.hpp`) pose `$FF8001` = $08/$09 ; tailles `2176k` et
  `2560k` (alias `2.5m`) acceptées par `--mem`, `neost.cfg`, la configuration, le shell web et
  le contrôle de save-state. phystop = Hatari : ST/Mega ST sous TOS 1.02/1.04/EmuTOS →
  $220000/$280000 ; STE/Mega STE sous TOS 2.06 → $400000 ; EmuTOS 256 → taille exacte. Modèle
  Hatari gardé sur STE car seul cohérent avec les témoignages : FAQ comp.sys.atari.st § 3.1.1
  (« STEs will not recognize a 2.5Mb configuration without silkboot2e or simmfix ») et
  l'existence de SIMMFIX2 ; MAME (`stmmu.cpp`, banques indépendantes) les contredit. [F] À
  confirmer sur vrai STE : lecture `$FF8001` bits 0-1, décodage d'une banque 1 de 128 Ko.

- **Bus error du Mega STE** · voulu · 2026-12-26 — 256 coups de 16 MHz comptés par le SCU ([B] schéma rév. 2
  f. 5 et 8), aucun chez Hatari.

### Bus — refermés

- **[BU1] Miroir du PSG `$FF8804-$FF88FF`** · moyenne · 2026-06-15 — routé vers le YM2149
  (plage `+0x100`, décodage `addr & 3`, wait-states inclus, plage close à `$FF88FF`), comme
  l'ombre d'Hatari (`ioMem.c:386-393`).
- **BUS-LEAK : largeur d'accès non restaurée après un blit** · basse-moyenne · 2026-06-15 —
  `Bus::write16`/`write32`, branche blitter, faisaient `return` sans restaurer
  `ioAccessWidth_` : après le premier blit mot, les bus errors d'accès octet (`$FF9200`, crayon
  optique, FDC) restaient désarmées.
- **Écriture en `$0-$7` par un maître non CPU** · basse · 2026-07-07 — `Blitter::writeWord`
  (`Blitter.cpp`) ignore `addr < 8` (≙ `SysMem_wput`, `memory.c:758`) ; un blit visant la
  table des vecteurs corrompait la RAM.
- **API Bus, miroir blitter atomique** · 2026-10-19 — adresse masquée sur 24 bits avant les
  raccourcis `write16`/`write32` ; écriture contrôle/skew atomique, largeur MMIO restaurée,
  rebouclage en RAM conservé. Défaut de l'API directe et des outils ; Moira normalise déjà ses
  cycles.
- **`$FF860E/0F`, densité** · 2026-10-18 — active sur Mega STE seulement ; ailleurs, les accès
  autorisés lisent `$FF` et ignorent l'écriture.
- **`$FF8A3E/3F`** · 2026-07-09 — void (lit `$FF`, écritures ignorées, `ioMemTabSTE.c:199`),
  au lieu de `$00` ; régression ajoutée le 2026-10-18.
- **`read32` en zone RAM vide** — assemblé par `cpuDb`, équivalent à `VoidMem_lget`.

### Bus — faux positifs

- **Distinction `IoMem_VoidRead` (`$FF`) / `_00` (`$00`) « non générale »** — Hatari ne
  l'emploie que sur quelques registres vidéo du STE, que NeoST couvre exactement (§ 2).
- **Zone cartouche vide lue `$FF` au lieu du tampon ROM** — Hatari fait `memset 0xFF`
  (`cart.c:117`) : identique.
- **`$FF8264` du STE lu comme void** — relit la valeur écrite depuis `bc15a67` (§ 2).
- **Atomicité mot des écritures MMIO** (cartographie 2026-07-08) — les trois cas concrets
  (palette fusionnée, octet bas du Microwire, compteurs en `SIZE_BYTE` chez Hatari même) sont
  garantis.

---

## 8. Blitter — `Blitter.cpp` ↔ `blitter.c`

**Concordant** : logique de données (HOP/LOP 16 cas, tables `need_src`/`need_dst`,
FXSR/NFSR, smudge, halftone, masques de bord, défaut « 63 accès », IRQ GPIP3 de fin de blit,
arbitrage ST/STE/Mega STE) — **byte-identique à l'oracle** (mesuré le 2026-08-26). Base de temps
unifiée et facturation par accès (BL3, BL4), PRE_START commun HOG/partagé, recouvrement des
cycles CPU internes (BL5). Accès bus du blitter par le modèle DMA (`Blitter::readWord`,
`Blitter.cpp` ≙ `STMemory_DMA_ReadWord`, `stMemory.c:724` : zone fautive lue `$0000`
(`DMA_READ_WORD_BUS_ERR`), écriture absorbée). Cycle RMW/TAS atomique dans le modèle courant (aucun dispatch Scheduler
entre lecture et écriture CPU ; banc du 2026-10-19, propriété à conserver si le dispatch
devient interne à l'instruction).

### Blitter — écarts ouverts

- **Blitter et IRQ du Mega STE à 16 MHz** · ouvert · moyenne · 2026-10-19 — la comparaison
  globale contre Hatari reste ouverte. Le banc (douze configurations) a révélé deux défauts de
  l'épingle Hatari (cycles DMA sans conversion à 16 MHz, IPL CPU périmé sans interruption
  pendante) ; corrigés à titre expérimental, ils laissent des écarts d'environ 12 à 24 cycles,
  qui attendent la capture IACK (`docs/MFP_IACK_MEASUREMENT.md`). Aucune référence issue des
  échecs. **Ne pas compenser par les délais du blitter.** Qualification du CPU et du cache,
  protocole et chiffres :
  [Blitter et IRQ MegaSTE](HATARI_MEGASTE_AUDIT.md#blitter-et-irq-megaste--contrôle-des-domaines-dhorloge) ;
  reste-à-faire : `TODO.md` § 3.3, « Résidu blitter/IRQ Mega STE 16 MHz ».

### Blitter — écarts voulus (ne pas réaligner)

- **L'instruction RESET coupe un blit** · voulu [B] · basse · 2026-12-03 — la broche /RESET efface BUSY et
  HOG (netlists 4051/ST-4082) : `Bus::peripheralReset` appelle `Blitter::reset(false)`, comptes et adresses
  gardés. Hatari `customreset` (`hatari-glue.c:49-77 @ 36a8acf0`) laisse le blit continuer d'écrire la RAM.
  Test : `blitter_reset_instruction_logic.cpp`.
- **Registres d'après la netlist 4051/4082** · voulu [B] · 2026-10-22 — registre mot chargé
  sur écriture mot seule (strobe WW = UDS & LDS), chaque mot indépendamment (adresses : deux
  mots) ; lecture octet du registre VIVANT (`Blitter::read8`, `Blitter.cpp` ;
  `Blitter::writeRegisters`, `Blitter.cpp`) — le tampon IoMem d'Hatari (octets rejetés
  relus ou recombinés) n'existe pas dans le circuit, et le miroir brut que NeoST lui avait
  emprunté le 2026-10-18 (BL-R) est retiré (format v53). `$FF8A3D` : bits 4-5 sans verrou,
  relus 0 (masque `0xCF`). Reset à chaud : seuls BUSY et HOG ont une remise à zéro
  (`Blitter::reset`, `Blitter.cpp`).
- **Ligne INT (GPIP3) = BUSY** · voulu [D-RTL], confirmé par la netlist · basse · 2026-10-22 —
  MiSTery `stBlitter.sv:185-190 @ a00deb5b` : `INTn = rBusy & !ctrlWr`, câblée sans inversion sur GPIP3
  (`atarist_sdram.sv:623 @ a00deb5b`). NeoST (`Blitter::controlWritten`, `Blitter.cpp` ;
  `Blitter::start`, `Blitter.cpp` ; `Blitter::pauseTransfer`, `Blitter.cpp`) : la ligne
  retombe à la pause (BUSY écrit à 0) et remonte à la reprise ; toute écriture CPU de l'octet
  `$FF8A3C` pendant un blit la fait passer 1 → 0 → 1 (relance `bset #7` du non-hog), ce qui
  peut lever le canal 3 s'il est armé. Hatari la laisse haute pendant la pause, sans impulsion.
  BUSY est effacé au même instant que GPU_DONE (lien décrit par le manuel Atari ; avant le
  2026-10-19, un événement pouvait voir BUSY = 0 pendant les quatre cycles de restitution alors
  que GPIP3 restait haut). Non mesuré sur matériel.
- **Mode partagé : fenêtre de comptage de 2 cycles** · voulu [B] · basse · 2026-11-04 — au lieu
  de 4, et l'accès CPU retenu compte parmi les 64 du CPU : une boucle d'EXG donne 64 accès par
  tranche chez NeoST et le RTL, 63 chez Hatari. [B] ST-4082 feuille 1 (compteur cadencé par AS)
  et [D] `stBlitter.sv:238-250 @ a00deb5b` avec fx68k @ `0602ee46` ; Hatari
  `blitter.c:69-79 @ f0736b24` annonce 4 cycles, « my guess ». Écarts : `blitter_timer` à 122 px
  (`tolerated_zones` : zone x 48-55, y 32-128 du buffer, 0 px hors d'elle : tolérés par leur zone, pas par leur
  nombre), sondes `blitter_shared_large` (20 cycles de durée d'écart) et `blitter_shared_ram` (8 cycles). Les autres
  étalons et la suite d'Hatari restent à leur verdict. Tableau des tranches et cinq règles retenues :
  [Verdicts du banc et règles retenues](STBLITTER_BENCH.md#verdicts-du-banc-et-règles-retenues) ; exception du
  Mega STE à 16 MHz : [Ce que le banc du blitter ne couvre pas](STBLITTER_BENCH.md#ce-que-le-banc-du-blitter-ne-couvre-pas).
- **SMUDGE en HOP 0** · voulu [B] · basse · 2026-11-04 — la source se lit ([B] ST-4082
  feuille 1, HOP<1> OU SMUDGE). Hatari ne la lit pas ; même résultat, deux accès de plus par mot.
- **Adresse source relue en plein mot** · voulu [D-RTL] · basse · 2026-11-04 — elle avance
  avec la lecture ([D] `stBlitter.sv` `bltCounters @ a00deb5b`). Hatari l'avance en fin de mot.
- **Accès mot vers le MFP** — § 7.
- **Falcon : le 68030 recouvre un blit par ses caches** · voulu [B]/[F] · moyenne · 2026-12-09 —
  chaque cycle physique du 68030 passe par l'arbitrage (`Cpu68k.cpp` `bus030Cycle`,
  `blitterAccessBegin/End`) : pendant un blit, les instructions servies par les caches
  avancent sans horloge, le premier cycle de bus attend la fin du blit ([B] MC68030 UM 3e éd.
  § 7.7 ; [B] § 7.5.3 le dit de HALT, étendu au bus cédé [F]). Hatari `36a8acf0` réserve le recouvrement au 68000 exact
  (`BLITTER_RUN_CE`, `blitter.c:261`) ; pour le 68030 il lance le blit à la fin de
  l'instruction et le CPU en paie toute la durée (`blitter.c:1537`), et la tranche non-hog
  reprend après 64 × 4 cycles (`blitter.c:1013`) quand NeoST compte 64 cycles du 68030 ([F]).
  Avant ce lot, le crédit n'était jamais rendu sur le 68030 (Beams, `docs/CASE_STUDIES.md`).

### Blitter — refermés

- **[BL1] Compteur X/Y écrit à 0 = 65 536** · haute · 2026-06-15 — X par bouclage 16 bits, Y par
  `yLatch_` converti à l'écriture de `$FF8A38` (≙ `Blitter_LinesPerBitblock_WriteWord`,
  `blitter.c:1356`). Démarrage avec un résiduel nul → BUSY et HOG effacés, aucun blit
  (`Blitter_Control_WriteByte`, `blitter.c:1433-1437`, `c96311c`) ; écrire 0 puis démarrer →
  65 536 lignes. Sans la seconde règle, le pilote TOS (`bset #7` sur un compte Y résiduel nul)
  relançait 65 536 lignes : bureau TOS 1.06 STE brouillé.
- **[BL2] Accès octet aux registres mot** · moyenne · 2026-06-15 — `Blitter::write8`
  (`Blitter.cpp`) ignore l'accès octet (`off < 0x3A`) ; seuls HOP, LOP, contrôle et skew
  restent accessibles en octet (≙ `Blitter_CheckAccess_Byte`, `blitter.c:972`). La lecture
  rend le registre vivant (ci-dessus).
- **[BL3] Cycles volés hors de l'horloge de l'ordonnanceur** · haute · 2026-08-25 —
  `Blitter::onSlice` (`Blitter.cpp`) facturait des cycles absents de `ran` et de `sched.now()` :
  escalier 136 → 1 088 cycles bus sur Lethal Xcess, 2 tics de Timer A mangés (cassait `megast`,
  `ste`, `megaste`). Porté par `Blitter::billCycles` (`Blitter.cpp`) →
  `Scheduler::addStolenCycles` (`Scheduler.hpp`) ≙ `Blitter_AddCycles` (`blitter.c:342-354`),
  discriminé par `Cpu68k::inRun`. Pas de crochet générique dans `Cpu68k::addBusWaitCycles` : une
  lecture d'observation hors machine ne doit pas avancer l'horloge. Sonde de non-régression :
  `NEOST_QDELTA_DIAG` ([Sondes audio et base de temps](../DEV.md#sondes-audio-et-base-de-temps-neost_dmasnd_trace-neost_mw_trace-neost_qdelta_diag-neost_blit_trace)).
- **[BL4] Facturation par accès** · 2026-08-25 — `Blitter::billCycles` (≙ `Blitter_AddCycles`
  + `Blitter_FlushCycles`, `blitter.c:356-374`, appel de `CycInt_Process` en `:366`) est appelé
  par `readWord`/`writeWord` et à chaque arbitrage, à sa position réelle ;
  `Scheduler::addStolenCycles` dispatche (`syncTo`) ; `Scheduler::runTo` est ré-entrant par le
  garde `FiringGuard` sur `firingDue_`, comme `CycInt_Process` (`cycInt.h:85-88`). Retard max
  d'IRQ timer 265 → 132 (Lethal Xcess, `megast`) ; `machine=st` bit-identique.
- **[BL5] Datation des blits** · clos le 2026-10-19 — reprise PRE_START pendant
  l'instruction, callbacks de début/fin de cycle bus, exclusion de l'accès initiateur,
  recouvrement des cycles CPU internes jusqu'au prochain accès (hooks Moira par cycle bus, ≙
  `Blitter_Check_Simultaneous_CPU`, `blitter.c:1641` ; crédit CPU sérialisé en v49) ; GPU_DONE
  émis après restitution du bus ; alignement RAM avant `SYNC(2)` sur l'adresse réelle de chaque
  mot ; HOG par le PRE_START et le recouvrement communs. Dix sondes blitter au pin : fin
  +4 cycles, IRQ +2 en ROM / +4 en RAM, compte CPU identique ; `blitter_timer` : 68 → 0 px
  (0/114 816), promu en oracle Hatari reproductible. Les anciens essais qui ajoutaient un simple
  délai au chemin synchrone ne réfutent pas ce port ; les estimations et réfutations du
  2026-08-26 sont historiques ([CHANGELOG de la 0.6](archive/CHANGELOG_0.6.md)).
- **BL-GPIP3 : GPU_DONE jamais réarmée haute** · moyenne · 2026-06-15 — `Blitter::start`
  dé-asserte la ligne à chaque (re)démarrage (≙ `Blitter_Start`, `blitter.c:895`),
  `Blitter::finishTransfer` (`Blitter.cpp`) la rabaisse.
- **Masquage des incréments et adresses à l'écriture** · basse · 2026-07-07 — `&0xFFFE`
  (`blitter.c:1229`) et `&0x00FFFFFE` (`Blitter_SourceAddr_WriteLong`, `blitter.c:1254`) :
  `regWriteMask` masque les octets faibles `$FF8A21/23/2F/31/27/35` et les octets forts
  `$FF8A24/32`. Un incrément impair dérivait.
- **Défaut « 63 accès » remis à zéro à chaque PRE_START** · basse · 2026-07-07 —
  `busCountError_` (≙ `Blitter_HOG_CPU_BusCountError = 0`, `blitter.c:1457`).
- **Suspension au milieu d'un mot** · basse · 2026-07-07 — la tranche non-hog rend le bus au
  64ᵉ accès même entre deux accès d'un mot (≙ `BLITTER_CONTINUE_LATER_IF_MAX_BUS_REACHED`),
  état du mot (`haveSrc_`/`haveDst_`/`fetchSrc_`/`dstWord_` ≙ `BlitterState`) persistant entre
  tranches. Sans sauver les drapeaux, la reprise refaisait la lecture source (6 px verts au
  bord des icônes GEM).
- **Part CPU non-hog = 64 accès bus réels** · basse · 2026-07-07 — comptés par les callbacks
  mémoire de Moira (`bus_.blitterCountCpu` → `Blitter::noteCpuBusAccess`, `Blitter.cpp`),
  le 64ᵉ arme PRE_START et date la tranche à +4 cycles (≙ `BLITTER_PHASE_COUNT_CPU_BUS` /
  `Blitter_HOG_CPU_mem_access_after`, modèle CE de l'oracle) ; l'ancien forfait de 256 cycles
  facturait le CPU même sans accès.
- **Reset à chaud** · 2026-10-19, remplacé le 2026-10-22 — le modèle calqué sur `Blitter_Reset`
  (RAM halftone et pipeline source conservés, transfert annulé, commandes remises à zéro) a cédé
  à celui de la netlist : seuls BUSY et HOG retombent (Écarts voulus, « Registres d'après la
  netlist 4051/4082 »). Initialisation froide déterministe NeoST, sans mesure de la valeur
  matérielle à la mise sous tension.
- **Attente du CPU facturée aux accès du blitter** · 2026-11-03 — lot DHS (§ 2).
- **Blit sur zone fautive** · 2026-07-07 — il lisait `$FF` par le dispatch CPU ; il passe par le
  modèle DMA (`Blitter::readWord`, lecture `$0000`, ligne « Concordant »).

- **`Blitter::reset` relâche GPU_DONE** · 2026-10-22 (lot de l'IKBD calé sur la ROM 6301) — pas de blit fantôme après un
  reset à chaud en plein blit.

### Blitter — faux positifs

- **BL-MST** (5ᵉ passe) — `IoMem_FixVoidAccessForMegaST` (`ioMem.c:172-196`) dé-faute
  `$FF8A3E/3F` sur Mega ST aussi : carte de fautes identique.
- **Hits du cache Mega STE comptés comme accès bus** — Hatari les compte aussi
  (`m68000.c:1444-1676`).
- **PRE_START « 4 + 4 contre 4 »** (cartographie 2026-07-08) — artefact de point de référence :
  les deux chemins d'Hatari convergent vers fin d'accès + 4 ; NeoST rend fin d'accès + 2 sur
  les deux, sans asymétrie.
- **HOP/LOP et bit 4 du contrôle masqués à l'exécution seulement** — masqués à l'écriture.

---
## 9. SCC Z85C30 et SCU (Mega STE) — `Scc.cpp`, `Scu.hpp` ↔ `scc.c`, `scu_vme.c`

**Concordant** : cœur registre et IRQ (RR/WR, `updateRR0/RR2/RR3`, priorité et IUS, IACK
VIS/NV, resets matériel et canal, IRQ niveau 5 gatée par le SCU). SCU : gating des IRQ
(masques Sys/Vme), MFP6/SCC5 sur VmeIntMask, niveaux 4/2/1, IRQ niveau 5 vectorisée, décodage
des adresses impaires. Référence matérielle : Zilog UM0109 (UM010902-0609) ; MAME
`z80scc.cpp` en appui.

Faux positifs : aucun.

### SCC et SCU — écarts ouverts

- **[SC4] Accès aux masques SCU (`$FF8E01`/`$FF8E0D`)** · assumé · basse — chez Hatari, lire
  ou écrire un masque purge toutes les IRQ SCU pendantes (`scu_vme.c:202-221,351-369`) ; dans
  NeoST le modèle « sources vivantes » (`Scu::syncState` repeuple les pendings à chaque
  `updateIpl`, `Cpu68k.cpp`) les fait survivre. Observable seulement si un programme
  scrute `$FF8E01` avec une VBL/HBL en attente ; à retrancher si un étalon Mega STE l'expose.
  [B] Atari, « Design Specification for the TT Interrupt Controller (SCU) » (techpubs `PGSTREAM/TEXT/SCU.TXT` l. 141-143,
  SHA-256 `0648ebfa…`) : l'état est « Inverse of the actual state of the system interrupts taken before the mask gates »,
  sans purge décrite. [F] L'absence de purge est déduite de ce silence ; tranchée par une lecture de `$FF8E03` après un
  accès à `$FF8E01` sur Mega STE ou TT, IRQ en attente. Hatari : lignes lues `@ 36a8acf0`.
- **Routage LAN / Serial 2 par le bit 7 du port A du PSG** · ouvert · basse — non modélisé dans
  le cœur (`psg.c:423-426` → `scc.c:402-416`, cartographie du 2026-07-08) ; le port A n'y pilote
  que la sélection FDC et les lignes RS-232 du MFP. Seul le headless lit PA7, sur TT, pour ses
  captures de la voie A (`--scc-a-dump`, `TtLan.cpp` ;
  [trames SDLC sur le port LAN](TT_BRINGUP.md#trames-sdlc-sur-le-port-lan)). Reste-à-faire :
  `TODO.md` § 3.7, « SCC, restes ».
- **DPLL et série hôte réelle** · ouvert · basse — restent l'asservissement au signal, la détection physique
  d'abandon, l'auto-clear X21 et d'autres fonctions de WR7'. Sur la voie A du TT, le débit nominal de la DPLL
  et la FIFO de statut sont [émulés en SDLC](TT_BRINGUP.md#trames-sdlc-sur-le-port-lan). Reste-à-faire :
  `TODO.md` § 3.7, « SCC, restes ».

### SCC et SCU — écarts voulus (ne pas réaligner)

- **TxIP sur le vidage du tampon** · voulu [B] · basse · 2026-12-03 — [B] UM0109 p. 49-50 (NMOS/CMOS) : TxIP
  naît quand le tampon d'émission se vide, TxIE validé. Hatari `SCC_Update_RR3` (`scc.c @ 36a8acf0`) le
  recalcule comme un niveau : valider TxIE longtemps après une émission scrutée lève une IRQ.
  Test : `scc_tx_ip_edge_logic.cpp`.
- **Caractère nul de fin de BREAK** · voulu [B] · basse · 2026-11-12 — à la fin d'un BREAK bouclé, un
  caractère nul entre dans la FIFO ([B] Zilog UM0109 p. 58 et 98) ; absent chez Hatari.

- **All Sent toujours à 1 en synchrone et SDLC** · voulu [B] · basse · 2026-11-10 — UM010902-0609
  RR1 D0 p. 180 (« This bit is always set in synchronous and SDLC modes ») : `Scc::read8`
  (`Scc.cpp`) force ce bit quand WR4 D3-D2 = 00 ; en asynchrone il suit l'émetteur. Hatari
  `scc.c:1969,2003 @ f0736b24` le fait retomber dans tous les modes. Test :
  `tests/scc_async_logic.cpp`. WR4 D7-D6 en External Sync choisissent une variante de
  synchronisation, pas un multiplicateur (p. 150-151) : modélisé depuis le 2026-12-28 (`tests/scc_sync_logic.cpp`).
- **Pointeur de registre** · voulu [B] · basse · 2026-11-04 — seule une lecture du port de
  contrôle le remet à zéro (UM010902-0609 p. 28 et 30). Hatari (`scc.c:1644 @ f0736b24`) le
  remet à toute lecture.
- **[SC2] RR9 = image de RR13** · voulu [B] · basse · 2026-07-12 — NeoST rend `WR[13]`
  (`Scc::readControl`, `Scc.cpp`) ; Hatari rend `WR[9]` (`scc.c:1606-1610`, dont le commentaire « also returns
  RR13 » contredit le code). Un diff SCC contre l'oracle diffère à l'octet si un programme lit
  RR9.
- **[SC5] Miroirs RR6/RR7** · voulu [B] · basse · 2026-10-18 — choix FIFO par WR15 du canal
  adressé ; hors FIFO, RR6B lit RR2B et RR7B rend RR3B (= 0), sans dépendre du canal A ; vecteur
  actualisé, INTACK logiciel par le chemin RR2. UM0109 table Z85X30 p. 31-32, MAME
  `scc_register_read` (remappe RR6 avant `do_sccreg_rr2` FIFO désactivée). Hatari partageait le
  défaut. Sur le TT, RR6 et RR7 donnent aussi accès à la FIFO de statut SDLC de la voie A.
- **Priorité INTACK** · voulu [B] · 2026-10-19 — l'acquittement respecte la chaîne des IUS, y
  compris par lecture de RR2 (INTACK logiciel) : une source moins prioritaire déjà bloquée ne
  reçoit plus d'IUS fantôme, une source plus prioritaire reste acquittable (UM0109 p. 41-42) ;
  lecture vectorielle de polling inchangée. MAME `softRR2` partage le raccourci corrigé.
- **MIE et IUS** · voulu [B] · 2026-10-19 — désarmer WR9 D3 masque l'IRQ sans effacer les
  interruptions en service ; un acquittement pendant MIE = 0 ne crée aucun IUS ; Reset Highest
  IUS garde son effet (UM0109 p. 161, MAME). Corrige un raccourci encore présent chez Hatari.
- **Reset de canal : IP/IUS du seul canal visé** · voulu [B] · 2026-10-19 — RR3A conserve les
  IP de B lors d'un reset A ; les IUS du canal réinitialisé cessent de bloquer les autres ;
  FIFO, vecteur partagé et IUS de l'autre canal conservés (UM0109 p. 160, MAME
  `reset_interrupts`). Hatari a l'ancien raccourci RR3/IUS.
- **TX de 1 à 8 bits** · voulu [B] · 2026-10-18 — WR5 « cinq ou moins » décode la longueur
  depuis les bits hauts du TDR ; seuls les bits de données bas sont émis ; 6/7 bits masqués
  (UM0109 p. 153, tableau WR5 ; chargement TSR p. 114 ; v31). Hatari garde cinq bits fixes.
- **Sync Character Load Inhibit (WR3)** · voulu [B] · 2026-10-18 — l'octet égal à WR6 est
  retiré avant FIFO, overrun et IRQ, y compris en asynchrone ; SDLC exclu, ignoré en Bisync
  12 bits (WR10 D0) ; comparaison sur les huit bits du caractère (UM0109 p. 149). Hatari ne
  porte pas ce filtre ; MAME journalise seulement le bit.
- **[SC1] Caractères TX/RX cadencés** · voulu [B] · 2026-10-18 — WR4/WR3/WR5 font format et
  longueur, WR11 les horloges, le BRG le débit ; TDR et TSR distincts (IRQ TX au transfert,
  RR1 All Sent après vidage) ; réception hôte en file (256 octets, dernier rejeté si pleine),
  un caractère par échéance ; bouclages livrés à la fin TX ; FIFO RX matérielle de trois octets
  (UM0109 et MAME : erreurs par emplacement, débordement remplaçant le plus récent, modes
  premier/tous/spécial, verrouillage sur erreur, Error Reset) — au-delà du modèle mono-octet
  d'Hatari. Fractions directes (RTxC/TRxC, rapport CPU/horloge, v34) et BRG rationnelles
  (rapport exact PCLK/RTxC, WR12/13, WR4, sans arrondi du baud ; UM0109 p. 167-168, 172) ;
  source changée effective au caractère suivant, fraction réinitialisée, nouveau flux après
  silence ancré sur l'horloge vive ; gardes v35 élargies pour PCLK et les longues suspensions
  BREAK. NeoST : `Scc::serialPeriod` (`Scc.cpp`), `Scc::serialWriteByte` (`Scc.cpp`) ;
  Hatari `SCC_WriteDataReg`/`SCC_Process_TX`, qui tronque `CPUFreq/baud` avant le caractère.
  Horloge du bus indépendante du 8/16 MHz CPU. Phase sous-bit non modélisée, précision sous-bit
  de BREAK absente (reste en cycles).
- **[SC1b] Local Loopback et multiplexage** · voulu [B] — WR14 D4 à 1 sélectionne le
  bouclage interne (Zilog) ; il vaut 0 au reset matériel depuis le 2026-12-26 ([B] Zilog Z8530, sept. 1986, p. 3-9, et AMD
  07513D, p. 2-13 : le `$30` d'UM0109 p. 35 est contredit par son propre texte p. 171) ; TX livré à RX interne et au puits représentant TxD, RxD externe
  ignoré (UM0109 p. 69, MAME `write_rx`) ; bascule en cours de réception : caractère hôte
  interrompu invalidé, FIFO déjà complétée conservée ; la prise externe occupe le puits sans
  doubler la réception ; priorité Auto Echo préservée.
- **BRG et Zero Count** · voulu [B] · 2026-10-18 — `Scc::updateBrg` (`Scc.cpp`) et
  `Scc::onBrgEvent` (`Scc.cpp`) : sources PCLK/RTxC du Mega STE, TC WR12/13 et WR14 ; Zero
  Count précède le /2 et WR4 : (TC + 2)/source, retenue rationnelle, phase propre ; deux
  événements Scheduler ancrés ; RR0 ZC = pulse d'un cycle source, non latchée, forcée à zéro si
  WR15 ZC IE est coupé ; TC effectif au rechargement suivant (UM0109 p. 57/71/177, MAME
  `update_baudrate_timer`). Choix explicite : WR9 reset matériel et reset machine annulent les
  timers quand WR14 désactive le BRG (l'amont laisse un événement fantôme). **Horloge
  indépendante du CPU** : période sur la base bus 8 MHz ; Hatari utilise `CPU_Freq` (16 MHz fixe
  sur Mega STE) même quand `CPU_Freq_Emul` vaut 8 MHz, ce qui ralentit le BRG d'un facteur deux.
- **Réglages en vol sans casser l'écho RX** · voulu [B] · 2026-10-19 — WR14 D1..0 (source et
  enable du BRG), WR12/13 et la seule source TX (WR11 D4..3) ne corrompent plus l'écho RX qui
  utilise RTxC/TRxC directs ; les autres changements de WR11/WR14 et RX BRG/DPLL invalident
  (UM0109 p. 166-168, 172 ; multiplexeurs TX/RX séparés, DPLL sélectionnable côté TX sans moteur
  ajouté). Après arrêt et reprise du BRG, une trame déjà invalidée le reste jusqu'à son retrait ;
  le caractère suivant repart neuf. Durée abstraite de reprise, sans reconstruction bit à bit ;
  cadence BRG et Zero Count inchangées.
- **Stop RX indépendant de TX** · voulu [B] · 2026-10-19 — WR4 D3..2 ne choisit que les stops
  émis ; RX en vérifie toujours un (UM0109 p. 93, 151). Auto Echo huit bits sans parité accepte
  les trois choix de stops TX.
- **Priorité Auto Echo** · voulu [B] · 2026-10-19 — WR14 D3 déconnecte la sortie TSR avant les
  bouclages et le puits, le pipeline et l'IRQ fonctionnant (UM0109 p. 69-70, 172) ; D3 + D4
  garde l'exception DCD de p. 70 ; écho hôte huit bits sans parité livré après un stop RX
  abstrait ; trois états de trame sauvegardés en v40.
- **Auto Enables (WR3)** · voulu [B] · 2026-10-18 — CTS/DCD qualifient TX/RX, sauf en
  bouclage local et Auto Echo ; le TSR courant finit avant l'attente CTS ; DCD perd le seul
  caractère en cours ; RTS asynchrone actif jusqu'au dernier stop du TSR et du TDR (UM0109
  p. 95, 106, 149, 154 ; MAME `cts_w/tra_complete`) ; sortie physique sauvegardée en v29.
- **First / Error Reset, WR1 et verrou d'erreur, FIFO vide** · voulu [B] · 2026-10-19 —
  retirer le premier caractère en erreur efface son IP ; changer entre First/Special et
  Special Only conserve un verrou acquis ; IP/IRQ effacées au retrait du dernier caractère même
  si RR1 garde une erreur collante (UM0109 p. 47-48, 142, 146, 179 ; MAME).
- **Lectures étendues Z85C30** · voulu [B] · 2026-10-19 — WR7' D6 expose WR3/4/5/7'/10 via
  RR9/4/5/14/11 sans consommer la FIFO RX ni l'IRQ (UM0109 p. 157-158 ; l'en-tête de la table
  générale Z85X30 est ambigu sur WR15 D2, sans mesure ici) ; WR15 D0 ne sélectionne que les
  écritures WR7'.
- **RR8 et parité des formats courts** · voulu [B] · 2026-10-18 — bits inutilisés forcés à 1
  selon WR3 en asynchrone, à l'entrée de la FIFO (UM010904 p. 148) ; la parité reçue occupe le
  bit qui suit les données pour RX 5/6/7 bits, mémorisée au chargement du TSR et transmise par
  les boucles (WR4 p. 152). Aucune parité ni erreur inventée depuis un octet hôte.
- **External/Status, statuts selon le mode, fronts BREAK** · voulu [B] · 2026-10-18/19 —
  verrous WR15 indépendants du masque maître WR1 D0 (p. 56-57) ; Sync/Hunt forcé à zéro quand
  /SYNC sert à l'oscillateur ou en External Sync, BREAK nul en synchrone hors SDLC
  (p. 58-59) ; assertion et fin de BREAK conservées sous une autre cause External/Status
  (p. 58, v39 ; WR0 sert les polarités mémorisées, cycles répétés coalescés, sans compteur
  d'événements) ; Reset Tx Underrun/EOM (WR0 D7-D6), indépendant des commandes et pointeurs,
  efface aussi le statut brut en asynchrone si TX est actif (p. 175). TX coupé, seule l’image
  External/Status peut indiquer zéro et déclencher l’interruption (p. 141). Désactiver WR1 efface l'IP sans ouvrir les
  verrous ; le réactiver retrouve une condition mémorisée, y compris un Zero Count expiré.
- **SEND BREAK et TX Enable (WR5)** · voulu [B] · 2026-10-18 — suspension du TSR, TDR retenu,
  reprise du temps restant, aucun octet intact émis pour une trame interrompue (UM0109 p. 153,
  MAME `tra_callback/tra_complete`, v33) ; les caractères déjà finis avant une écriture BREAK
  tardive sont rattrapés ; indication RR0 BREAK bouclée immédiate ; WR5 bit 3 à 0 laisse finir
  la trame engagée, un TDR écrit pendant l'arrêt ne remplace pas le TSR actif et attend TX
  Enable et CTS (v32). Résolution au caractère, sans phase exacte du front de bit, ni erreur RX
  ni symbole corrompu inventés.
- **[SC3] `$FF8E07` (VME Interrupter) : registre propre, IRQ3 et IRQ1 logicielle** · voulu (défaut
  d'Hatari) · basse — [B] Atari, « Design Specification for the TT Interrupt Controller (SCU) » (techpubs `PGSTREAM/TEXT/SCU.TXT`
  l. 145-152, SHA-256 `0648ebfa…`) : `$FF8E07` est un registre propre, et le bit 0
  de `$FF8E05` lève l'IRQ1. NeoST rend `vmeInterrupter` (`Scu.hpp`) ; Hatari rend `SCU.SysInterrupter`
  (copier-coller, [D] `scu_vme.c:282-286 @ 36a8acf0`). IRQ3 de `$FF8E07` sur Mega STE (2026-12-26) : [B] schéma Mega STE
  rév. 2 f. 8, même boucle que sur TT ; Hatari l'ignore (`scu_vme.c:288-306 @ 36a8acf0`).
- **CTS et DCD sans câble, horloge /TRxCA** · voulu · 2026-12-26 — au repos sans appareil ([B] récepteur 1489 ouvert, SN75189 SLLS095D
  p. 4 ; schémas Mega STE f. 10, TT f. 9, Falcon rév. L f. 10), assertés chez Hatari (`scc.c:811,837 @ f0736b24`). /TRxCA (LCLK) vient du
  LAN, donc sans horloge ici, TT compris ; Hatari la replie sur BCLK (`scc.c:1001-1006 @ f0736b24`).
- **SCU : bits 0 câblés et GPR1 à 0** · voulu · 2026-12-30 — [B] spécification du SCU : bit 0 des masques et de `$FF8E0F` à 0, bit 0 de
  `$FF8E03` à 1. GPR1 vaut 0 à la mise sous tension ; [C] TOS 3.06 (`$E00230`) y pose lui-même le bit 0. Hatari relit l'octet tel quel
  et part de `$01` (`scu_vme.c:136` @ `36a8acf0`).
- **SCU gardé au bouton reset** · voulu · 2026-12-27 — la seule entrée de remise à zéro du SCU est XPOR, la mise sous
  tension ([B] spécification du SCU, techpubs ; schémas TT f. 1 et 6, Mega STE f. 2 et 8 ; brouillon « TT Spec » du
  31 mars 1989, § 2.5). Masques et GPR survivent donc au bouton, et le TOS les reprogramme. Hatari efface les
  masques à chaque reset (`SCU_Reset`, `scu_vme.c @ 36a8acf0`), comme le dit le *TT030 Hardware Reference Manual*
  de juin 1990 § II.5, que sa propre table § V contredit.

### SCC et SCU — refermés

- **Horloges de la voie B du SCC du TT** · moyenne · 2026-12-05 — NeoST suivait le *TT030
  Hardware Reference Manual* § III.3 (/RTxCB à 2,4576 MHz, /TRxCB sur le Timer C du MFP-TT) ;
  il suit désormais le schéma C301762-001 f. 9 (/RTxCB = TCCLK, /TRxCB = BCLK), comme
  Hatari `scc.c:52-53, 965-1009 @ 36a8acf0` (`Scc::rtxcClock/trxcClock`). La fréquence de TCCLK
  est la période de sortie du Timer C, BRG compris (`brgSourceDiv`, état v84). [C] Pilote
  Linux/m68k `atari_SCC.c` (linux-2.2.26, `bdtab_TTChB`). /TRxCA : écart voulu « CTS et DCD sans
  câble, horloge /TRxCA ».
- **No-Vector à l'IACK** · moyenne · 2026-06-15 — sur IACK niveau 5 avec WR9 NV armé
  (`Scc::processIack`, `Scc.cpp`, rend −1), NeoST rendait l'auto-vecteur 29 au lieu du
  vecteur parasite 24 (`$60`) d'Hatari (`iack_cycle` : `vector < 0 → 24`) ; `Cpu68k.cpp` rend
  24. La branche MFP était déjà conforme.
- **SCU jamais réinitialisé** · haute · 2026-06-15 — `Scu::reset` appelé par `Machine::hardReset`. État actuel (mise
  sous tension seule, GPR1 et GPR2 à 0) : écarts voulus « SCU gardé au bouton reset » et « SCU : bits 0 câblés et
  GPR1 à 0 ».

---

## 10. RTC RP5C15 (Mega ST, Mega STE) — `Rtc.cpp` ↔ `rtc.c`

**Concordant** : 16 registres, banque AM/PM, mode, adresses impaires, sonde du TOS aux
adresses 2/3. Référence : Ricoh EK-086-9908.

Écarts ouverts, refermés, faux positifs : aucun.

### RTC — écarts voulus (ne pas réaligner)

- **RP5C15 sur Mega seulement** · voulu · basse — la puce n'existe que sur Mega ; Hatari
  l'expose sur toute ST/STE. [D] Hatari `ioMem.c:372-380 @ 36a8acf0` (« Disable real time clock on non-Mega machines ») :
  à cette révision Hatari rend `$FFFC21-$FFFC3F` vides sur ST et STE, l'écart décrit ici n'y est donc plus. Mega ST :
  [B] schéma C100166 rév. 9 (« MEGA ST 4 », Atari Japan) f. 3, p. 5 du PDF (SHA-256 `40e9e827…`) : U25 = RP5C15.
- **Attente de l'horloge E** · voulu [B] · basse — un accès à l'horloge est un cycle `/VPA`, au même coût que l'ACIA.
  Mega STE : vecteurs de test d'Atari pour le 4081 (`COMB.PRN`, `$FFFC20` : `/RTCCS` = 0, `/VPA` = 0, `/DTACK` = 1).
  Mega ST : schéma C100166 rév. 9 f. 1, la PAL U37 reçoit `/VMA` et ne rend pas `/DTACK`. Hatari n'ajoute rien.
- **TEST/RESET en écriture seule** · voulu [B] · basse — Ricoh EK-086-9908 p. 7 réserve Eh/Fh à
  l'écriture : les commandes ne sont plus relues (zéro selon MAME, sans affirmation sur les
  bits flottants du bus réel) ; actions RESET conservées ; anciens octets d'archive gardés
  (layout v44).
- **Banques et contrôles** · voulu [B] — deux banques, alarmes indépendantes, RESET, ADJ,
  12/24 h et compteur bissextile (p. 6-7) ; chiffres conservés sans conversion implicite à
  l'écriture du sélecteur ; API DateTime en 24 h. TIMER EN bas garde une retenue du diviseur,
  délivrée à la reprise sans rattrapage multiple (phase sous-seconde continue, p. 7). Annulation
  du diviseur/ADJ par RESET déduite du reset des étages, non mesurée [F]. CLKOUT/ALARM et modes
  TEST non émulés.
- **Temps émulé (cycles) plutôt que `localtime()`** · assumé — déterminisme headless ; le
  rattrapage conserve les durées au-delà de 90 000 s, sans boucle seconde par seconde.

---

## 11. FPU MC68881 (Mega STE) — `Fpu.cpp`, `SoftFloatX80.hpp`, `SoftFloatFpsp.hpp`, `SoftFloatDecimal.hpp` ↔ `fpp.c`, `softfloat/`

**Concordant** : cœur softfloat add/sub/mul/div/sqrt/rem/mod/roundToInt, vecteurs
d'exception et priorités, prédicats FBcc/FScc, valeurs des constantes FMOVECR, FCMP/FTST,
octet quotient de FMOD/FREM, FSAVE/FRESTORE (idle `$1F18`/null), FSGLMUL/FSGLDIV, FSCALE,
FMOD, octet AEXC. Transcendantes calculées par le port de `softfloat_fpsp.c`
(`src/io/SoftFloatFpsp.hpp`, 2026-10-20) bit à bit comme Hatari. Bancs contre les vraies
fonctions d'Hatari compilées et comptes d'oracles : [FPU MC68881](IMPLEMENTED.md#fpu-mc68881)
(`tools/run_fpu_oracles.py`). Socket vide → « not found » : hors périmètre.

Écarts ouverts, faux positifs : aucun.

### FPU — écarts voulus (ne pas réaligner)

- **[B11 (6ᵉ p.)] SNaN double** · voulu · basse — NeoST livre SNAN (plus proche du 68881 : [B] *MC68881/MC68882 User's Manual*,
  Motorola, 1987, § 4.5.4.2 p. 4-13, SHA-256 `4d3f9029…`, « the SNAN bit is set in the FPSR EXC byte ») ;
  Hatari lève OPERR à la conversion.
- **Sortie P d'un étendu non canonique** · assumé · basse — OPERR + NaN, pour éviter les
  décalages indéfinis du source décimal amont. Le k dynamique reste fixé à 17 (Dn inaccessible
  par le dialogue périphérique actuel). Les offsets $40-$7F du banc décimal exercent la
  fonction ROM par CIR ; le décodeur CPU d'Hatari les refuse en F-line, non simulé.
- **Limites communes aux deux** · [F] — algorithmes FPSP du 68040, pas le microcode CORDIC du
  68881 (dernier bit non garanti sur silicium) ; « zéro » non normalisé après underflow en
  simple ou double (`3F81:0…0`, traité Z), probablement un vrai ±0 sur 68881.

- **Opérandes « unnormal » du 68881** · voulu · 2026-12-26 — normalisés avant l'opération ([B] MC68881/82 UM
  § 3.5.1) ; Hatari les traite en encodage invalide.

### FPU — refermés

- **Propagation des NaN** · élevée · 2026-06-15 — `propagateNaN`/`propagateNaN1`
  (`SoftFloatX80.hpp`) rendent l'opérande NaN réel quiété (≙ `SOFTFLOAT_68K`,
  `softfloat-specialize.h:321-365`), au lieu d'un NaN par défaut.
- **SNaN levait OPERR au lieu de SNAN** · élevée · 2026-06-15 — drapeau `flag_signaling`
  distinct replié par `Fpu::sfFold` (`Fpu.cpp`) en `EXC_SNAN`/vecteur 54 ; `flag_invalid`
  reste OPERR/vecteur 52 (≙ `fpp.c:88-89`).
- **Masques FPCR/FPSR** · basse · 2026-06-15 — bits réservés forcés à 0 au chargement
  (`fpcr_ & 0xFFF0`, `fpsr_ & 0x0FFFFFF8`, `Fpu.cpp:582`).
- **FSGLMUL, FSCALE ∞/NaN, octet AEXC, FMOVECR INEX2 et arrondi** · 2026-06-15 — entrées
  tronquées à 24 bits ; FSCALE : NaN propagé, ∞ → OPERR + NaN ; UNFL accumulé seulement si
  INEXACT, INEX sur INEX2 ou OVFL ; table `fpp_cr` portée (`inex`, `rnd[4]` par mode).
- **[M3 (6ᵉ p.)] `normalizeSubnormal`** · 2026-07-31 (`7a9e03b`) — convention 68881 (`−sc`,
  bit entier explicite, branche `SOFTFLOAT_68K` de `softfloat.c:1061-1065`) au lieu du x87 :
  supprime le ×2 sur FADD/FSUB/FMUL/FDIV/FSQRT/FREM/FMOD/FGETEXP/FGETMAN/FSCALE ; fuzz
  différentiel : 0 écart.
- **FSCALE, extraction de n** · 2026-07-12 — exact jusqu'à ±131 071 puis saturation
  −$6001/$E000 (≙ `floatx80_scale`).
- **±∞ décodé en S/D** · 2026-07-12 — mantisse 0 (`floatx80_default_infinity_low`).
- **Précision des unaires et décimal empaqueté** · 2026-10-18 — FMOVE/FABS/FNEG appliquent la
  précision du FPCR avec sa plage d'exposant ; FMOVECR garde l'exposant étendu et porte
  `fpp_cr_undef`, ajustements et CC ; décimal P par `SoftFloatDecimal.hpp` sans libc flottante,
  dans les deux sens, k ≤ 0, INEX1 entrant et INEX2 sortant ; `completeInput` conserve les
  exceptions de conversion. Arrondis de conversion sortante (L/W/B/S/D) le 2026-09-02.
- **FINTRZ, exceptions d'arrondi** · 2026-10-18 — le statut local qui force l'arrondi vers zéro
  est fusionné dans le statut principal avant FPSR et CIR ; INEX2 et SNAN ne se perdent plus
  (354 échecs avec le défaut rétabli ; mini-ROM : groupes 53 et 54).

---

## 12. CPU 68000 et intégration — `Cpu68k.cpp`, `extern/moira` ↔ `cpu/newcpu.c`, `gencpu.c`, `hatari-glue.c`

**Concordant** : trame de bus error et d'address error (groupe 0), double faute → HALT
(seconde faute, SSP impair), vectorisation de l'IACK MFP niveau 6, auto-vecteurs VBL/HBL et
effacement du pending, reset SSP/PC par la ROM, gating IPL (priorité MFP > VBL > HBL ; SCU sur
Mega STE), STOP, wait-states PSG/MFP/ACIA/bus et E-clock, Mega STE 16 MHz (créneau bus et
cache), instruction RESET (≙ `customreset`, `hatari-glue.c:49-77`, par le crochet Moira ;
`Bus::peripheralReset`, `Bus.cpp`), sauf le blitter : § 8, « L'instruction RESET coupe un
blit ». Patches vendorisés audités le 2026-08-13 contre l'amont
(`extern/moira/NEOST_VENDOR.md` : diff intégral, 5 fichiers modifiés, tous les hunks
documentés, aucun écart accidentel).

Écarts ouverts, faux positifs : aucun.

### CPU — écarts voulus (ne pas réaligner)

- **STOP : IRQ pendante prise à STOP+8, STOP en 4 cycles** · voulu [D-RTL] · 2026-10-22,
  2026-11-03 — le 68000 teste l'interruption AVANT d'écrire le masque et ré-itère STOP 4 cycles
  plus tard (fx68k `rInterrupt`/`pswI` au même T3, nanomots 0x3A2/0x327 ; Hatari gencpu
  `checkint()` avant `regs.sr = sr`) ; patch vendor `Moira::stopGraceUntil`. Plus de cycle de
  préfetch pendant STOP (4(0/0)), prise quantifiée sur l'itération de 4 cycles. Les 4 cycles
  perdus au retrait du préfetch (2026-10-22) sont rétablis le 2026-11-03 : IRQ pendante au même
  cycle qu'Hatari et fx68k. Sonde cartouche sur la chaîne Timer B → handler → stop → HBL de
  Super Hang-On (3 997 chaînes) : NeoST = Hatari segment par segment.
- **Durée de l'IACK MFP : 12 cycles** · assumé — `g_iackMfp` (`Cpu68k.cpp`, défaut 12,
  `NEOST_IACK_MFP`) ; le bloc d'IACK de niveau 6 vaut `cpuTicks(cpuMul, g_iackMfp) + 4`, soit 16
  cycles CPU à 8 MHz et 28 à 16 MHz. **Ne pas remonter à 16 pour égaler Hatari** : montée de 12
  à 16 le 2026-08-06 pour égaler Hatari sur Super Hang-On (chaîne fixe Hatari 144 cycles, NeoST
  140), elle compensait en fait le défaut STOP+4 de Moira ; revenue à 12 le 2026-10-22. Les
  étalons `blankline_blank_st`, `blankline_node_late_st`, `nocooper` et les sondes
  `fdc_read/write`, verts avec 16, ne mesuraient pas l'IACK : ils masquaient la fenêtre de
  blank GLUE (§ 2) et une fin de commande WD1772 à −6 cycles (deux artefacts d'Hatari,
  tolérance 8). Mesure qui trancherait : `TODO.md` § 9, « Latence IACK MFP ».
- **Dispatch des événements échus au point d'IACK** · conforme (`NEOST_IACK_SYNC`, défaut ON)
  · 2026-08-07 — port du `CycInt_Process()` + `MFP_UpdateIRQ_All` d'Hatari juste avant la
  séquence d'IACK (`newcpu.c:2938-2946` branche MFP, `:2998-3003` branche vidéo) ; un événement
  est échu à 5,7-7 % des IACK. Le `syncTo` est précédé du rebase du quantum
  (`Cpu68k::rebaseQuantumAndSync`, `Cpu68k.cpp`) : sans lui, le temps du quantum est
  facturé deux fois (raster décalé de ~16 cycles). Règle : tout dispatch déclenché depuis un
  crochet Moira rebase.

- **Mega STE à 16 MHz : ROM, cartouche et E/S** · voulu · 2026-12-26 — huit cycles CPU par accès, le bus restant à 8 MHz
  ([A] rapporté : [GEMBench 6 d'exxos](HARDWARE_SOURCES.md#gembench-6--les-machines-dorigine-dexxos), 26 temps à
  1,1 % près ; `tools/run_gembench.py`). Hatari @ f0736b24 en compte quatre (`m68000.c:1470`, banques `FAST`) et lit la
  ROM 41 % trop vite.

### CPU — refermés

- **Saut STOP hors de la grille paire** · refermé · haute · 2026-11-12 — NeoST saute à l'événement
  suivant au lieu de rejouer STOP par pas de 4 comme Hatari (`gencpu.c:7018 @ f0736b24`) ; le saut
  pouvait poser l'horloge sur un cycle impair (échéance du Timer D) et décaler l'IACK de 4 cycles :
  trames isolées dans Closure. Le saut garde maintenant la parité du 68000 ([B] M68000UM Rev 8 § 8),
  ce qui égale Hatari sur Closure (écriture ligne 33 au cycle 468 sur toutes les trames). Garde :
  `tools/run_closure_intro_guard.py`.

- **[CPU2] Phase mi-accès à 16 MHz** · requalifié le 2026-11-12 — `chipWait16` n'avait pas reçu
  la correction de phase mi-accès `(c − 2)` appliquée à `chipWait8` le 2026-07-02 ; il n'existe plus :
  l'accès Mega STE 16 MHz passe par `readMste16Mhz`/`writeMste16Mhz`, dont la
  [qualification du 2026-10-19](HATARI_MEGASTE_AUDIT.md#blitter-et-irq-megaste--contrôle-des-domaines-dhorloge)
  couvre la phase. Le résidu 16 MHz est celui du blitter et des IRQ (§ 8).
- **[CPU3] Échantillon IPL différé non sérialisé** · 2026-10-20 — en mode `g_iplFetch`
  (`NEOST_IPLFETCH=1`, opt-in), l'échantillon armé au save était perdu au load (IRQ reconnue
  une frontière trop tard) ; `iplDeferred` dans l'état CPU (après `iplDelay2`), refusé au chargement hors [-1,7] ; format v50.
- **[CPU4] DIVU/DIVS : préfetch après les cycles internes** · 2026-10-20 — jusqu'à 4 cycles
  d'écart par DIV en RAM sous `NEOST_RAM_SLOT` ; correctif du fork (`e4da365`) perdu à la
  vendorisation, rétabli par le port de l'amont `f90fc50` (≙ `op_80c0_13_ff`) ; sonde
  `cpu_div_ram` : 0 cycle sur 46 intervalles.
- **[CPU5] `#,SR`, `#,CCR` et MOVE to CCR** · 2026-10-20 — ANDI/ORI/EORI #,SR et #,CCR et MOVE to
  CCR rechargent les deux mots de préfetch après l'écriture de SR/CCR (`fullPrefetch`, comme
  MOVE to SR le 2026-10-19), en 68000 seulement (microcode `003c`/`023c`/`0a3c`,
  `007c`/`027c`/`0a7c`, `44c0..44fc` ; ≙ `op_027c_13_ff`) ; accès pc0+4, pc0+4, pc0+6, relecture
  en espace PROGRAMME après le changement de SR (un `ANDI #$DFFF,SR` en `$7FA` prend la bus
  error sur `$7FE` en mode utilisateur) ; durées inchangées.
- **Faute levée hors instruction** · 2026-10-20 — `Cpu68k::triggerBusError`
  (`Cpu68k.cpp`) appelé hors de `moira->execute()` (`--dump-at`, débogueur) ne lève plus
  `moira::BusError` et ne pose ni `inBusError` ni `faultValid` ; seuils `NEOST_IPLFETCH4/2`
  recalculés au chargement. Le crash « BusError hors execute() via GEMDOS HD » a été corrigé le
  2026-08-13 (primitives non fautives).
- **Réveil de STOP au grain 2 contre 4 cycles** · 2026-10-22 — quantifié (ci-dessus).

### Verrous du cœur : verdicts

L'inventaire des verrous `NEOST_*` est `tools/env_locks.json` (garde
`tools/check_env_locks.py`). Verdicts face à Hatari, à ne pas refaire :

- `NEOST_RAISE_WINDOW` (différé d'`ipl_fetch` à la frontière) — mesuré : Hatari CE committe
  sans différé, K > 0 sur-diffère ; défaut 0.
- `NEOST_PIN_ARM` — réfuté (double prise HBL sur Super Hang-On, 2026-07-02). À relire : cette réfutation portait sur
  le pré-armement d'alors ; le code donne aujourd'hui un défaut 3 (`src/core/Cpu68k.cpp`, `g_pinArmMask`), actif
  seulement sur STE à 8 MHz (`pinsAtCycle`).
- `NEOST_RAM_SLOT` et `NEOST_IACK` — défaut ON depuis le 2026-06-17 (`Cpu68k.cpp`) : ensemble, ils donnent au
  faisceau la dérive d'Hatari (+78 cycles par ligne au banc `tools/make_respulse_test.py`) ; RAM_SLOT seul +64, IACK
  seul verrouillé. `NEOST_RAM_SLOT` fait converger 14 boucles sur 14 du banc `tools/make_cycle_bench.py` (2 sur 14
  sans). → [Mesures RAM_SLOT, E-clock, offsets](MOIRA_WINUAE_CONVERGENCE.md#3-mesures-du-2026-06-1617--ram_slot-e-clock-offsets)
- `NEOST_IACK_AT` — défaut ON depuis le 2026-07-02 : E-clock et bloc occupé au point d'IACK réel (hooks
  `iackSyncBefore/After`), l'ancien chemin `willInterrupt` sur-comptait de +8 cycles.
- `NEOST_RAISE_COMMIT` — défaut 3 (HBL et VBL) depuis le 2026-07-02, `NEOST_MFP_EXACT` — défaut 3.
- `NEOST_VC_WAIT` — redondant avec `NEOST_RAM_SLOT`.
- `NEOST_IPLFETCH` (≙ `ipl_fetch_next`) — candidat de refonte, non validé en jeu.
- `NEOST_SYNC_DISPATCH` (modèle sync-driven) — supprimé le 2026-08-28 (deadlock Enchanted
  Land, `blitter_timer` à 245 px).
- Sondes, inertes sans leur variable : `NEOST_IACK_DISP=1` (fréquence des IACK où un événement
  était échu) et `NEOST_QDELTA_DIAG=<seuil>` (non-régression de [BL3], § 8 : 40 en régime
  normal, l'escalier 136, 272, … 1 088 est le défaut) →
  [Sondes audio et base de temps](../DEV.md#sondes-audio-et-base-de-temps-neost_dmasnd_trace-neost_mw_trace-neost_qdelta_diag-neost_blit_trace).

---

## 13. GEMDOS HD — `GemdosHd.cpp` ↔ `gemdos.c`, `inffile.c`

**Concordant** : table d'interception (23 opcodes), Fopen/Fcreate/Fread/Fwrite/Fseek/Fattrib/
Fdatime/Frename/Fdelete, Dcreate/Ddelete/Dsetpath/Dgetpath/Dfree, handles et alias,
Pexec/LoadAndReloc/relocation, conversion des chemins, codes d'erreur et table errno → GEMDOS
(portage 1:1, audit du 2026-10-20), replis sur le TOS, partitions C..Z. Les symlinks d'un
montage sont suivis, même modèle de confiance qu'Hatari (2026-07-12).

Écarts ouverts, faux positifs : aucun.

### GEMDOS HD — écarts voulus (ne pas réaligner)

Tranchés par le vrai TOS exécuté (banc `tools/run_gemdos_ab.py`, TOS 1.04, 2.06, EmuTOS) et
[C] EmuTOS `proc.c @ 5679730f` ; Hatari [D] `gemdos.c`.

- **Gros fichiers hôtes** · contrat de la redirection · 2026-12-06 —
  [D] Hatari `src/gemdos.c:2392-2404,2581-2637 @ 36a8acf0` tronque le reste d'un fichier
  dans `Fread` et laisse `Fseek` placer dans D0 une position qui dépasse un résultat
  signé sur 32 bits. NeoST compare les longueurs avant conversion et refuse par `ERANGE`
  un déplacement dont la position ne peut pas être représentée. Le test porte sur le
  dossier hôte redirigé.
- **Détection des lecteurs d'un dossier hôte** · convention de montage · 2026-11-23 —
  NeoST réserve le montage multilettres aux sous-dossiers C..Z. Un fichier
  ordinaire d'une lettre fait partie d'un lecteur simple, comme un dossier à
  entrées cachées seules. [D] Hatari `gemdos.c:667-714 @ f0736b24` teste seulement
  les noms et peut ne monter aucun lecteur pour ces dossiers. Garde :
  `tests/gemdos_drive_mapping_logic.cpp`.
- **Fforce vers un handle du TOS sous redirection hôte** · voulu [C] · basse · 2026-11-12 — NeoST
  fait trancher le TOS (la cartouche lui relance l'appel, comme pour Pexec) et ne défait la
  redirection que s'il accepte ; un EIHNDL la laisse en place. Hatari `gemdos.c @ f0736b24` la
  défait avant la réponse du TOS. Preuve : [C] EmuTOS `fshand.c` ixforce @ 5679730f. Garde :
  `run_gemdos_ab.py` cas 0x130-0x13B.
- **Date des dossiers hôtes** · voulu [C] · basse · 2026-11-12 — Dcreate date le dossier à
  l'horloge du GEMDOS émulé ; la date du dossier contenant est rétablie après
  Fcreate/Dcreate/Ddelete/Fdelete/Frename, comme sur la FAT (la date d'un dossier est celle de son
  entrée dans le parent). Hatari laisse l'heure de l'hôte. Preuve : [C] EmuTOS `fsdir.c` xmkdir
  @ 5679730f. Garde : `run_gemdos_clock.py` 16/16. [F] Windows : `utime` de MinGW sur un dossier
  non vérifié.

- **Dossier courant par processus** · voulu [C] · 2026-11-11 — rangé par basepage, hérité du
  parent, oublié à Pterm ; Hatari le tient global (un enfant qui fait Dsetpath le change pour
  son parent). Lecteur courant lu dans `p_curdrv` (basepage + `$37`). « X:NOM » et « X: »
  partent du dossier courant de X ; Hatari part de la racine.
- **Redirections Fforce par processus** · voulu [C] · 2026-11-11 — tenues avec les dossiers de
  chaque basepage, recopiées à la naissance de l'enfant ([C] EmuTOS `proc.c init_pd_files`) ;
  Fforce(std, handle du TOS ou CON) et Fclose(std) les défont pour le seul appelant. Hatari :
  table globale. Héritage figé à la création : un enfant de Pexec 3 garde le dossier et les
  redirections de son parent à sa naissance (instantané dans `pexecBpCreated`, ou par les
  descripteurs mémoire pour un enfant chargé par le TOS).
- **Fdelete / Fcreate d'un fichier ouvert** · voulu [C] — par un autre processus → EACCDN,
  rien n'est détruit ; par le processus qui l'a ouvert → détruit, et son Fclose rend EINTRN
  (−65) ([C] EmuTOS `fsopnclo.c ixdel`). Hatari détruit et rend 0.
- **Fopen et Fdelete d'un dossier → EFILNF ; Frename entre lecteurs → ENSAME (−48)** · voulu
  [C] — ([C] EmuTOS `fsdir.c xrename`) ; Hatari rend EACCDN, l'errno de `rename` ou laisse le
  TOS. Fwrite sur un fichier ouvert en lecture refusé à l'ouverture.
- **Codes propres à EmuTOS (ROM « ETOS »)** · voulu [C] — Frename vers une destination
  existante → EACCDN avant tout contrôle de la source, Fattrib dans un dossier absent → EPTHNF,
  Fread de taille négative → 0 : le GEMDOS hôte parle comme la ROM qu'il remplace.
- **Dsetpath avec un joker → EPTHNF** · conforme [C] · 2026-11-11 — comme Hatari et le vrai
  GEMDOS (TOS 1.04, 1.62, 2.06 et EmuTOS ; `SUBD\*.*` comme `*.*`). Le retrait du masque ajouté
  le 2026-07-08 pour le bureau TOS 1.62 (`GemdosHd::gemChDir`, `GemdosHd.cpp`) est retiré :
  le bureau ouvre sans alerte les dossiers de A: et, lancé d'un sous-dossier, passe
  `C:\SUBD\`.
- **Séparateur final derrière un fichier (« F1.TXT\ », « F1.TXT\. »)** · voulu [C] · 2026-12-03 —
  Fopen, Fattrib et Fdelete → EFILNF (Fattrib EPTHNF sous EmuTOS), Fcreate, Frename et Dcreate →
  EPTHNF, rien n'est touché (TOS 1.04, 2.06 et EmuTOS, `run_gemdos_ab.py` cas 0x140-0x178).
  Hatari perd le séparateur : Fcreate tronque le fichier, Fdelete le détruit. De même Fcreate
  « SUBD\ », « . » ou « .. » → EPTHNF, Fsfirst « SUBD\ » → EFILNF, Frename vers un dossier
  absent → EPTHNF. Tests : `tests/gemdos_names_logic.cpp`.
- **Joker dans un nom à créer (Dcreate, Frename)** · voulu [C] · 2026-12-03 — EmuTOS refuse
  toujours (EACCDN) ; Atari TOS cherche le nom comme un masque et refuse dès qu'une entrée y
  répond, sinon crée ce nom (mêmes cas, 0x168-0x16F ; `GemdosHd::jokerTaken`). Hatari crée sans
  regarder.
- **Attributs caché, système, archive persistés** · extension — attributs natifs sous
  Windows, attribut étendu `user.neost.tosattr` sous macOS, Linux et Android, table de session
  sur le web. Hatari ne les garde pas.
- **Alias 8.3 `BASE~N.EXT`** · extension — quand deux noms hôtes se tronquent pareil ; Hatari
  masque le second.
- **Handles hôte en 88..127** · voulu [C] · 2026-11-11 — Hatari les place en 64..127, dans la
  plage des handles du TOS (0..80, [C] EmuTOS `bdos/fs.h`) ; NeoST commence au-dessus.
- **Pexec 0 sous TOS < 1.04** · voulu [C] — basepage et environnement donnés à l'enfant, comme
  le chargeur du TOS ; la cartouche rend l'environnement si le chargement échoue.
- **Date d'un fichier créé** · voulu [C] · 2026-11-12 — celle que tient le GEMDOS de la ROM
  (ses deux mots de date et d'heure en RAM, retrouvés par ses routines Tgetdate/Tgettime ;
  [C] désassemblage TOS 1.00 à 2.06 et EmuTOS, `GemdosHd::romGemdosClock`,
  `GemdosHd.cpp`) : date de la ROM sur un ST sans horloge, année « 2054 » de TOS 2.06 sur
  ST, Tsetdate/Tsettime de l'invité. Hatari laisse l'horloge de l'hôte. Banc
  `tools/run_gemdos_clock.py` (16 configurations ST/Mega/STE/Mega STE).
- **NeoST plus sûr qu'Hatari** · voulu · audit du 2026-10-20 — Fwrite de taille négative →
  ERANGE (Hatari : `STmem_check` déborde en uint32, `fwrite` d'environ 4 Go,
  `cpu/memory.c:604`) ; Pexec d'un PRG plus court que son en-tête, ou d'une table de relocation
  à 3 octets de la fin → EPLFMT (Hatari lit hors tampon, `gemdos.c:4422`, `:4479`) ; effacement
  du tas avec `p_hitpa` < fin du BSS borné (Hatari boucle ~4 Go, `:4466`) ; somme
  text+data+BSS en 64 bits (Hatari 32 bits, `:4410`). Restent propres aux émulateurs les
  contrôles ERANGE/EINTRN de leurs tampons.
- **Sauvegardes (A13)** · voulu (plus strict) · 2026-10-19 — contexte invité sérialisé en v48
  (handles, position, mode, basepage, Fforce, chemins, caches DTA et Pexec), selon la surface de
  `GemDOS_MemorySnapShot_Capture` ; fichier ouvert absent, modifié (taille, horodatage) ou
  inaccessible → refus du chargement complet, plutôt qu'avertissement ou handle perdu ; `wb+`
  jamais rejoué ; racines identiques et confinement vérifiés ; données hôtes non rembobinées.
- **Autostart `--auto`** · conforme, défaut d'Hatari non reproduit · 2026-10-24 — port
  d'`inffile.c` (`GemdosHd::setAutoStart`, `GemdosHd.cpp` ;
  `GemdosHd::createInfOverride`, `GemdosHd.cpp`) : INF virtuel servi au Fopen du bureau,
  cartouche système installée même sans dossier (`AUTOSTART_INTERCEPT`). `get_inf_file` d'Hatari
  garde `size = sizeof(INF intégré)` alors que `get_builtin_inf` vient d'insérer la ligne `#W`
  du lecteur de boot, et `write_inf_file` (`size-offset-1`, `inffile.c:998`) tronque la fin de
  l'INF de la longueur de cette ligne ; NeoST l'écrit en entier. Écarts assumés : nom de l'INF
  comparé sans lettre de lecteur (EmuTOS le préfixe du lecteur de boot, que NeoST ne force pas) ;
  pas de surcharge de résolution (`--tos-res`), la ligne `#E` recopiée telle quelle, sauf sur
  Falcon sous TOS 4 avec l'INF intégré : ses 2ᵉ, 5ᵉ et 6ᵉ valeurs prennent le mode de
  démarrage de la NVRAM (2026-12-04 ; Hatari garde la ST basse de son INF intégré, qui
  empêche un programme GEM en 640 points de démarrer).
- **Au banc, propres au montage** · assumé — ordre de listage, lecteur de boot et carte des
  lecteurs, Dfree, étiquette de volume, octets après le NUL d'un nom ; sous EmuTOS, Dgetpath
  d'un dossier courant détruit (pointeur pendant dans `xrmdir`, non reproduit).

### GEMDOS HD — refermés

- **Tampon ou nom dans le port cartouche** · 2026-10-20 — `$FA0000-$FBFFFF` était refusé
  (ERANGE ou repli TOS) ; Hatari l'accepte (banque ABFLAG_ROM). `GemdosHd::checkArea`
  (`GemdosHd.cpp`) l'admet en lecture, jamais en écriture ; quatre contrôles dans
  `--gemdos-selftest`.
- **`.` et `..` en sous-dossier** · 2026-10-19 — Fsfirst/Fsnext les exposent quand attributs et
  masque les incluent, comme Hatari et FAT ; aucun à la racine ; autres fichiers `.nom` filtrés.
- **Erreur de recherche** · 2026-10-19 — ENOENT reste une entrée à sauter, les autres erreurs
  `stat` remontent en EINTRN au lieu d'ENMFIL.
- **Correspondance « caractères invalides » (`only_invalid`)** · moyenne · 2026-06-15 —
  `GemdosHd::addPathComponent` (`GemdosHd.cpp`) fait deux passes comme Hatari (troncature
  `*`, puis caractères invalides `+` → `?`), un `?` « invalide » ne correspond qu'à un caractère
  invalide (`filenameInvalidChar` ≙ `Str_Filename_Invalid_Char`, `gemdos.c:1374-1396`).
- **Recomposition Unicode NFD → NFC (macOS)** · moyenne · 2026-09-02 —
  `Str_DecomposedToPrecomposedUtf8` (`str.c:726`) porté en `hostpath::precomposeUtf8`
  (`HostPath.cpp`, table des 53 couples), branché aux mêmes sites qu'Hatari (recherche
  d'entrée ≙ `gemdos.c:1201/1214`, listage Fsfirst ≙ `:3182`). Sans lui, un fichier NFD était
  introuvable sous sa forme précomposée (mutation sur APFS). Ni NeoST ni Hatari ne convertissent
  le jeu de caractères : le gain est la cohérence macOS ↔ Linux. Gardes : `selftest_logic`
  (13 cas) et `gemdos-selftest` (fichier réel).

---

## 14. TOS et configuration — `Machine.cpp` ↔ `tos.c`

Refermés, faux positifs : aucun.

### TOS — écarts ouverts

- **Collision de pile au démarrage de TOS 2.06** · ouvert · basse — les traces concordent sur
  1 190 instructions depuis `$E01240`, puis divergent à la VBL avant le changement de pile.
  Indépendante de Vroom. Étude :
  [TOS 2.06 : la VBL écrase le contexte sur la pile temporaire](CASE_STUDIES.md#tos-206--la-vbl-écrase-le-contexte-sur-la-pile-temporaire-2026-11-04) ;
  reste-à-faire : `TODO.md` § 4, « Collision de pile au démarrage de TOS 2.06 ».

### TOS — écarts voulus (ne pas réaligner)

- **Cartouche ROM : lecture courte refusée** · assumé · basse · 2026-11-12 — une image lue
  incomplètement est refusée, la cartouche précédente reste montée ; Hatari `cart.c @ f0736b24`
  juge la taille réellement lue. Son minimum de 40 octets ([D], arbitraire) n'est pas porté.
  Garde : selftest du port générique.

- **ROM TOS exécutée intacte** · voulu [C] · 2026-11-04 — les patchs de checksum, de boot DMA
  et les variables RAM préremplies d'Hatari ne sont pas portés (audit
  `tools/audit_tos_patches.py`, lecture par famille ci-dessous, « Patchs TOS d'Hatari : ce qu'ils
  contournent »). Contrôle de somme de TOS 2.06 : Hatari écrit un BRA en `$E007FA` (`tos.c:483
  @ f0736b24`, `TP_ALWAYS`) ; NeoST exécute la boucle ([C] TOS 2.06 UK, `$E015CC`-`$E015E2`),
  environ 170 trames de plus au démarrage en 4 Mo, mêmes périodes des deux côtés pour le test
  mémoire ; une comparaison datée vise la fin du test (`boot_tos206uk`).
- **TOS 2.05 sur un profil ST** · voulu [C] · 2026-11-04 — Hatari `tos.c:462-478,791
  @ f0736b24` modifie la ROM pour supprimer ses accès STE ; NeoST garde la ROM et
  `Machine::adjustMachineForTos` (`Machine.cpp`) choisit STE si le profil demandé est ST ou
  Mega ST (profils STE/Mega STE conservés). [C] TOS 2.05 FR `$E00096` : le son DMA est touché
  avant les vecteurs d'exception. Boot à 2 000 trames : bureau identique à Hatari STE sans
  patch, 0 px. (Rétrogradation en ST d'un TOS ≤ 1.04 sur STE/Mega STE, comme Hatari, aussi côté
  WASM depuis le 2026-08-07.)

### TOS — Patchs TOS d'Hatari : ce qu'ils contournent (audit du 2026-11-04)

Commandes de capture et d'audit (`tools/trace_tos206_boot.py`, `tools/audit_tos_patches.py`) et
règle `--patch-tos off` : [Patchs TOS : capturer le démarrage et auditer les ROM](HATARI_AUTOMATION.md#patchs-tos--capturer-le-démarrage-et-auditer-les-rom).

**[D] Référence : Hatari `f0736b24b32b0439300b52107ba6ab434469ec3c`,
`src/tos.c:69-114,443-503,759-824,1220-1253` et
`src/stMemory.c:228-306,367-390,478-500`.** Ces patchs ne sont pas tous des
compensations d'un défaut matériel émulé. Les transporter dans le cœur ferait
parfois disparaître un comportement authentique du logiciel.

| Patch / condition | Effet constaté ou code remplacé | Comment s'en passer dans NeoST |
|---|---|---|
| TOS 2.06, checksum, `TP_ALWAYS` | `$E007FA` : `2e3c0001` devient `60000098`, branchement vers `$E00894`. Le commentaire Hatari explique que les autres patchs invalident le checksum. Même sans autre patch ROM actif, celui-ci reste appliqué. | Charger les octets originaux et exécuter le contrôle. Ce patch ne protège ni GEMDOS ni sa pile ; il change surtout la chronologie du boot. |
| TOS 1.00–2.06, boot DMA, `TP_HDIMAGE_OFF` | Remplace l'appel de recherche du disque dur par deux NOP. Pour 2.06 : `$E00898`, appel de `$E0097A`. Condition effective : pas d'ACSI, pas d'IDE 0 **et `fast-boot on`**. | Laisser le TOS sonder le bus ACSI et expirer en l'absence de cible. `Fdc::writeAcsi` ne lève déjà pas d'IRQ pour une cible absente. Ne pas faire réussir artificiellement la détection. |
| TOS 1.02, souris grandes résolutions, `TP_ALWAYS` | UK : `$FD0030`, `ADDA.W D1,A1` devient `ADDA.L D1,A1` (`d2c1 → d3c1`). Appliqué même sans VDI étendu. | Émuler correctement les deux instructions et conserver le code original. Le patch corrige le logiciel pour les grandes résolutions VDI ; il ne démontre pas un défaut du 68000. |
| TOS 2.05 sur ST, `TP_ANTI_STE` | Supprime des accès son DMA, Microwire, joypads, compteur vidéo et densité disquette STE ; modifie aussi des branches. | `Machine::adjustMachineForTos` sélectionne désormais STE si ST/Mega ST a été demandé, en préservant STE/Mega STE. La trace FR diverge dès `CLR.W $FFFF8900` en `$E00096`, avant l'installation des vecteurs : écran uniforme. Le bureau est atteint après correction sans patch de ROM. Les branches conditionnelles Hatari sont inventoriées dans la source, pas exercées par l'audit natif STE ci-dessous. |
| Logo TOS 2.06, `TP_VDIRES` | Remplace le dessin du logo par une routine adaptée aux dimensions/plans VDI étendus. | Les modes vidéo ST/STE natifs exécutent la routine originale. Une résolution VDI virtuelle est une extension distincte, pas une correction du Shifter. |
| RAM de démarrage, `bPatchTos` | Même avec `fast-boot off`, Hatari préremplit `phystop` (`$42E`) et `memtop` (`$436`). Avec fast boot : signatures `memvalid/memval2/memval3`, configuration MMU, etc. | Laisser le TOS découvrir la RAM par le décodage MMU et produire ses propres variables. `--patch-tos off` est nécessaire en plus de `--fast-boot off` pour comparer cet état initial. |

Les patchs PMMU, 68040/060, RAM supplémentaire Falcon, Sparrow et ST-Book concernent
d'autres configurations. Leur présence dans Hatari ne constitue pas une liste
de corrections à appliquer au ST/STE 68000 de NeoST. L'override du pays des
EmuTOS multilingues est encore un autre chemin (`tos.c:1231-1243`), hors du test
des ROM Atari ci-dessous.

**Mesure reproductible, sans disque et sans écriture dans les ROM sources**
(`tools/audit_tos_patches.py`, sept ROM : TOS 1.00, 1.02, 1.04, 1.06, 1.62 UK, 2.05 FR, 2.06 UK).
Le débogueur relève ROM et RAM basse avant la première instruction du TOS dans
trois modes : patchs désactivés, patchs actifs sans fast boot, puis avec fast boot.
Le JSON conserve révision, commandes, empreintes et plages réellement différentes.
Résultat sur les sept ROM : **21 captures**, zéro différence ROM dans les sept
captures sans patch ; un octet différent pour 1.02 et trois pour 2.06 avec les
patchs par défaut ; quatre octets de plus avec fast boot pour chacune des sept ROM.
Les plages remplacées peuvent être plus grandes que le nombre d'octets différents.
Les empreintes des sources restent identiques après l'audit.

Sur le scénario TOS 2.06 STE 1 Mo, `diskA.st`, graine Hatari 4, SPACE à 100/300
tenu huit trames, le PC `$E01240` est atteint au cycle **55 796 504** sans patch,
contre **26 920 016** avec patch et sans fast boot. Les registres D3/D6 diffèrent
aussi. Ce delta de 28 876 488 cycles est celui du scénario complet, pas une
mesure isolée du coût de la routine checksum. Les deux parcours changent donc
les conditions temporelles de la collision GEMDOS ; aucun patch répertorié ne
répare directement cette collision. Voir
[TOS 2.06 : la VBL écrase le contexte sur la pile temporaire](CASE_STUDIES.md#tos-206--la-vbl-écrase-le-contexte-sur-la-pile-temporaire-2026-11-04)
dans `CASE_STUDIES.md`.

---

## 15. E/S : imprimante, joypads, joysticks — `Machine.cpp`, `StePads.hpp`, `JoystickInput.hpp` ↔ `psg.c`, `printer.c`

**Concordant** : StePads (multiplexage `$FF9202`, boutons et directions des pads A/B, DIP du
Mega STE `$BF`, paddles REALSTICK, crayon optique, bus errors octet/mot `$FF9200-23` ; sélection
JOYWE et écriture en bus error d'après la netlist, § 7), JoystickInput (mapping, ports), suivi
du front de strobe Centronics.

Écarts ouverts, faux positifs : aucun.

### E/S — écarts voulus (ne pas réaligner)

- **Rangées du pad sélectionnées ensemble** · 2026-12-03 — Hatari ne lit que la première
  rangée sélectionnée (chaîne else-if de `joy.c` @ 36a8acf0) ; NeoST met les interrupteurs
  des rangées en parallèle (`StePads::readButtonsDip`, `readDirections`), d'après « The
  Atari Enhanced Joystick Ports FAQ » v0.90 du 24 septembre 1996 (« Xav's Hint #2 » :
  `$FFF8` écrit, le bit 1 de `$FF9200` tombe pour A, B ou C). Document tiers rouvert le 2027-01-01
  (gamesx.com/controldata/ejp_faq.htm, sha256 293200d3…) : il écrit « should give », sans mesure. [F] tranché par JOYTEST sur
  un vrai STE, deux rangées sélectionnées ensemble.
- **Port B du PSG en sortie : l'adaptateur parallèle ne se lit pas** · 2026-12-03 — Hatari
  rend les joysticks de l'adaptateur quel que soit le bit 7 du registre 7 ; NeoST ne les
  rend que port B en entrée (`Machine::parallelPortRead`), comme relevé sur machine réelle
  par JOYTEST ([A] tiers : JOYTEST, S. Perez, `docs/fr/NOTES.md` (sha256 e1970cf9…), rouvert le 2027-01-01, github.com/stephane-perez/joystick-tester ;
  adaptateur du type Gauntlet II, machine non nommée).
- **Lecture de `$FF9202` puis de `$FF9200`** — la bascule JOYWE (§ 7) masque les boutons
  après une lecture de `$FF9202` ; le même relevé JOYTEST le constate sur un vrai STE
  ([A] tiers, même pièce : trois lectures par rangée sur STE réel, la troisième rend `$FFFF`), Hatari ne le fait pas.

### E/S — refermés

- **Joysticks « parallel port » sur les ports A/B du PSG** · très basse · 2026-12-02 —
  adaptateur quatre joueurs : directions sur le port B (joystick 3 = D4-D7, joystick 4 =
  D0-D3), tirs sur BUSY et STROBE (`Machine::setParallelJoysticks`, `parallelPortRead`) ;
  câblage confirmé sur machine réelle par JOYTEST ([A] tiers, même pièce qu'aux écarts voulus). Aucun titre joué.
- **Imprimante Centronics** · moyenne · 2026-06-15 — sur chaque front de strobe, l'octet du
  port B est capturé dans un fichier hôte (`Machine::setPrinterFile`, `Machine.hpp` ;
  `--printer FILE`) et BUSY (GPIP0) est asserté bas (≙ `psg.c:388-390`,
  `Printer_TransferByteTo` + `MFP_GPIP_Set_Line_Input LINE0 LOW`) ; sans fichier, rien. État
  actuel de BUSY (basse tant qu'une imprimante est branchée, depuis le 2026-12-08) :
  [Imprimante Centronics et Epson ESC/P](IMPLEMENTED.md#imprimante-centronics-et-epson-escp).

---

## 16. Extensions NeoST sans équivalent Hatari

Inactives par défaut et sans effet sur les étalons (réseau OFF pendant
`run_all.py --tier fast/full`) : ce ne sont pas des écarts à corriger.
→ [`docs/EXTENSIONS.md`](EXTENSIONS.md)

- **UltraSatan sur le bus ACSI** · extension · 2026-08-21 — `src/io/UltraSatan.*`,
  `Acsi::attachUltraSatan` (`Acsi.cpp`). Hatari n'émule qu'un disque ACSI générique ; les paquets
  ICD propres à l'UltraSatan ne sont routés que vers ses cibles, une cible ordinaire reste
  identique à `hdc.c`. →
  [UltraSatan](EXTENSIONS.md#ultrasatan--interface-sdmmc-sur-le-bus-acsi---ultrasatan-gui-hard-disks)
- **NetUSBee : ISP1160 USB sur le port cartouche** · extension · 2026-08-21, deux ports USB
  depuis le 2026-11-10 — `src/io/Isp1160.*`, `Bus::read8Slow` (`Bus.cpp`). Sans équivalent chez
  Hatari ; la moitié NE2000 est l'EtherNEC. Modèle, limites (ITL/isochrone non exécutés) et
  validation USB4TOS `098f002a` : [Modèle et limites](NETUSBEE.md#modèle-et-limites) ; latch
  `$FA0000`, dont la révision reste à mesurer sur une vraie carte :
  [NETUSBEE.md § Sources](NETUSBEE.md#sources-b-et-c).

---

## 17. Falcon030 — socle, 68040, DSP56001, Crossbar, IDE et NVRAM, SCSI, VIDEL

Profil Falcon030. Hatari se cite @ `a03cd7c3` (les fichiers Falcon y sont identiques à
l'épingle locale `36a8acf0`). Récit : [CHANGELOG de la 0.7](archive/CHANGELOG_0.7.md), 2026-12-04. Fichiers du socle, du DSP et de la
matrice : `Bus.cpp`, `Cpu68k.cpp`, `Mfp.cpp`, `Fdc.cpp`, `Dsp56001*.cpp`, `Crossbar.cpp` ↔
`ioMemTabFalcon.c`, `mfp.c`, `fdc.c`, `falcon/dsp*.c`, `falcon/crossbar.c` ; ceux des autres parties sont
dans leur titre.

**Écarts ouverts** : aucun ici ; le reste-à-faire du Falcon est dans `TODO.md` § 10.

### Écarts voulus — socle, bus, FDC (ne pas réaligner)

- **[FS1] CPU à 8 MHz au reset** · voulu [B] — `$FF8007` vaut 0 à froid, son seul bit 6 survit au reset ([D] [netlist](COMBEL_NETLIST.md#registres)) ; TOS passe
  ensuite à 16 MHz (`Bus::resetFalconIo`). [B] DevDoc 1992-10-01 Hardware.10 (PDF p. 21) et
  Toolkit v1.1 Hardware.10 : « CPUCLK Set to 8MHz at reset, then set to 16MHz by TOS ».
  Hatari relit le bit 0 d'après sa fréquence configurée (`ioMemTabFalcon.c:139-154`).
- **[FS2] GPIP3 = DSPINT du port DSP (1 sans appareil), sans le blitter ni la HREQ ; GPIP7 =
  SNDINT** · [B] — `Mfp::setFalconWiring`. [B] Service Guide C303062-001 § 2.3.3.2 ; schéma
  rév. L (C303007-001, 8/06/93, SHA-256 05c2d222…) f. 3 (p. PDF 157) : I3 ← DSPINT, rappel
  R148 ; f. 9 (p. 163) : DSPINT = broche 22 du connecteur DSP J9 ; f. 14 (p. 168) : HREQ →
  XMFPINT seul. [C] TOS 4.02/4.04 servent la HREQ par IVR et n'arment pas GPIP3. Depuis le
  2026-12-05, **même valeur que Hatari** (GPIP3 constant à 1, `mfp.c:2000-2013` @ `36a8acf0`).
  GPIP7 : même choix que Hatari, sauf TOS 2.07
  (Sparrow) où Hatari XORe encore le moniteur (`mfp.c:1930-1932`) — non repris, [F].
- **[FS3] HREQ sur le niveau 6, vecteur IVR, MFP avant DSP à l'IACK** · voulu [B] (ordre),
  [C] (GAL) — `Cpu68k.cpp` (IACK niveau 6). [B] schéma rév. L f. 3 : IEI du MC68901 tiré à
  la masse par R146, IACK direct, IEO → GAL U44 (f. 13) → XHACK du DSP (f. 14) ; [B] MC68901
  § 2.1.4.3-2.1.4.4 et fig. 7-6 : le MFP en tête de chaîne passe son vecteur s'il a une
  interruption, IEO ne descend que s'il n'en a pas. Hatari sert le DSP d'abord
  (`newcpu.c:2926-2932` @ `36a8acf0`) : **écart voulu depuis le 2026-12-05**. [C] Relevé
  JEDEC de la puce (`U44.JED`, terme L0040, XOR de la broche 22 = 0) : HACK actif bas =
  /XMFPINT · /XIACK · /XIEO_MFP, ce qui confirme l'ordre. [D] Le listing reconstruit par
  R. Czuba (1997, `U44.LCR`) omet la négation de IEOMFP.
- **[FS4] Lecture octet de `$FF8604-$FF860F` sans faute, écriture octet fautive** · [A]/[D] —
  `Fdc::read8`/`write8`. [A] tiers, Hatari `tests/buserror/results/fal_{n,c}_b.txt` @ `f0736b24`
  pour la lecture (machine et réserve sur `fal_n` :
  [relevés de bus error](HARDWARE_SOURCES.md#sources-et-usages-dans-neost)) ; Hatari
  `fdc.c:4759`, `5008` pour l'écriture. Identique à Hatari ; consigné parce que NeoST fautait
  aussi en lecture avant le 2026-12-04.
- **[FS5] Horloge de l'AJAX à 8,000 MHz (oscillateur U37 / 4), pas au quartz vidéo** · voulu
  [B] — `Fdc::fdcToBusCycles`. [B] Service Guide § 2.1.6, tableau du SDMA (p. PDF 30) : broche
  112 FCCLK « 32 Mhz clock divided by 1, 2, or 4 as selected by the floppy density select
  register » ; schéma rév. L f. 8 (CLK de l'AJAX = FCCLK), f. 7 (CLK32I du SDMA = DSP_32M),
  f. 14 (DSP_32M = U37 « 32MHZ »). Hatari prend FDC_Freq = DSP_Freq / 2 avec DSP_Freq =
  quartz vidéo et double ses délais (`fdc.c:1008-1056`, `clocks_timings.c:334-352` @
  `36a8acf0`) : 8,021 MHz en PAL. Écart voulu depuis le 2026-12-05, 0,27 % sur les délais
  et le débit. Le reste de la conversion vers le bus est porté
  d'un événement enchaîné au suivant (`Fdc::fdcToBusChained`) : 6 250 octets durent un tour
  à un cycle près, là où l'arrondi par événement d'Hatari les allongerait de 0,125 %. En HD,
  seul le débit suit FCCLK / 2, comme Hatari : [F] pour les autres délais (`fdcClockHz`).
- **[FS6] `$FF8961` en écriture seule (relu `$FF`)** · [B] sur le sens, [F] sur la valeur —
  `Bus::rdFalconNvram`. [B] Service Guide § 2.1.7. Hatari relit l'index.
- **[FS7] RESET du DSP = IOA4, haut-parleur = IOA6, RESET IDE = IOA7** · [B] — schéma rév. A
  feuille 2 (U17 → U25 74HCT04 → XDSPRESET, XSPKON, IDERST). Hatari : même bit et même
  sens pour le DSP, avec un « ? » (`psg.c:439-447`).
- **[FS8] Le DSP tourne à 32,000 MHz, le COMBEL au quartz de la région** · [B] —
  `Machine::kDspOscHz`. Schéma rév. A feuille 13 : U37 → DSP_32M → EXTAL ; feuilles 1 et 3 :
  Y3 32,084988 MHz (PAL) ou U65 32,215905 MHz (NTSC) → CLK32 du COMBEL et VID32MHZ. Hatari
  dérive le DSP de son MCLK de 32,084988 MHz (`clocks_timings.c:329-335`).
- **[FS9] Port hôte du DSP : 8 bits, cinq horloges par octet, DSP daté à chaque octet** ·
  largeur [B], durée [B] + [F] — `Cpu68k.cpp` (`dsack`, `dspHostCycles`). [B] Schéma rév. A
  feuilles 11 et 13 (HD0-7 sur D24-D31), Service Guide § 2.1.8.5 (U44 : DSACK0), MC68030 UM
  § 7.2.1 et § 7.2.8 (cycle asynchrone ≥ 3 horloges, STERM non câblée) ; [F] deux attentes par
  octet depuis le 2026-12-10 (une avant, quand MOVE comptait une horloge de trop), la plus
  petite valeur que tolèrent Warum et Autowaschen Verboten. Hatari a03cd7c3 découpe
  aussi en octets mais ajoute `M68000_WaitState(4)` à chaque octet après le premier
  (`falcon/dsp.c:871,897`) sur le coût de son mode CE du 68030 : 60 horloges par tour de
  `move.l (a0)+,$ffffa204.w` + `dbra` chez lui ; ici, quatre octets de cinq horloges en plus
  de la table du 68030 (MOVE au tableau du manuel depuis le 2026-12-10). Hatari fait tourner le DSP
  après l'instruction (`cpu/newcpu.c:6481` et suivantes), donc daté au début de celle-ci ;
  NeoST le rattrape à la fin du cycle de chaque octet. Ne pas réaligner sans mesure.
- **[FS10] PCLK du SCC à 8,000 MHz (CLK8 du SDMA)** · voulu [B] — `Scc::setPclkHz`. Schéma
  rév. L f. 10 (p. PDF 164) : PCLK (br. 23) du 85C30 = CLK8 ; f. 7 : CLK8 = br. 106 du SDMA,
  « Free running 32 Mhz clock divided by four » (§ 2.1.6, p. PDF 30), sur U37. Hatari prend
  SCC_Freq = CLK8 = DSP_Freq / 4 sur le quartz vidéo, 8 021 247 Hz en PAL (`scc.c:58,107`,
  `clocks_timings.c:334-357` @ `36a8acf0`). Depuis le 2026-12-05 ; débits du BRG sur PCLK plus
  bas de 0,27 % (PAL) que chez Hatari. Le PSG suit la même règle : [FS11].
- **[FS11] Grille du PSG sur CLK2 = 2,000 MHz (32 MHz / 16), 250 000 Hz** · voulu [B] —
  `YM2149::ym250Hz`, `PsgAdcTap`. Schéma rév. L f. 3 (p. PDF 157) : CLK (br. 19) du YM-3439
  U17 = CLK2 ; f. 7 : CLK2 = br. 113 du SDMA ; § 2.1.6, tableau du SDMA (p. PDF 30, lu sur
  l'image) : « Free running 32 Mhz clock divided by 16 », sur U37. Hatari prend YM_Freq = CLK2
  = DSP_Freq / 16 sur le quartz vidéo (`clocks_timings.c:334-354`, `sound.c:235-236` @
  `36a8acf0`) : 250 663 Hz en PAL, +4,6 cents. Depuis le 2026-12-05 ; la sortie audio et la
  sonde de l'ADC du codec suivent la grille de CLK2 (`run_falcon_sound.py` la mesure à
  0,1 % près). [F] Broche SEL (23) du YM-3439 non suivie sur la f. 3.

- **[FS12] Bus du COMBEL** · voulu [D], 2026-12-30 — attentes du PSG, du SCC, de l'horloge et du MFP, chien de garde de 16 ou 32 µs, blitter coupé
  par le bit 3 de `$FF8007`, mode de bus STE sans faute immédiate, octet impair des ACIA fautif en écriture :
  [netlist](COMBEL_NETLIST.md). Hatari n'a rien de cela.
- **[FS13] Enregistrement toujours en 16 bits** · voulu [B], 2026-12-30 — `SDMA.TXT` et DevDoc de janvier 1993. Hatari écrit des octets quand
  `$FF8921` est en mode 8 bits.

### Bande passante de la ST-RAM en True Color : NemBench 2.1 (écart voulu, ne pas réaligner)

Le test indépendant NemBench 2.1 permet de départager les modèles pour la
bande passante. Même programme, même lanceur de mode RGB 640 × 400, même
EmuTOS 512 et mêmes 4 Mio sur les deux émulateurs. Les témoins en RAM donnent
01A8 et 40 mots/ligne en monochrome, 012C et 640 mots/ligne en True Color.
Les valeurs sur le fer sont celles de Xerus.
Relevé du 2026-12-10 ; depuis le 2026-12-28, NeoST garde 76 à 77 % du débit monochrome en True Color, d'après la
[loi du retard](BUS_FALCON_MESURES.md#loi-du-retard) : les lignes « NeoST » ci-dessous sont celles du 10 décembre.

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
trop.
[Mesures publiées sur Falcon](HARDWARE_SOURCES.md#nembench-21--débits-st-ram-du-falcon-et-du-tt) ·
[Relevés complets, archive](archive/PERFORMANCE_PORT_DSP_2026-12.md)

[A] Sur le Falcon de Xerus, NemBench RGB conserve environ 75 % du débit
ST-RAM monochrome en True Color.

### Falcon à 68040 générique — `Cpu68k.cpp`, `Bus.hpp` ↔ `tos.c`, `cpu/memory.c`, `ioMemTabFalcon.c` @ `36a8acf0`

Profil Falcon 040 (`--falcon-cpu 68040`, 68040 générique), comparé à `--cpulevel 4` ([guide](FALCON_BRINGUP.md#falcon-à-68040-générique)).

**Concordant** : même plan de 32 bits ([F40-2], d'accord [D] : RAM rapide en `$01000000`, image
`$FFxxxxxx`, trou en erreur de bus, `src/cpu/memory.c:1743-1770,1833-1851`) ; horloge insensible à
`$FF8007` bit 0 ([F40-3], d'accord [D] : `ioMemTabFalcon.c:122-133`) ; cookies d'EmuTOS 512k ([F40-4],
d'accord [D] : même jarre de 12 entrées, `_CPU` 40, `_FPU` `$00080000`, `_FRB`…, même
`ramtop`/`ramvalid`, VBL 1500 contre trame 1500 ; 2026-12-05,
`--ttram 16 --memsize 4 --fpu internal --mmu on --addr24 off`).

- **[F40-1] TOS 4.04 non patché** · voulu — Hatari réécrit TOS 4.0x en ROM pour le 68040
  (`TP_FIX_040`, `src/tos.c:268-458`, table `509-721`, condition `792-795` : code de démarrage
  injecté à `$E7B000`, `_CPU` forcé ; `TP_ANTI_PMMU`, `658-659` : `PMOVE` effacés quand sa MMU est
  coupée). NeoST ne patche pas la ROM : TOS 4.04 s'arrête en `$E0006A`
  ([C] TOS 4.04, SHA-256 `9e076c46…`, `$E0006A` = `F039 4000 00E4 9430`, `PMOVE $00E49430,TC` du 68030),
  comme le ferait le même TOS sur un 68040 nu ([F] déduit, aucune machine de ce type mesurée) ; EmuTOS 512k est la ROM du profil. **Ne pas copier
  ces patches.** Déroulé de l'arrêt :
  [TOS 4.04 d'origine sur le 68040](FALCON_BRINGUP.md#tos-404-dorigine-sur-le-68040).
- **[F40-5] Trame d'access error** : refermé, voir « Falcon030 — refermés » en fin de section.

### DSP56001 — écarts de `dsp_cpu.c`/`dsp_core.c` corrigés d'après le manuel

Tous commentés dans `Dsp56001.cpp`/`Dsp56001Ops.cpp` avec la page du DSP56000/DSP56001
User's Manual (Motorola 1990, « UM ») ou de la fiche DSP56001 (1991, « DS ») ; banc
différentiel `tools/dsp_lockstep`. Des écarts restent visibles, en particulier
le masque IDLE du [SCI](DSP56001_SCI.md), le bit BC0 et les indicateurs
DMA du [port hôte](DSP56001_HI.md). Les deux rapports précisent les versions
et les variantes utilisées.

- **[DSP1] Mode 1 au reset et ROM de bootstrap exécutée** · [B] — SG § 2.3.11.1 (MODA tirée
  haut, MODB sur RESET) et DS annexe A, fig. A-2 (bootcode, p. 66-68). Hatari : OMR = `$02`,
  chargement simulé (`dsp_core.c:603`, `1084-1137`).
- **[DSP2] Reset partiel** · [B] UM § 8.3 p. 8-27 — SR = `$0300`, Rn/Nn/ALU/LA/LC conservés.
  Hatari efface tout et laisse SR = 0.
- **[DSP3] SWI, WAIT, STOP** · [B] UM A-212, A-220, A-204 — SWI est une interruption, WAIT et
  STOP des états. Hatari : NOP.
- **[DSP4] Adressage bit-reverse** · [B] UM § 5.3.2.3 p. 5-17 — formule générale ; Hatari se
  trompe pour N = 0, −Nn et N non puissance de deux.
- **[DSP5] ENDDO** · [B] UM A-71 — `SR &= $7FFF` ; Hatari `&= $7F` efface I, S et T.
- **[DSP6] Opcode indéfini → interruption « Illegal »** · [B] UM § 8.2.2 p. 8-11, ILLEGAL
  A-75 (8 cycles). Hatari boucle 100 cycles ; ILLEGAL à 2 cycles.
- **[DSP7] Limiteur** · [B] UM § 4.1.5.1 p. 4-6/4-7 — bit 47 testé à l'agrandissement,
  L:A/L:B décalent le mot bas. Hatari prend A0 brut.
- **[DSP8] SSI** · [B] UM § 11.3.2.2.12-13 p. 11-80, SHFD p. 11-79 — la synchro de trame lève
  l'attente en mode normal, CRB réarme TE/RE, SHFD retourne les WL bits. Hatari n'émet
  jamais en mode normal, lit un périphérique déjà écrasé et décale d'un 25ᵉ bit. Vu à
  l'oracle (2026-12-04, `run_falcon_sound.py` sous Hatari) : silence en mode normal ; en
  mode réseau, sortie identique à 0,01 % près ([guide](FALCON_BRINGUP.md#dsp56001-dans-la-machine)).
- **[DSP9] Instruction RESET** · [B] UM A-190 — HSR, ports B et C, SSI SR = `$40`. Hatari
  passe par TSR, ce qui vide TDE.
- **[DSP10] ORI vers OMR masqué `$C7`** comme MOVEC ([B] UM, OMR). Hatari ne masque pas.
- **[DSP11] SCI** · [B] UM § 11.2 (tableau 11-1, fig. 11-13, § 11.2.9) — registres SCR, SSR,
  SCCR, STXA, STX/SRX, minuterie périodique, émission (préambule, break, TDRE/TRNE), réception
  (OR/PE/FE/R8, IDLE, réveil), quatre resets (`Dsp56001Sci.cpp`). Masques d'interruption pris
  dans SCR ; Hatari ne modélise pas le SCI et lit ses masques dans PBC (`dsp_cpu.c:1381-1388`
  @ a03cd7c3). Sur le Falcon les broches ne sortent pas ([B] Toolkit Hardware.26) : RXD au
  repos [F], aucune horloge externe [F].
- **[DSP12] États d'attente du BCR** · [B] UM § 9.2.2, tableau A-14 — +wx/+wy/+wp cycles par
  accès externe, BCR = `$FFFF` au reset ; +wio sur Y:$FFC0-$FFFF, les E/S externes ([B] UM
  § 3.2.2, 2026-12-05). Hatari les ignore. Sans effet sur les programmes
  chargés par TOS 4.04, dont les chargeurs écrivent BCR = 0 ([C] `$E4AA99`).
- **[DSP13] Créneau désactivé par TSR** · [B] UM § 11.3.2.3.13 — STD en haute impédance
  pendant le créneau, lu à zéro par la matrice (STD tiré à la masse, [B] schéma rév. A f. 8).
  Hatari (`dsp_core.c` @ a03cd7c3) efface TDE et réémet TX.
- **[DSP14] Erreurs et demandes du SSI** · [B] UM § 11.3.2.3.5-8 p. 11-82/83, § 11.3.2.2.12-15
  p. 11-80/81, § 11.3.6 p. 11-92/93, § 8.2.5 p. 8-19/8-20 — haute · 2026-12-05. ROE (mot perdu,
  RX gardé) et TUE (mot précédent réémis) posés, vecteurs avec exception P:$000E/P:$0012,
  effacement par SSISR puis RX ou TX/TSR, demandes en NIVEAU (TIE/RIE avec TDE/RDF déjà posé),
  TE = 0 ou RE = 0 sans transfert (`Dsp56001.cpp`, `ssiIrq`, `dsp_core_ssi_Receive_SC0/SCK`).
  Hatari `dsp_core.c:767-771` et `861-865` @ 36a8acf0 lève toujours le vecteur sans exception
  (« hack: DATA_E is replaced by DATA for now, else there's no sound »), ne pose ni ROE ni TUE,
  écrase RX, ne lève la demande d'émission qu'au créneau et ne réarme pas l'attente de trame au
  front de TE (`dsp_core.c:909-910` @ 36a8acf0). Ne pas recopier cette rustine : sans demande en
  niveau, le premier créneau après TE trouve TDE à 1 (reset), donc une sous-alimentation, le
  vecteur P:$0012 et plus de son ([guide](FALCON_BRINGUP.md#ssi)). Premier mot sur la voie gauche : Hatari
  donne le même sens sur Hmmm (son enregistré, 2026-12-05), mais par hasard de phase, sa demande partant au
  créneau qui suit l'écriture de CRB, quel qu'il soit (contre-épreuve sur 28 démos et commits d'Hatari :
  [CHANGELOG de la 0.7](archive/CHANGELOG_0.7.md), 2026-12-05).
- **[DSP15] RE au début du mot, à la demande sans donnée** · [B] UM § 11.3.2.2.13 p. 11-80,
  § 11.3.7.4.1 p. 11-127/128 — basse · 2026-12-05. RE effacé pendant la réception d'un mot :
  le mot passe dans RX (NeoST prend RE au début du mot, `Crossbar::dspRecvStart`,
  `Dsp56001::ssiRxWordStart`) ; Hatari (`dsp_core.c:763-777` @ 36a8acf0) lit RE à la fin et
  met RX à 0. Mode à la demande sans donnée : rien n'est émis (STD en haute impédance) ;
  Hatari réémet TX.
- **[DSP16] Reset individuel du SSI et horloge interne** · [B] UM § 11.3.5 p. 11-88, tableau
  11-8 p. 11-89, tableau 11-9 p. 11-92, § 11.3.2.2.6 — basse · 2026-12-05. PCC 3-8 à 0 : SSI
  en reset individuel ; SCKD = 1, matrice débranchée : horloge interne (PSR, PM, WL, DC, SCD2).
  Hatari (`dsp_core.c` @ 36a8acf0) ignore PCC pour le SSI et ne lit pas SCKD (`crb_src_clock`
  stocké seulement) : sans la matrice, son SSI n'avance pas.
- **[DSP17] Interruption rapide pendant un saut sur bit périphérique** — si la recherche du
  vecteur remplace le deuxième mot d'un `JCLR` de deux mots, le DSP abandonne
  l'instruction et la reprend au retour (Motorola DSP56000/DSP56001 User's Manual, §8.2.3). NeoST
  applique cette règle aux sauts sur bit périphérique avant la lecture du port : une lecture
  anticipée de HRX aurait consommé le mot (effet de bord gardé par le test DSP).
  Lorsque le premier saut sur bit périphérique utilise les deux prélectures
  normales, NeoST passe au vecteur à la fin de ce saut et sauve le PC qu'il a
  choisi. [B] Manuel DSP56000/DSP56001 (1990), § 8.2.3 et fig. 8-6. Hatari
  décompte encore une instruction normale dans ce cas [D]
  (`src/falcon/dsp_cpu.c:1015-1022` @ `36a8acf0`). Dans Lockup, ce retard
  permettait au 68030 de mélanger les octets de deux mots successifs
  ([étude de cas](CASE_STUDIES.md#lockup--traits-au-transfert-dsp--68030-2026-12-12)). La phase
  exacte des transferts de cette démo reste à mesurer sur Falcon physique.

### DSP56001 — débit du port hôte et du calcul interne : DSPBench 3.0b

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

Les débits de NeoST sont ceux de ce relevé ; l'état livré est dans
[FALCON_BRINGUP § Port hôte vu du 68030](FALCON_BRINGUP.md#port-hôte-vu-du-68030). Sur le MAC avec programme et opérandes
en mémoire interne, Hatari affiche environ le double du Falcon de série (32,1 contre 16,000 Mips).

Horloges CPU par `MOVE` entre D2 et le port, `tools/run_bus030_bench.py --only dsp-widths --hatari extern/hatari/build/src/hatari`,
Hatari 2.6.1-devel en mode CPU exact, face aux lignes R et W de Nimbench (Doug Little, cache I actif,
[relevé](https://listengine.tuxfamily.org/lists.tuxfamily.org/hatari-devel/2017/02/msg00081.html)) :

| Horloges CPU par MOVE | Falcon publié (Nimbench) | Hatari (BUS030) |
|---|---:|---:|
| Lecture 8 bits | 6 | 3,01 |
| Lecture 16 bits | 9 | 7,03 |
| Lecture 32 bits | 15 | 18,07 |
| Écriture 8 bits | 4 | 3,01 |
| Écriture 16 bits | 7 | 7,02 |
| Écriture 32 bits | 13 | 18,07 |

### Crossbar — écarts de `crossbar.c` corrigés d'après la DevDoc

Détail et sources dans `src/core/Crossbar.cpp` ; banc `tools/crossbar_diff`. Éditions, d'après l'en-tête de ce fichier :
« Toolkit », « Hardware.n » et « Sound.n » = *Atari Falcon030 Toolkit Developer Documentation* v1.1, 1ᵉʳ février 1993 ;
« SG » = *Atari Falcon030 Service Guide* C303062-001, 1ᵉʳ octobre 1992 ; « SDMA.TXT » = techpubs `PGSTREAM/TEXT/SDMA.TXT`
(SHA-256 `5572072f…`).

- **[XB1] Cadences de compatibilité STE** (`$FF8935 = 0`) · [B] Toolkit Hardware.21, Sound.10 —
  25,175 MHz / 256 / 16, 8, 4, 2 (6146 Hz muet, 12 292, 24 585, 49 170 Hz). Hatari :
  6258/12517/25033/50066 Hz.
- **[XB2] Mono 8 bits** · [B] SG § 2.2.2.2 « feed the same data to both channels ». Hatari
  donne à la voie droite l'octet suivant.
- **[XB3] Piste de moniteur `$FF8920` bits 5-4** · [B] setmontracks, [C] EmuTOS. Hatari masque
  avec `0x1E` : pistes 2 et 3 mal lues.
- **[XB4] Mots d'une trame bout à bout** · [B] Hardware.28-29. Hatari les étale sur la période.
- **[XB5] FIFO de 32 octets par canal** · [B] Hardware.21-23, Sound.6 — compteur = adresse de
  fetch ou d'écriture, vidange de la FIFO d'enregistrement à l'arrêt.
- **[XB6] 8 bits dans l'octet haut du mot** · cadrage [F] — +12 dB par rapport à Hatari (×64).
- **[XB7] Reset du codec par le bit 3 de `$FF8937`** · [B] SDMA.TXT, [C] effets. Absent de Hatari.
- **[XB8] Mono en boucle** · banc — Hatari teste la fin à chaque mot et relance la trame entre
  L et R du dernier échantillon (perdu à chaque tour). [F] Aucun document ne dit où le SDMA teste la fin de trame ;
  tranché par une lecture mono en boucle sur un Falcon, dernier échantillon comparé.
- **[XB10] Émission du SSI chargée au début du créneau** · [B] UM § 11.3.2.3.7, fig. 11-86 —
  TDE et TFS au début du mot, mot livré à la fin ; avec les mots bout à bout de [XB4], le
  DSP a un mot (81 cycles à 49 170 Hz) pour écrire le suivant. Hatari étale les mots sur la
  période et charge à l'échange : fenêtre de 162 cycles. Vu sur EPlay 1.69 (2026-12-04).
- **[XB9] Deux canaux sur une même ligne d'interruption** · banc — Hatari suit le dernier qui
  bouge ; `$FF8936` (pistes enregistrées) ignoré. [B] SDMA.TXT l. 497-519 (lignes non vides, `tr -d '\r' | nl`) : « 11 - play OR record » pour SINT comme pour
  SCNT. [F] `$FF8936` borne les créneaux enregistrés (Toolkit Sound.4, `settracks`) ; tranché par huit mots distincts par
  trame envoyés du DSP sur un Falcon.
- **[XB11] Le PSG dans l'ADC vers la matrice** · [B] Toolkit Hardware.32, Sound.3 (ADCINPUT),
  Sound.8 (saturation) — l'ADC numérise le PSG ou le micro voie par voie, avec le gain de
  `$FF8939`, pour le DMA d'enregistrement, le DSP et la sortie externe ; saturation dans
  `$FF893C` bits 9-8 ([C] EmuTOS sndstatus). Hatari ne passe que le micro de l'hôte vers la
  matrice (`crossbar.c:1896-1931` @ a03cd7c3) ; le PSG n'y entre qu'au mélange de sortie.
- **[XB12] Créneaux du mode réseau** · [B] UM § 11.3.2.3.7 (TDE à chaque créneau, désactivés
  compris), Hardware.28 (huit mots de 16 bits par trame au plus) — l'émission du DSP sert
  max(2 × pistes, DC + 1) créneaux et l'enregistrement en garde jusqu'à huit. Hatari ne sert
  que les pistes de lecture.
- **[XB13] Handshake DMA → DSP à 32 MHz : décalage dès la liaison, premier mot absorbé** ·
  [C] Lockup (2026-12-05) — Hatari (`crossbar.c:1669-1678` @ a03cd7c3) ne décale qu'après la
  première demande du DSP, et livre d'abord `(0 << 2) | (w0 >> 14)`. Le flux de Lockup n'est
  aligné que si le DSP lit d'abord `(w0 << 2) | (w1 >> 14)` (durée du morceau en ticks).
  [F] Instant où la liaison reprend son retard.

### Port IDE et horloge DS1287 — `FalconIde.cpp`, `FalconNvram.cpp` ↔ `ide.c`, `falcon/nvram.c` (ne pas réaligner)

NeoST n'emprunte rien au code QEMU de `ide.c` : les unités sont écrites d'après le brouillon
ATA-1 X3T10/791D rév. 4c (« ATA-1 », pages du PDF), ATA-2 et ATA-3 pour ce qu'il laisse ouvert.

- **[FI1] Drive/Head relu `00h` après un reset ou un diagnostic** · voulu [B] — `FalconIde::signature`.
  ATA-1 § 8.1 p. 36-37 et § 9.7 p. 41-42. Hatari relit `$A0` : `ide_reset` pose `$A0` et
  `ide_set_signature` (`ide.c:1120-1141`) n'efface que la tête.
- **[FI2] Lecture PIO avortée : DRQ montré jusqu'à la lecture de Status** · voulu [B] —
  `FalconIde::complete`. ATA-1 § 10.1.2 p. 57 (« Although DRQ=1, there is no data »). Hatari
  (`ide_abort_command`) laisse DRQ à 0.
- **[FI3] Mode MULTIPLE désactivé à la mise sous tension et au reset matériel** · voulu [B] —
  ATA-1 § 9.23 p. 52. Hatari démarre à 16 secteurs par bloc (`ide_reset`, `MAX_MULT_SECTORS`).
- **[FI4] Commandes postérieures à l'ATA-1 refusées (ABRT) par un disque ATA** · voulu [B] —
  LBA48, FLUSH CACHE, DEVICE RESET, PACKET. ATA-1 § 9.13 p. 48 (commande non reconnue). Hatari
  les exécute (`ide.c:2140-2340`) : un disque d'époque ne les connaît pas. Un lecteur ATAPI
  (`--ide-cd`) les reçoit d'après ATA/ATAPI-4 r18, cf. [FI9].
- **[FI9] Lecteur de CD-ROM ATAPI** · [B] — `FalconIde` (ATA/ATAPI-4 r18, SFF-8020i 2.6) et
  `io/CdRom` (SCSI-2 10L, MMC 10A), sans code QEMU. Écarts avec Hatari `ide.c @ a03cd7c3` :
  READ TOC servi aux formats 0 et 2, où Hatari rend INVALID FIELD (« FIXME », l. 1796-1814) ;
  ABRT posé avec la clé ILLEGAL REQUEST (§ 8.21.6), jamais chez Hatari
  (`ide_atapi_cmd_error`, l. 1319-1329) ; Status `00h` après tout reset et DRDY à 0 à la demande
  du paquet (§ 7.15.6.2, § 9.11) ; unit attention à la mise sous tension (SFF § 10.6), absente
  chez Hatari ; un bloc DRQ peut couvrir plusieurs secteurs, Hatari s'arrête à chaque secteur
  (l. 1485-1490, permis par la norme).
- **[FI10] Reset logiciel et reset matériel du disque ATA** · voulu [B] — ATA-1 § 8.1 et § 9.23 :
  traduction et mode MULTIPLE effacés par SRST (MULTIPLE gardé après SET FEATURES 66h) ;
  § 6.3.4 : maître seul occupé 450 ms après RESET-. Hatari ne distingue rien (`ide_reset`).
- **[FI5] INTRQ en ET câblé avec le FDC, pilotée par l'unité choisie, à haute impédance sous
  nIEN** · voulu [B] — `Mfp::setIdeLine`, `FalconIde::intrq`. Schéma rév. A feuille 2 (U25,
  U26) et ATA-1 § 6.3.10 p. 24. Hatari pose GPIP5 directement (`ide_set_irq`, `ide.c:1149-1156`)
  et le relâche à toute lecture de Status, quelle que soit la ligne du FDC.
- **[FI6] RESET- par IOA7 du PSG** · [B] — schéma rév. A feuilles 2 et 4 (IDERST → U25 →
  broche 1 de P6). Hatari ne modélise pas cette ligne.
- **[FI7] Accès octet aux adresses paires et cycles 16 bits** · [B] — une écriture octet est
  recopiée sur les deux voies (MC68030 UM table 7-5 p. 7-10), une lecture paire rend DD15-8
  et compte comme un cycle de données. Hatari ignore les adresses paires sauf `$F00000`
  (`fcha2io`, `ide.c:121-150`) et rend `$FF` à un octet de données.
- **[FI8] Sans disque, registres à `00h`** · [D] — comme Hatari ; [F] sur le fer (bus flottant).
- **[FR1] DS1287 : IRQ non câblée** · [B] — schéma rév. A feuille 2, U64 : broches IRQ, SQW et
  CKO sans fil. Confirme Hatari (`nvram.c:64-66`) contre le texte du Service Guide § 2.1.7.
  Les drapeaux du registre C restent lisibles par scrutation, comme chez Hatari
  (`nvram.c:360-435`, `619`, `754`).
- **[FR2] RESET du DS1287 à la mise sous tension seulement** · [B] — même feuille, broche 18 sur
  un RC d'alimentation. Le bouton reset ne touche pas PIE, AIE, UIE, SQWE.
- **[FR3] DSE au premier dimanche d'avril** · [B] DS12887 rév. 022798 p. 9 — règle Dallas, et
  non celle du MC146818A (dernier dimanche), que le TT garde.
- **[FR4] SET ne suspend pas le décompte ; 500 ms après DV = 010** · [B] DS12887 rév. 022798
  p. 7-8 — sous SET, seule la copie utilisateur est figée, le décompte interne continue ;
  une heure écrite sous SET passe au retour de SET, phase du diviseur gardée. La première
  mise à jour suit DV = 010 de 500 ms. Hatari (`nvram.c:627-629 @ 36a8acf0`) saute les
  secondes sous SET, comme un MC146818A. Transfert octet par octet ou en bloc : [F].

### SCSI du Falcon — `Fdc.cpp` (mode HDC), `Ncr5380.cpp` ↔ `ncr5380.c`, `hdc.c`, `fdc.c` (ne pas réaligner)

- **[FC1] Pas d'IRQ de fin de compte** · voulu [B] — `Fdc::onFalconScsiEvent`. Schéma rév. A
  feuille 7 : EOP du 53C80 tiré au +5 V. L'IRQ vient de la non-concordance de phase
  (NCR Design Manual § 8.5). Hatari lève l'IRQ après chaque `dma_check`
  (`ncr5380.c:784 @ a03cd7c3`), même quand la cible reste en DATA IN.
- **[FC2] Le sens du SDMA (bit 8 de `$FF8606`) doit suivre la phase** · [F] — rien n'est
  acquitté sinon. Hatari ignore ce bit et suit la seule direction du 5380.
- **[FC3] Transfert à l'échéance `Scheduler::SCSI_F`, 4 unités par octet** · [B]/[F] — plafond
  de 2 Mo/s du Service Guide § 2.3.1 ; débit réel inconnu. Hatari transfère dans l'écriture de
  `$FF8606`.
- **[FC4] Adresse de fin +16 quand le compte coupe DATA IN** · [D] repris — Hatari
  `ncr5380.c:736-745 @ a03cd7c3` (commits `d7842282`, `882a4265`, d'après HDDriver).
  [F] Cause physique non documentée.
- **[FC5] Compteur de secteurs sur 14 bits** · [C] EmuTOS `MAXSECS_PER_FSCSI_IO` = 16383 ;
  même masque que Hatari (`fdc.c:4617-4620`).
- **[FC6] `$FF860F` relu avec le bit 3 à 0** · [C] TOS 4 et EmuTOS bouclent dessus avant
  un DMA SCSI ou une écriture disquette. Hatari relit le mot écrit (`fdc.c:5617-5630`) : même
  effet. Les bits d'état DISKCHNG et MDET1/2 ([B] SG p. 24) ne sont pas placés, [F].
- **[FC7] Polarité de HDINT** · [B] contre [B] — le Service Guide (p. 23) note HDINT- actif bas,
  alors que le schéma câble l'IRQ du 53C80, active haute (NCR § 3), sans inverseur. Le
  logiciel tranche : IRQ assertée, GPIP5 bas, comme Hatari (`ncr5380.c:1198-1230`).
- **[FC8] GPIP1 et GPIP2 au repos haut, détachés de DCD et CTS** · [B]/[F] — Service Guide
  § 2.3.3.2 ; schéma feuille 2 : IO1 relié à PRTACK. L'ACK de l'imprimante et l'entrée « MIDI »
  ne sont pas modélisés. Hatari garde le câblage RS-232 du ST.

### VIDEL — `Videl.cpp` ↔ `falcon/videl.c` @ a03cd7c3 (ne pas réaligner)

Oracle : `tools/run_falcon_video.py --hatari` (18 modes, EmuTOS 512k et TOS 4.04) — zones
actives identiques à la vérité terrain chez les deux émulateurs ; seules les bordures et la
cadence diffèrent ([table](FALCON_BRINGUP.md#videl)).
Sources et grades dans `src/core/Videl.cpp`. Les compteurs viennent de la spécification
Falcon d'Atari du 26 août 1992 (§ 4.4.2, générateur de timings dont le VIDEL reprend la
carte, [B]) ; les valeurs des modes, des tables de TOS 4.04 reprises par EmuTOS ([C]).

- **[VD1] Diviseur de 16 en mode compatible ST, VGA compris** · voulu [C] — `Videl::divider`.
  Les tables de TOS 4.04 programment HHT = $17 (VGA), $3E (RGB) et $1A (mono) en mode ST :
  31,47, 15,6 et 35,7 kHz ne s'obtiennent qu'avec 16 horloges par unité. Hatari teste le VGA
  avant le mode ST (`Videl_GetPixelCyclesAndDivider`) et prend 2 : ses modes ST sur VGA
  tournent alors à 480 Hz, ramenés par défaut à 50 Hz (`video.c:4504-4521`).
- **[VD2] Unités du compteur horizontal en pixels** · voulu — `Videl::layout`. Une unité vaut
  diviseur / horloges par pixel. Hatari divise par les seules horloges par pixel : bordures
  quatre fois trop étroites en RGB 320 pixels (10 et 15 au lieu de 40 et 60), et 43 pixels à
  gauche du bureau ST VGA de TOS 4 au lieu de 8 de chaque côté. [B] « Sparrow video chip specification » rév. A5,
  19 décembre 1991 (techpubs `PGSTREAM/TEXT/VIDEL.A05`, SHA-256 `987ee108…`) § 4.6 : « In VGA the programmable counters
  are defined on a two pixel resolution » ; autres moniteurs : `Videl::divider`.
- **[VD3] Bordure droite = reste de la fenêtre HBE…HBB** · voulu [B] — même fonction. HBE et
  HBB bornent le blanking ([B] spécification 1992) ; la formule de Hatari tirée de HDE laisse
  16 pixels d'écart sur les modes compatibles RGB. [F] HDE n'agit pas sur l'image (Hatari non
  plus).
- **[VD4] Cadence tirée de HHT, VFT, VCO et de l'horloge** · voulu [B]/[F] —
  `Videl::timing`, `Shifter::beginVidelFrame`. HBL, Timer B et VBL suivent les lignes du VIDEL :
  VGA 255 cycles par ligne et 525 lignes, RGB 512 × 313 comme le ST, mono 224 × 501. Hatari
  garde les géométries 50/60/71 Hz du ST, qu'il choisit en arrondissant la fréquence trame.
  [F] Une ligne NeoST est une ligne source (deux du moniteur en mode doublé) ; date du HBL.
- **[VD5] Compteur vidéo** · voulu — `Videl::counter`. Hatari avance `videoRaster` de
  LWD + LOF à chaque HBL, des MOTS ajoutés à une adresse en OCTETS, sur toutes les lignes ;
  VFC s'incrémente à chaque lecture. NeoST : début de la ligne affichée plus la part lue du
  DE (paquets de 4 octets, [F]) ; VFC et HHC suivent le faisceau ([B] spécification 1992).
- **[VD6] `$FF8264` pose le décalage sans lecture anticipée** · voulu [B] — DevDoc Hardware.4
  « compatible with STE ». Hatari ne lit que `$FF8265`.
- **[VD7] Mode overlay** · voulu [B] — Toolkit Video.1 : RRRRRGGGGGXBBBBB ; le bit X sort sur
  la broche 4 (Hardware.12-13) et ne compte pas dans le vert ([F] pour le CNA). Hatari ignore
  le mode.
- **[VD8] Moniteur mono** · voulu [B]/[F] — Toolkit Hardware.12 : la broche 4 porte la sortie
  monochrome du mode haute résolution ST, et le bit 5 (overlay) de chaque pixel en true
  color. NeoST rend 1 bit noir et blanc (polarité par la couleur ST 0), le bit 5 en blanc en
  16 bits, et noir dans les autres profondeurs [F]. Hatari affiche la palette. Polarité : bit 0
  du registre ST 0 ([B] spécification A5 § 4.5) ; Hatari teste la couleur & $777.
- **[VD9] Banque de 16 couleurs sous 8 plans** · [B]/[F] — SPSHIFT bits 3-0, décrits par le
  commentaire de Hatari qui ne les applique pas ; [B] spécification du VIDEL rév. A5 § 4.5 :
  « in less than 8 color planes modes » (4 plans et deux couleurs Falcon chez NeoST) ;
  Falcon_MiSTer `03d7ec28` les applique en 4 plans, la bordure gardant l'entrée 0 de la
  palette, comme NeoST. [F] La spécification précède le VIDEL livré.
- **[VD10] Entrelacé : un champ par trame** · [F] — chaque trame rend les lignes de sa parité
  (champs de 312 et 313 lignes). Hatari rend toute l'image à chaque trame.
- **[VD11] Balayage en cours de trame** · voulu [B]/[D] — `Videl::renderLine`. Hatari
  `36a8acf0` rend toute l'image à la VBL avec les registres et la palette du moment. NeoST
  rejoue au pixel les écritures de palette faites pendant le DE ([B] spécification 1992
  § 4.1.1) et latche le mode de chaque ligne au début de son DE ([D] Falcon_MiSTer, [F]
  instant exact). HHT, HDB, horloge et largeur de pixel sont pris au début de chaque
  ligne (2026-12-04, [D] Falcon_MiSTer) ; HBE, HBB et LWD latchés à chaque ligne, VFT, VDB,
  VDE, VBB et VBE comparés au début de chaque ligne (2026-12-05, [D] Falcon_MiSTer ; la
  spécification A5, [B], nomme les compteurs sans dater la prise d'effet) : Hatari les prend tous à la VBL. Les bordures se peignent à la fin de la trame, chaque pixel avec la couleur
  de bordure de son instant (écritures datées au faisceau) : une écriture de la couleur 0 dans
  la bordure haute s'y voit là où elle tombe.
- **[VD12] Terme du bit 8 de VCO dans la bordure gauche** · [B]/[C]/[E] — `Videl::layout`.
  [B] VTG Cook Book rév. A2 : rafale de 2 ou 4 µs dans le retard HDB → DE ; [C] TOS 4.04 ne
  laisse le bit à 0 qu'en ST compatible RGB/TV, où seul le retard de 4 µs remplit LWD.
  Falcon_MiSTer `03d7ec28` ajoute 64 horloges au décalage du pipeline quand VCO bit 8 vaut 0,
  d'après l'« Authoritative guide to the Falcon video hardware » (non retrouvé). Seuls les
  modes compatibles ST sur RGB et TV (VCO `$081/$083`) en dépendent : ST basse 44 + 320 + 56
  au lieu de 28 + 320 + 72. Hatari ignore ce bit.
- **[VD13] Synchro externe** · [B]/[C]/[F] — `$FF820A` bit 0 (horloge externe) et SPSHIFT
  bits 5-6 (VSYNC, HSYNC externes) se relisent ([C] EmuTOS `vsetsync`). Sans genlock, la
  broche 15 tirée au +5 V ne fournit aucune horloge ([B] Toolkit Hardware.14) : image noire.
  Hatari stocke ces bits sans effet. [F] Arrêt du générateur de timings non modélisé.
- **[VD14] True color sur VGA : pixel de 2 horloges, 1 si VMD bit 3** · [D]/[C] —
  `Videl::cyclesPerPixel`, `Videl::divider`. Falcon_MiSTer `03d7ec28` (table 4.7 de la
  spécification de 1992) : l'unité vaut un pixel. « 124 Beers Later » (Trio) tourne sur le fer
  en true color avec VMD = 1 et HHT $C6 : seule cette règle donne 31,5 kHz. Hatari prend 4
  horloges et le diviseur 4 (15,7 kHz). Les modes true color VGA de TOS (VMD $4/$5) ne changent pas.
- **[VD16] VBL à VSS, base prise à la première rafale** · voulu [B]/[D]/[C] — `Videl::vblAtLine` et `Videl::beforeFirstFetch`
  (2026-12-30). Schémas : VINT du COMBEL vient de VSYNC. [Netlist](COMBEL_NETLIST.md#base-vidéo-et-interruptions) : front descendant,
  et base chargée au premier VREQ qui suit. Hatari `36a8acf0` donne la VBL au début de la trame et rend l'image juste avant avec
  les registres du moment (`video.c:5041-5084`). [C] Sonolumineszenz et Electric Night écrivent base, LOF et défilement
  fin dans la VBL pour l'image suivante (`docs/CASE_STUDIES.md`). [F] Comparaison à la ligne NeoST, pas à la demi-ligne.
- **[VD17] Lignes lues par mots longs en true color** · voulu [B]/[D], 2026-12-30 — la base ≡ 2 mod 4 affiche depuis le mot long qui la
  contient. Hatari l'aligne sur 2 en 16 bits, sans source (`video.c:5185`).
  [F] Le VIDEL reçoit aussi l'écriture de la base et pourrait jeter le premier mot : à filmer sur un Falcon.

### Falcon030 — refermés

- **Phase blanche d'EmuTOS 512k sans disque** · 2026-12-04 — elle n'était pas due au SCSI : c'est le
  délai du pilote disquette, `timeout_gpip`, sur un lecteur vide. Les entrées ouvertes [FO1] (SCSI du
  Falcon, NCR 5380 par le DMA) et [FO2] (VIDEL), fermées le même jour, sont devenues [FC1]-[FC8] et
  [VD1]-[VD11].
- **[F40-5] Trame d'access error du 68040** · 2026-12-09 — Moira empilait le PC de l'instruction
  fautive et la relançait après `RTE`, y compris pour une faute d'écriture ; [B] M68040UM p. 8-24 :
  « Stacked PC Points To Next Instruction ». L'écriture fautive est désormais tenue en attente (WB3)
  et l'instruction se termine (`writeStackFrame0111`, `extern/moira/NEOST_VENDOR.md`). Ce qui restait
  [F] dans l'entrée d'origine (modèle de restart de WinUAE/Hatari non lu, à trancher par un 68040
  réel) est traité dans le guide :
  [68040 : écarts de Moira au manuel, gardés](FALCON_BRINGUP.md#68040--écarts-de-moira-au-manuel-gardés).
- **[VD15] Retard HDB → DE en plans Falcon** · était voulu [B]/[C], relevé du 2026-12-28 — `Videl::pipelinePixels`. NeoST suivait
  le [B] VTG Cook Book rév. A2 tableau 1 (d1 + 16 pixels + 128 / bpp + 1), soit une bordure gauche
  2 pixels plus étroite que chez Hatari ramené à l'échelle : Hatari compte 18 pixels au lieu de 16
  (sa formule rejoint le tableau en true color et en mode ST). NeoST compte maintenant 128 / bpp + 2
  en plans, comme Hatari, d'après le relevé du Falcon de redpixel décrit dans
  [VIDEL](FALCON_BRINGUP.md#videl). Constat d'origine, à relire avec ce relevé : [C] avec le Cook
  Book, la fin du DE (HDE + d3) tombe exactement LWD pixels après le début dans toutes les tables de
  TOS 4.04 à bordure (sauf `$0010`, [F]).

## Annexe — où sont passées les anciennes sections

Ce document était rangé par passe d'audit jusqu'au 2026-11-12 (2ᵉ à 11ᵉ passe, restes `M3`, `B1`…`B15`).
La table qui traduit ses anciennes sections, pour lire les renvois d'autres documents et des messages de
commit : [anciennes sections](archive/HATARI_DIVERGENCES_ANCIENNES_SECTIONS.md). Les passes sont datées aux
archives du CHANGELOG ([0.5 et avant](archive/CHANGELOG_0.5_et_avant.md), [0.6](archive/CHANGELOG_0.6.md)).
