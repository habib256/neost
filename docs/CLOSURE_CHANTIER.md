# Closure (Sync) — corrections retenues et journal d'enquête (clos)

Dossier de la démo *Closure* de Sync (`disks/etalons/closure.msa`) : ce que NeoST a dû corriger pour qu'elle tourne sur
ST, STE, Mega STE et STF en WS2, avec les mesures et leurs sources. À ouvrir quand un étalon `closure*` ou l'étape
`closure-intro-guard` rougit, ou avant de toucher à l'un des symboles ci-dessous.

- **Configuration de référence** : ST, `roms/etos192fr.img`, 1 Mo (étalon `closure` de `tools/etalons.json`). L'enquête
  d'août 2026 s'est faite sous `tos102uk`, ROM privée locale, hors dépôt. En 512 Ko la démo refuse de démarrer.
- **Corrections retenues**, une par section :
  1. datation des écritures freq/res par la parité d'`into` : `Shifter::recordSyncWrite`, par `datedResWriteCycle`
     (Cycle 5) ;
  2. table X-DISTING du scroll matériel de 4 px : `Shifter::renderGlueFrame` (Cycle 6) ;
  3. garde `kSnapLead` en tête de chaque slot de capture par ligne (Cycle 6) ;
  4. saut d'attente STOP qui garde la phase du 68000 : `g_stopPhase`, `src/core/Cpu68k.cpp` (Cycle 7) ;
  5. ligne stabilisée en haute résolution seule : `HI_STAB`, `VideoGlue::updateGlueRes` (Cycles 8 et 9) ;
  6. chargement du Shifter sous `BLANK` (Cycle 10).
- **Gardes** : étalons `closure`, `closure_ste`, `closure_ws2`, `closure_sync_ste`, `closure_xdisting_ste`,
  `closure_bigscroll_st` et `closure_bigscroll_ste` ; `tools/run_closure_intro_guard.py` (étape `closure-intro-guard`).
- **Reste ouvert** : [TODO](../TODO.md), item « Closure : ligne stabilisée en haute résolution, restes ».
- **Traces et commandes** : [Recettes et diagnostics](#recettes-et-diagnostics), en fin de document.

> **Statut : RÉSOLU.** Closure boote depuis le Cycle 5 (2026-08-12) et atteint la
> parité visuelle au Cycle 6 ; c'est aujourd'hui l'étalon `closure` de
> `tools/etalons.json`. Le Cycle 7 (2026-11-12) a retiré les trames isolées du grand
> logo, gardées depuis par `tools/run_closure_intro_guard.py`. Le Cycle 8 (2026-12-05) rend
> les logos nets sur STE, Mega STE et STF en WS2 (étalons `closure_ste`, `closure_ws2`). Le journal des cycles 1 à 6,
> avec ses hypothèses écartées, est archivé :
> [journal d'août 2026](archive/CLOSURE_CHANTIER_2026-08.md). Les cycles 1 à 6 ne gardent ici que leurs résultats.

## Cycles 1 à 4 (2026-08-11 et 12) — pourquoi l'écran restait noir

Symptôme d'origine : écran noir permanent chez NeoST (ST, `tos102uk`, 1 Mo, `--fastfdc`), alors qu'Hatari bootait la
démo dans la même configuration. Chaque maillon a été mesuré des deux côtés ; le détail et les pistes écartées sont
dans [le journal d'août 2026](archive/CLOSURE_CHANTIER_2026-08.md).

1. Le PRG exécutait l'opcode `$19C0` en `$205BC` : ILLEGAL, bombes TOS, Pterm, `etv_term` (`$C6100`, posé par la démo,
   encore vide), puis boucle. C'est du code automodifiant : la VBL (`$24B70`) arme le Timer A (`TADR=$63`, `TACR=4`,
   vecteur `$2059E`) et recopie en `$205BC` l'entrée suivante d'une **file d'épreuves** `$15C-$16F` (file circulaire
   `$140-$16F`, pointeur en `$170` ; vocabulaire `$8080` = `or.l d0,d0` et `$4E71`). Nos `$19C0 $1414` étaient des
   offsets de table recopiés hors barème.
2. La file est patchée par `$20038+` selon le verdict `$20036` : NeoST 0, Hatari 1.
3. Le verdict vient du classificateur `$1FFD2-$1FFFC` : delta de deux échantillons du compteur vidéo à travers une
   séquence de tricks calée sur le faisceau. Barème `$36`/`$CE`/`$CC` (états de réveil valides), 0 par défaut. NeoST
   mesurait `$A2` = `$CE` − 44 : les 44 octets d'un RIGHT_OFF manquant.
4. Le right-off de la ligne 65 était refusé : la paire 60→50 (`pc=1FFC0/C2`) était datée à 380, hors de (373..377] ;
   Hatari la date à 376.
5. Le 380 venait d'une grille décalée de −4 : la ligne 64 restait à 508 cycles (512 chez Hatari) parce que le
   `Freq_match` du retour à 50 Hz (`pc=1FF92`) était daté 56 > `Line_Set_Pal` (55) ; Hatari le date 54.
6. Racine : la datation des écritures, `fcRaw + 2` constant, alors que cette écriture a `into=4`. Corrigée au Cycle 5.

Innocentés en chemin : MSA, FDC et chargement (PRG identique au bit près en RAM `$10000-$40000` à la trame 150) ; la
détection de machine (`$FF8901`/`$FF8E21` sondés par bus errors rattrapés, comme chez Hatari) ; la mesure verticale
(ouverture à la même phase 500/504, lectures `$8209` identiques à l'octet : `$8C` à X=336, `$92` à X=348, mêmes 1 811
lectures).

**Timer B.** La démo chronomètre les tics Timer B de lignes sondées une à une ; chez Hatari ils tombent à 488 dans
98,6 % des cas (lignes RIGHT_OFF). Le Timer B suit donc le DE par ligne : `Shifter::timerBPosForLine` et
`timerBFrameCycleForLine` (`src/core/VideoGlue.cpp`, port de `Video_TimerB_GetPosFromDE`), échéance planifiée
`Machine::tbScheduledAt_` revérifiée dans `Machine::onTimerB`. NeoST égale Hatari sur tout le balayage ; ce n'était pas
la mesure fatale.

**GPIP.** `Mfp` remet `gpip` à `0x00` au reset, comme Hatari ([D] `mfp.c:523` @ f0736b24,
`pMFP->GPIP = 0` ; ligne 573 @ 36a8acf0). La convergence de `$FFFA01` vers le `$B1`
d'Hatari, tentée au Cycle 3, n'a pas sauvé la démo et n'est plus en vigueur : `$FFFA01` au repos vaut `$F9` sur ST,
écart attendu ([GPIP dans les divergences](HATARI_DIVERGENCES.md#mfp--écarts-voulus-ne-pas-réaligner), item
« GPIP bits 6 (RI) et 3 (GPU_DONE) au repos », qui porte les grades [A]/[B] et leurs sources ; commentaires de `src/io/Mfp.cpp`).

## Cycle 5 (2026-08-12) — LE FIX : datation par parité d'`into` ; la démo VIT

`Shifter::recordSyncWrite` date les écritures freq/res (`datedResWriteCycle`, `src/core/VideoGlue.cpp`) par la PARITÉ
de la position de l'accès dans l'instruction :
`fc += (cyclesIntoInstr() & 2) ? +2 : 0` (défaut ; `NEOST_SYNC_MODE=0` restaure
le `fcRaw + 2` constant pour l'A/B). Transposition de la loi Hatari CE
(`Cycles_GetInternalCycleOnWriteAccess` : position WinUAE de l'accès + 4) au
placement Moira : into ≡ 2 (mod 4) = la classe historique (move Dn,(An)/abs,
tout le parc calibré) → +2 inchangé ; into ≡ 0 (mod 4) = move An,(An) du
classificateur Closure, que Moira place 2 cyc après WinUAE → +0.
Mesures : 60 Hz, `into=2`, 38 + 2 = 40 ; 50 Hz, `into=4`, 54 + 0 = 54, comme Hatari.
⚠ Le premier essai « début d'instruction + 4 » uniforme (équivalent pour les
deux écritures du témoin) CASSAIT nocooper (19361 px : les move vers abs.w,
into=6, exigent start+8 = fcRaw+2, pas start+4). La parité réconcilie tout :
banc --tier full 39/39 VERT à la date du correctif (nocooper + 3 diapos spec512 oracle compris),
menu Cuddly trame 3400 pixel-identique à l'avant-changement, et A/B
NEOST_SYNC_MODE=0/1 pixel-identique sur Enchanted Land (SPACE, 2600 tr),
Super Hang-On (2600 tr) et Lethal Xcess (STX A+B, 2600 tr) — la classe
into≡0 mod 4 n'apparaît pas dans leurs écritures sync décisives.

Chaîne re-mesurée après fix : GLUP ligne 64 `cyc=54 sync freq=50` (≤ 55, accepté)
→ ligne 64 rendue à 512 → ligne 65 `cyc=376 sync freq=60 → mask=010` (right-off,
204 octets) → delta classificateur $CE → **verdict $20036 = 0001 = l'oracle** →
file d'épreuves valide → plus d'opcode $19C0 → **Closure boote et tourne**
(3000 trames : logo animé 15 couleurs trames ~1400-2300, écran plein ~2400-2600,
même chronologie que l'oracle à ±100 trames).

Restait le grand logo haché (sauts horizontaux de +11-12 px toutes les ~9-10 lignes, lisse chez Hatari) : résolu au
Cycle 6.

## Closure — 1 Mo requis, Hatari non déterministe

Deux acquis de méthode du Cycle 6 (2026-08-12) :

1. **512 Ko = FIDÈLE** : la démo affiche « AT STNICCC IN 2015 » (996 px oracle,
   même message chez NeoST) et refuse de démarrer — Hatari pareil. Closure
   exige 1 Mo. Le « ne démarre pas » GUI en 512k n'était pas un bug.
2. **⚠ MÉTHODE : Hatari est NON-DÉTERMINISTE run-à-run sur cette démo**
   (probe : liste d'offsets à VBL 1500 = $C8 run A, $92 run B). L'ancrage de
   boot varie → TOUTE comparaison par VBL absolu des canaux d'animation est
   INVALIDE. Comparer par grandeurs INVARIANTES (deltas par ligne, séries de
   motifs, cohérence interne). Deux runs Hatari d'ancrages différents sont
   TOUS DEUX lisses (captures non conservées) — la démo est auto-cohérente par phase.

## Cycle 6 — RÉSOLUTION : le port manquant du scroll hardware STF (X-DISTING)

La première piste du cycle (des motifs d'octets consommés sur les lignes de transition 34-38 que Hatari ne produirait
jamais) est réfutée : prolongée jusqu'à la VBL 1515, la série d'Hatari contient les mêmes huit motifs, dans le même
ordre. Les transitoires de NeoST étaient fidèles.

**La preuve décisive** : le re-rendu python nourri des données d'HATARI
(sa RAM + ses adresses [LADDR] + ses couleurs video_color datées, un seul run)
produit le DAMIER HACHÉ — alors que son image réelle est lisse. L'ingrédient
absent du modèle (et de notre renderer) était le différenciateur :
**video.c:3946-3990 — le scroll hardware 4 px STF / stab med** (« ST Cnx » et,
nominativement, « 'Closure' demo Troed/Sync »). Pour les lignes
LEFT_OFF/LEFT_OFF_MED avec displayPixelShift ∈ {13,9,5,1,0}, Hatari applique
PAR LIGNE : un OFFSET SOURCE en octets (VideoOffset {+2,0,−2,−4}, −4 pour le
stab 0 — « planes are shifted » : l'origine octet PERMUTE les plans) ET
« STF_PixelScroll −= 8 ». Notre renderer utilisait le shift BRUT sans offset
source : chaque ligne X-DISTING sortait fausse d'un montant dépendant de SON
scroll → les dents (+11 px / ~9 lignes = la période du pattern de la démo).
Source : [D] Hatari `video.c:3963-3974` (LEFT_OFF) et `3981-4004` (LEFT_OFF_MED) @ 36a8acf0 ; le renvoi
`3946-3990` ci-dessus date d'une révision antérieure, non notée.

**Le port** (renderGlueFrame) : table (srcOff, shEff) relative à notre repère
calibré (LEFT_OFF standard shift −4 ↔ Hatari VideoOffset −2, nocooper 0 px) :
13→(+4,+5), 9→(+2,+1), 5→(0,−3), 1→(−2,−7), 0 (LEFT_OFF_MED seul)→(−2,−8).
srcOff en OCTETS sur la source (permutation de plans naturelle par le
décodage) ; offset négatif → repli RAM (les slots lineSnap_ ne sont pas
contigus). Résultat trame 1500 : **24 sauts → 5** (résidu lignes 66/74/114/
234/242), logo lisse, famille visuelle de l'oracle.

État du code aujourd'hui (`Shifter::renderGlueFrame`, `src/core/Shifter.cpp`) : les cas 13, 9, 5 et 1 gardent ces
valeurs, sans exhibiteur mesuré ; le stab moyen (cas 0) est rendu à (−2, −4) avec les 8 dernières colonnes sans source
à l'index 0, et le repli RAM des offsets négatifs est remplacé par la garde `kSnapLead` (section suivante). Le
commentaire du code porte l'algèbre (`medSrcBytes = VideoOffset + 2`, `shEff = 4 + scroll`) et ses sources.

**Validation** : --tier full VERT (nocooper/greetings/diapos ×3/scrolls/
overscan_top/trace_odd/etos), Cuddly 3400 pixel-identique, EL/SHO/LX
pixel-identiques à l'avant-port (aucun titre du parc n'a ces lignes).

**Résidu : NUL.** Les « 5 sauts » restants (lignes 66/74/114/234/242) sont
mesurés À L'IDENTIQUE sur l'oracle (deux runs, pièces non conservées : 69/77/237/245/253 et
70/78/238/246/254 — mêmes familles ~67-78 et ~234-254, glissant avec la phase
d'ancrage) : ce sont les discontinuités LÉGITIMES du contenu (bords des
lettres du logo), pas des défauts. **Closure est à parité visuelle.**

Le shift des lignes de la trame 1500 est 0 partout des deux côtés : le X-DISTING de cette phase n'utilise que le cas
stab.

## kSnapLead : garde en tête de chaque slot de capture (logo d'intro)

Le premier port (garde « srcOff négatif → repli RAM ») TUAIT le logo d'intro
SYNC (trames ~300-1200, pendant le chargement) : cet écran single-buffer
dessine/efface son logo EN COURSE avec le faisceau — la RAM de fin de trame est
déjà effacée, le repli la lisait → écran noir. C'est PRÉCISÉMENT l'artefact que
lineSnap_ prévient. Fix : **kSnapLead = 8 octets de garde en TÊTE de chaque
slot de capture** (les octets [base−8, base) capturés au faisceau aussi) → un
offset source négatif (≥ −8) reste dans le slot, plus aucun repli RAM pour ces
lignes. Vérifié : logo intro net trame 700 (2756 px ≈ oracle 11204/4), grand
logo intact trame 1400, banc full 39/39 VERT, Cuddly/EL/SHO/LX
pixel-identiques (la capture change pour TOUTES les lignes → banc obligatoire,
passé).

`kSnapLead` vaut aujourd'hui 12 (`src/core/Shifter.hpp`).

## Carte de la démo (trames headless) et adresses du PRG

Carte de la démo (headless, trames) : 0-1000 chargement/intro noir ; ~800-1000
petit logo SYNC ; 1250-2300 grand logo X-DISTING ; 2500 flash blanc ; 2750-3750
écrans 4-5 couleurs ; 4250-5250 cartons texte métal ; 5750-6000 lettres
arc-en-ciel ; 7000-8500 effets 64-129 couleurs ; 10500 photo fée (153 coul.) ;
13500 écran 130 couleurs. `--shot-every 250/500` pour re-cartographier.

Relevée sous `tos102uk` ; sous EmuTOS, seule la durée du boot change (`rom_note` de l'étalon `closure`).

Le PRG charge via TOS (26 secteurs), s'exécute en `$1F0E2+` (générateur roxl/roxr
à 10 bits d'après table `$1F23C`), génère le code de mesure en `$205xx`/`$24xxx`.
`$2495C+` = boucle per-line générée ; `$24A5C` = table des lignes.

## Cycle 7 (2026-11-12) — trames isolées du grand logo : le saut STOP perdait la phase du 68000

**Symptôme** (signalé par l'auteur) : pendant le grand logo X-DISTING (trames ~1 300-2 300),
une trame **noire** (quelques lignes fines) ou **brouillée** (bordure gauche revenue, bruit
horizontal) entre deux trames normales, de temps en temps. Hatari, même configuration : aucune.
Déterministe, identique en headless et dans le GUI, présent sous TOS 1.02 UK, EmuTOS 192 FR et
`--fastfdc` (seule la position change). L'étalon `closure` (une image, trame 10 490) ne pouvait
pas le voir.

**Régression** du 2026-10-22 (commit `2fc53a8`, « STOP 4(0/0) et réveil quantifié (fx68k) », trouvé par bissection) :
il a rendu visible un défaut plus ancien du saut d'attente STOP de `Cpu68k::run`. Ce réveil quantifié est entré par la
fusion `fb70af8`. Bissection, remontée cycle par cycle
et inventaire A/B : [archive](archive/CLOSURE_CHANTIER_2026-08.md).

**Le calage de la démo** (trace NeoST, mêmes PC chez Hatari) : la VBL ($24B70) arme le Timer A
en délai ($FA1F=$63, /50) et recopie dans `$205BC` l'entrée suivante d'une **file de cinq
instructions** (`$15C-$16F`). Le Timer A (`$2059E`) fait `stop #$2100` deux fois : la première
prend la HBL déjà pendante, la seconde attend la HBL suivante. L'IACK auto-vectorisée de cette
HBL attend l'E-clock (0-8 cycles) ; une trame dure 160 256 cycles ≡ 6 (mod 10), donc la gigue
tourne sur cinq valeurs — Hatari `--trace video_hbl` : `e_clock_jitter` 2, 6, 0, 4, 8 à la
ligne 33 — et la file la compense (`or.l d0,d0` / `nop`, 16-12-16-12-8 cycles). Résultat chez
Hatari : l'écriture `$FF820A` de `pc=$2061A` tombe **ligne 33, cycle 468 sur 513 trames sur 513**.
Sources. Attente de l'horloge E : [B] M68000UM Rev 8 (1993, `M68000UM_Rev8_1993.pdf`, sha256 e41cbe7e) p. 3-8
(E vaut dix périodes de CLK) et § B.2 p. B-4 (IACK auto-vectorisée = cycle de lecture M6800) ; [D] Hatari
`m68000.c:805-822` @ 36a8acf0 (`M68000_WaitEClock`, motif 0, 8, 6, 4, 2) ; [A] rapporté : ljbk, Atari-Forum p80624
(2006-12-10, `extern/datasheets/atari-forum/06-GLUE-overscan/t9527.txt`) : le retard après STOP tourne sur cinq
positions, 8, 0, 4, 0, 4 ; le message ne nomme pas la machine, le « STF » vient du commentaire de
`NeostMoira::willInterrupt` (`src/core/Cpu68k.cpp`). Trame de 160 256 cycles : [D] Hatari `video.h:41,47` @ 36a8acf0
(313 lignes de 512 cycles) ; [A] tiers, [HWTST](HARDWARE_SOURCES.md#hwtst-de-paulo-simoes-ljbk) : 160 256 sur le STE
et le Mega STE de Cyprian (p=230898), mais 160 244 sur le 1040 STF de ljbk et le 520 STF de npomarede (p=229120),
et aussi sur les machines de Cyprian deux jours plus tôt (p=230828) : l'écart ne sépare donc pas le STF du STE, et
il n'est pas expliqué ici.

**Le défaut** (TOS 1.02 UK, trame 1353, première trame fautive) : NeoST écrit à 476 au lieu de 468, puis 464, 464,
468… Sous TOS 1.02 UK, NeoST sortait l'écriture `$FF820A` de `pc=$2061A` entre les cycles 460 et 480 de la ligne 33
(468 attendu). Pendant le STOP, la dernière échéance avant la HBL est celle du **Timer D** (période 26,08 cycles : données 2,
prédiviseur /4, horloge USART ; [B] *Atari ST Engineering Hardware Specification*, 1986-01-07, § 5.4
(`Atari_ST_Engineering_HW_Spec_1986-01-07.pdf`, sha256 93b1670a) : Timer D alimenté en 2,4576 MHz ;
à 8 021 248 Hz, horloge de `src/core/Pacing.hpp`, le calcul 8 × CPU / 2 457 600 donne 26,11 et non 26,08, valeur qui correspond à 8 010 613 Hz), souvent **impaire**. Le saut d'attente posait l'horloge du 68000 sur cette échéance ;
le réveil par la HBL tombait un cycle trop tard et, depuis le réveil quantifié de `2fc53a8`, l'IACK 4 cycles trop tard
(E-clock 6 au lieu de 0). La file compensait alors la mauvaise phase et la trame décrochait, avec une ou deux trames de
rattrapage, d'où les grappes.

**Correction** (`src/core/Cpu68k.cpp`, `g_stopPhase`, défaut ON) : le saut d'attente STOP
avance d'un nombre **pair** de cycles CPU ; une échéance impaire est servie au cycle pair
suivant. Sources : [B] M68000UM Rev 8 § 8 (toutes les durées en nombres pairs de périodes
CLK) ; [D] fx68k.sv:177-197 @ 0602ee46 (séquenceur à micro-cycles de 2 horloges) ; [D] Hatari
gencpu.c:7018 @ f0736b24 (`do_cycles_stop(4)` depuis l'entrée du STOP, que les événements ne
déplacent pas). Ni `extern/moira` ni le modèle de STOP ne changent : seul le saut d'horloge
de NeoST, qui n'existe pas sur le matériel, cesse de déplacer le 68000 hors de sa grille.
`NEOST_STOP_PHASE=0` restaure l'ancien saut (A/B, `tools/env_locks.json`).

**Mesures** (fenêtre 1 300-2 400, ST 1 Mo, `tools/run_closure_intro_guard.py --from 1300
--to 2400`) — trames fautives hors flashs voulus (les paires sombres à période 4 et la fin de
l'effet, présentes chez Hatari aussi) :

| Configuration | Écritures ligne 33 ≠ 468 | Trames fautives | après |
|---|---|---|---|
| TOS 1.02 UK, FDC normal | 86 | 52 | 0 / 0 |
| EmuTOS 192 FR, FDC normal | 130 | 96 | 0 / 0 |
| TOS 1.02 UK, `--fastfdc` | 159 | 85 | 0 / 0 |

Après correction, la liste des trames sombres de TOS 1.02 UK est exactement celle d'Hatari
décalée d'une trame (flashs 1 448-1 525 contre 1 449-1 526, fin 2 327-2 333 contre 2 328-2 334).

**Garde** : `tools/run_closure_intro_guard.py`, palier `full` (8 s au repos, ~37 s machine chargée) — EmuTOS 192 FR, 300
trames (1 700-2 000) capturées une à une ; échoue si l'écriture `pc=$2061A` quitte le cycle 468
sur une seule trame depuis le boot, ou si une trame de la fenêtre s'éteint ou retrouve sa
bordure gauche. Avant correction : 110 écarts et 36 trames fautives dans la fenêtre.

L'étalon `nocooper` a glissé d'une trame avec ce correctif ; `tools/etalons.json` porte l'historique de ses recalages.

**Recette** : [Recettes et diagnostics](#recettes-et-diagnostics) (`NEOST_SYNC_TRACE=1` montre le décrochage sans
capture).

## Cycle 8 (2026-12-05) — STE, Mega STE et WS2 : la ligne stabilisée en haute résolution seule

**Symptôme.** STE et Mega STE (EmuTOS 256 FR, 1 Mo) : petit logo SYNC dédoublé dès la trame
~1 050, grand logo X-DISTING en lanières (plans mêlés) de ~1 300 à ~2 300. STF en état de
réveil 2 (`NEOST_WS=2`) : même chose ; WS1, WS3, WS4 nets. Hatari @ 36a8acf0 net dans les
quatre cas (STE, Mega STE, `--video-timing ws2`).

**Ce que fait la démo.** Elle mesure la machine et l'état de réveil, puis trace chaque ligne
du logo (269 lignes par trame, aucune écriture palette ni compteur) par l'une de deux lignes
plein écran que son auteur décrit (Troed, *Overscan and sync scrolling*, STNICCC 2015,
https://www.stniccc.com/html/down2015/sync.pptx, SHA-256 `0ad3e27d…29fa3f`, diapos 18-19) :

| Machine | Écritures par ligne (`NEOST_SYNC_TRACE`, cycles de ligne) | Diapo |
|---|---|---|
| STE, Mega STE | `hi@0 · 50 Hz@8 · lo@16 · 60 Hz@376` | 18, « optimized fullscreen line » |
| STF WS2 | `hi@4 · 50 Hz@12 · lo@20 · 60 Hz@376` | 18, décalée de 4 |
| STF WS1/3/4 | `hi@0 · med@8 · lo@16 · 50 Hz@24 · 60 Hz@376` | 19, « stabilize somewhere else? » |

Les 230 octets par ligne, le compteur et la RAM lue sont identiques dans les trois cas. Seule
la recopie diffère : NeoST rendait la ligne sans moyenne comme un retrait gauche simple (source
+0, décalage 0) et la ligne à stab moyen comme `LEFT_OFF_MED` (source −2 octets, décalage −4).
Un mot de source en trop ou en moins fait tourner les plans : ce sont les lanières.

La diapo 20 donne l'état annoncé par l'auteur : « ST WS1, WS3, WS4 / ST WS2 – but depending on
Shifter state / STE – maybe (noticed yesterday!) ». Sur pouet
(https://www.pouet.net/prod.php?which=66787), troed écrit le 2016-01-09 l'avoir testée sur deux
STE et trois STF ; Buckethead (2017-02-18) rapporte sur un 1040 STe « small black lines (~32
pixels spaced with the same amount of pixels, repeating every 2 or 3 scanline) », sans nommer
l'écran. Ce défaut-là n'a pas la forme de celui de NeoST (plans mêlés sur tout le logo) ; il
ressemble au sous-état « every other 16 pixels black » du Shifter (diapo 40 ; Troed, *ST STE
Scanlines*, atari-wiki, copie Wayback du 2024-11-07), que personne ne modélise.

**Ce qu'imitent les rustines d'Hatari.** `video.c:1811-1824` (WS2 : retrait gauche, haute à 4,
basse à 20) et `1826-1839` (STE : haute à 0, basse à 16), toutes deux conditionnées par le long
`$32883088` (`move.w a0,(a1)` + `move.w a0,(a0)`) à PC−4, reclassent la ligne en
`LEFT_OFF_MED`, décalage 0 : « the same border as in ws1/3/4, but there's no med res in fact ».
`video.c:3977-3985` recopie ensuite, sur STE seulement, avec `VideoOffset −6` et un scroll de
−10 (STF : −4 et −8), « should be measured on real STE ». Dans le repère de NeoST (`medSrcBytes = VideoOffset + 2`,
`shEff = 4 + scroll`, cf. `Shifter::renderGlueFrame`), ce sont −4 octets de source et un décalage de −6 : c'est sous
cette forme que la suite compare Hatari au RTL et à NeoST. Lecture (déduction, tirée de `shifter_video.v`) : la haute
résolution tenue 16 cycles fait recharger le Shifter comme le ferait la moyenne, et la ligne
stabilisée du STE est décalée d'un mot de plus que celle du STF. La rustine d'Hatari qui reconnaît la ligne par
l'opcode (`video.c:1811-1839`) n'est pas portée dans NeoST.

**Le banc au pixel.** ROM de banc (scratch, non versionnée) qui trace 120 lignes de Closure
sur fx68k + GSTMCU + Shifter MiSTery (`build-rtl/stcpu`, cf. `STCPU_BENCH.md`), comparées
ligne à ligne à NeoST, et localisation de chaque ligne dans la RAM écran (alignement des plans,
colonne d'origine). [E] La ROM et ses sorties ne sont pas versionnées : le tableau n'est pas rouvrable. Ce qui le
rendrait [D] : la forme de Closure ajoutée à `tools/run_stcpu_lines.py`, banc versionné du même modèle.

| Ligne | RTL à la date nominale | RTL décalé de +2 ou +4 cycles |
|---|---|---|
| Classique `hi/lo 0/8 + 60/50 376/384 + stab 444/456` | Autre géométrie que NeoST | **Identique à NeoST** (3 px de bord par ligne, 120 lignes) |
| Closure STE `hi/50/lo 0/8/16` | Identique à l'ancien NeoST (retrait simple) | Source −4 octets, décalage −7 (1 785 px faux, tous colonnes 0-4 et queue) |

À +0 et +6, la ligne classique diffère partout (~46 900 px). La recopie de la ligne classique
est réglée sur de vraies démos ; le RTL n'y concorde qu'avancé de 2 à 4 cycles, comme l'avance
déjà connue de ses écritures (`$FF820A` 3 cycles, palette 4 px : `STCPU_BENCH.md`). Le délai
de la résolution dans `gstshifter.v:150` a d'ailleurs été réglé par l'auteur du RTL sur
Closure (« Closure demo likes it », gstmcu `d14f43b`, 2019 ; [D] `gstshifter.v:151-152` @ gstmcu 4a6db7cc,
la ligne 150 citée est le `end else begin` qui précède). Corrigé de la même avance, le RTL
rend pour la ligne de Closure la source d'Hatari (−4 octets) et un pixel de plus à gauche.
Sensibilité : basse à 20 cycles, autre géométrie ; à 24, ligne instable d'une ligne à l'autre.

**Correction.** `VideoGlue::updateGlueRes` : retrait gauche, haute posée sur la ligne, basse
exactement 16 cycles plus tard → `LEFT_OFF_MED | HI_STAB`, décalage 0, sans regarder le PC.
`Shifter::renderGlueFrame` : `HI_STAB` sur STE/Mega STE → source −4 octets, décalage −7 ;
sur STF → recopie du stab moyen. `NEOST_HISTAB` (1 = STF, 2 = STE, défaut 3) pour l'A/B.
Le reclassement se fait en fin de `updateGlueRes`, après la fenêtre du scroll de 13 px (`LINE_SCROLL_13_CYCLE`), dans
l'ordre d'Hatari : la basse à 20 de WS2 tombe dans cette fenêtre. Sur STE, la recopie d'Hatari (−4 octets, −6) rend
aussi les logos nets ; la valeur retenue (−4 octets, −7) est celle du RTL corrigé, à 1 px d'Hatari. Les trois
hypothèses essayées sont dans l'[archive](archive/CLOSURE_CHANTIER_2026-08.md).

**Résultats.** WS2 : `closure_ws2` égale Hatari ws2 à **0 px** (`--frames 1793` contre VBL 1800,
balayage 1 700-1 900). STE : `closure_ste` égale Hatari STE à 0 px sur l'aire intérieure une
fois décalée d'un pixel (2 450 px sans décalage). Mega STE : même image qu'Hatari aux trames
1 800 et 1 950 (comparaison à l'œil, phases d'animation non appariées).

**Reste [F]** ([TODO](../TODO.md), item « Closure : ligne stabilisée en haute résolution, restes ») : la fenêtre
exacte (16 cycles seulement) ; la géométrie WS2, reprise du stab moyen sans modèle du STF ; le défaut décrit par
Buckethead. Tranché par : une capture de Closure sur un vrai STE et sur un STF en WS2. Le pixel du STE (−7 RTL corrigé contre −6 Hatari),
ouvert à cette date, est mesuré au [Cycle 9](#cycle-9-2026-12-12--mesure-sur-la-capture-dun-vrai-ste).

**Recettes.** [Recettes et diagnostics](#recettes-et-diagnostics).

## Cycle 9 (2026-12-12) : mesure sur la capture d'un vrai STE

La [VideoDB de DHS](HARDWARE_SOURCES.md#vidéos-de-vrais-atari--videodb-de-dhs) (n° 799, « Capture source : Atari STe composite video », YouTube `w1h-LmqgGZU`, 1080p à 50 images/s) montre
la démo entière sur un vrai STE. Le grand logo y est net : la haute résolution tenue 16 cycles stabilise bien la ligne.

**Étalonnage.** La page de texte n'a aucune ligne truquée. Ajustée sur l'image de NeoST par corrélation, elle donne
3,5764 px de vidéo par pixel ST en largeur, 3,962 en hauteur ; les trois tiers de l'écran s'accordent à 0,05 px.

**Logo.** Six images, de 25 à 44 s, retrouvées sans ambiguïté dans la suite de NeoST (période de 512 trames, corrélation
0,990 à 0,996). Seul le décalage horizontal est libre :

| Géométrie | Écart avec le vrai STE |
|---|---|
| NeoST, −4 octets et −7 px | 0,15 à 0,2 px, de la colonne 0 à la colonne 368 |
| Hatari @ 36a8acf0, `VideoOffset −6` / scroll −10 (`video.c:3977-3985`), soit −4 octets et −6 px dans le repère de NeoST : un pixel plus à droite | 0,8 px |

**Bordure droite.** Le logo remplit la ligne jusqu'à la colonne 416 ± 0,3, alors que la page blanche continue au-delà : c'est
la fin de l'image, pas celle de la capture. NeoST laissait 11 colonnes de fond, reprises d'Hatari ; elles sont
retirées, et le contenu de ces colonnes concorde. [A] rapporté : VideoDB de DHS n° 799, capture composite d'un
Atari STe (`data/dhs_videodb_atari.tsv`, YouTube `w1h-LmqgGZU`), pour l'étalonnage, le logo et la bordure droite de
cette section ; mesure faite sur la vidéo. [F] Pixel absolu par rapport à la synchro : le
composite ne le donne pas.

## Cycle 10 (2026-12-14) : les lignes masquées chargent toujours le Shifter

Sur 1040 STE, 1 Mio, TOS 1.62 FR et FDC normal, le logo SYNC (trame 1160), le grand
X-DISTING (2060) et le défileur à bandes BIGSCROLL (4900) sortaient avec des plans mêlés.
Le défaut disparaissait avec la recopie (`NEOST_SHIFTER_MODEL=0`). Hatari @ 36a8acf0 affiche
les trois scènes avec les lettres lisibles sur la même configuration.

La trace autour du défileur montre plusieurs lignes de calage avec `BLANK` et un DE actif entre
les bandes. À la trame 4900, la ligne 80 lit par exemple 184 octets. Le compteur avançait,
mais le modèle du Shifter ne recevait aucun mot sur ces lignes. [D-RTL] Dans
`gstshifter.v:207-221, 263-265 @ 4a6db7cc`, `LOAD` alimente les registres et `BLANK_N`
masque séparément les sorties RGB. Le modèle reçoit désormais les mots même sous `BLANK`.
Les lignes sans DE et le VBlank gardent leur traitement. Le niveau RGB exact pendant le
masquage reste une question distincte : noir chez NeoST, [B] schémas C070231 f. 2, C070787 f. 3, C300780-001 f. 4 et
STe Field Service Manual p. 10, item « Couleur des lignes masquées » des
[écarts voulus](HATARI_DIVERGENCES.md#vidéo--écarts-voulus-ne-pas-réaligner).

Sur les trois trames TOS 1.62 FR ci-dessus, l'écart avec la recopie passe de 3 393, 58 850
et 33 756 pixels à 0, 0 et 84. Les empreintes CPU relevées toutes les 100 trames jusqu'à
2700 restent identiques. Les empreintes machine incluent l'état sauvegardé du Shifter.

La suite pixel garde le défileur sur STF WS3 et STE (`closure_bigscroll_st` et
`closure_bigscroll_ste`), ainsi que deux trames STE où le défaut touchait les logos
(`closure_sync_ste`, `closure_xdisting_ste`). Les quatre snapshots utilisent EmuTOS
et le FDC normal.

## Recettes et diagnostics

### Lancer la démo avec ses traces

Monter une copie : l'émulateur écrit dans l'image montée.

```sh
cp disks/etalons/closure.msa "$TMPDIR/closure.msa"
# NeoST — traces mesure/écritures/Glue :
NEOST_VC_TRACE=1 NEOST_WRITE_DIAG=1 NEOST_GLUE_DIAG=1 \
  ./build/neost-headless roms/etos192fr.img --machine st --mem 1m \
  --disk "$TMPDIR/closure.msa" --frames 400 --fastfdc 2> neost.log
# Hatari oracle (mêmes trames ; extern/hatari est local, hors Git) :
extern/hatari/build/src/hatari --machine st --tos roms/etos192fr.img \
  --memsize 1 --disk-a "$TMPDIR/closure.msa" --fast-forward on --fastfdc on \
  --run-vbls 400 --trace video_addr,video_sync,video_res 2> hatari.log
# Point de comparaison validé (relevé sous tos102uk, ROM privée) : lectures pc=$2053A,
# ligne 34, X=336/348 → $8C/$92 sur la phase paire 500/504, $00 ailleurs — IDENTIQUE des deux côtés.
```

- Garde des trames isolées : `python3 tools/run_closure_intro_guard.py --from 1300 --to 2400` (Cycle 7).
- `NEOST_SYNC_TRACE=1` suffit à voir un décrochage de calage sans capture ; côté Hatari
  `--trace video_sync,video_hbl` (≈ 1,2 Go pour 1 900 trames : filtrer au fil de l'eau).
- Masques par ligne : `NEOST_RENDER_TRACE=0 NEOST_RENDER_ALL=1` sur un `--load-state` d'une trame. La capture d'une
  trame rejouée depuis un état sort noire : prendre la capture d'un run continu.
- Croisement ligne sondée ↔ tic Timer B : côté NeoST, `[WDIAG] freq val=00 line=N cyc=37x` puis `[TB] line=N pos=P` ;
  côté Hatari, `--trace video_hbl,video_sync` puis `sync=0x00 …video_hbl_w=N` et `EndLine TB N …line_cyc=P`.
- ⚠ Convention de trame : `--dump-at N` de NeoST correspond à `b VBL=N+1` chez Hatari.
- ⚠ Hatari n'est pas déterministe d'un run à l'autre sur cette démo :
  [Closure — 1 Mo requis, Hatari non déterministe](#closure--1-mo-requis-hatari-non-déterministe).

### Recettes côté Hatari

```sh
# AVI oracle par trame (1 image PNG = 1 VBL, fiable pour aligner) :
hatari ... --run-vbls 3000 --avirecord on --avi-file o.avi --avi-vcodec png \
  --statusbar off --crop on     # ⚠ --avirecord veut un bool ; --crop, pas --screen-crop
# savebin au breakpoint : adresses/longueurs EN $HEX sinon lues en décimal :
#   b VBL = 1501 :once :file dump.cmd   ; dump.cmd : savebin f.bin $e0000 $c000 + c
# ⚠ le run --parse reste au prompt debugger après le breakpoint : lancer avec
#   timeout et récupérer les fichiers — le savebin, lui, est bien écrit.
# Couplage base↔couleurs par trame : --trace video_color,video_hbl et segmenter
#   sur « restart video counter 0x... » (= base de la trame SUIVANTE).
# Capture à une trame : b VBL = N :once :file f.cmd   ; f.cmd : screenshot <png>
#   (sans déplacer HOME).
```

Pendant le Cycle 6, Hatari a été instrumenté localement : `[LADDR]` dans `Video_CopyScreenLineColor`
(`extern/hatari/src/video.c`, sous `HATARI_LINE_ADDR=1`, marqué « NEOST TEMP for closure ») donne l'adresse du raster
à chaque ligne, donc les octets consommés par ligne ; ces deltas ne dépendent pas de l'ancrage du boot. `extern/hatari`
est hors Git : l'instrumentation est à refaire si elle n'y est plus.

### Diagnostics de NeoST

Tous sont dans le dépôt et coûtent zéro hors activation (`tools/env_locks.json` les classe).

| Variable | Trace | Fichier |
| --- | --- | --- |
| `NEOST_SYNC_TRACE=1` | écritures `$FF820A`/`$FF8260` avec ligne et cycle | `src/core/VideoGlue.cpp` |
| `NEOST_WRITE_DIAG=1` | `[WDIAG]` : valeur, ligne, cycle, `into`, PC de chaque écriture freq/res | `src/core/VideoGlue.cpp` |
| `NEOST_GLUE_DIAG=1` | `[GLUP]` : chaque écriture rejouée par la Glue, masque, DE, startHBL/endHBL/vo/refresh | `src/core/VideoGlue.cpp` |
| `NEOST_VC_TRACE=1` | `[VC]` : lectures du compteur vidéo datées, dispStart/disp2/la/sw/startHBL, tampon `syncWrites_` | `src/core/VideoCounter.cpp`, `Shifter.cpp` |
| `NEOST_LLEN_DUMP=1` | `[LLD]` : longueur réelle de chaque ligne | `src/core/VideoGlue.cpp` |
| `NEOST_TB_TRACE=1` | `[TB]` : tirs du Timer B (ligne, position, position vue par la Glue), émis après la revérification | `src/core/Machine.cpp` |
| `NEOST_MFPRD_DIAG=1` | lectures TADR/TBDR datées | `src/io/Mfp.cpp` |
| `NEOST_COL_DIAG=1` | `[COL]` : écritures palette avec base de trame, `into`, idx, col ; appariable au `--trace video_color` d'Hatari (filtrer les écritures transitoires d'octet haut : dernier write par cycle) | `src/core/Shifter.cpp` |
| `NEOST_RENDER_TRACE=<trame>` | `[render]` : snap/snapLen/gbytes par ligne ; `NEOST_RENDER_ALL=1` pour toutes les lignes | `src/core/Shifter.cpp` |
| `NEOST_WATCH=<hex>` | `[WATCH]` : écritures RAM datées dans une fenêtre | `src/core/Machine.cpp`, `Bus.hpp`, `Bus.cpp` |

Bascules A/B, qui changent le rendu ou le timing : `NEOST_SYNC_MODE=0` (datation `fcRaw + 2` constante, Cycle 5),
`NEOST_NO_SNAP=1` (neutralise `lineSnap_`, repli sur la RAM de fin de trame ; `src/core/VideoCounter.cpp`),
`NEOST_STOP_PHASE=0` (ancien saut STOP, Cycle 7), `NEOST_HISTAB` (1 = STF, 2 = STE, défaut 3, Cycle 8),
`NEOST_SHIFTER_MODEL=0` (ancienne recopie, Cycle 10), `NEOST_WS=2` (état de réveil du STF).
