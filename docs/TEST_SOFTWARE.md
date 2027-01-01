# Logiciels étalons — cas limites d'émulation

> (c) 2026 VERHILLE Arnaud — catalogue des jeux, démos et suites de test qui poussent un émulateur ST
> dans ses retranchements, classés par **sous-système** matériel, avec la recette de chacun.
>
> L'ouvrir pour choisir un titre qui exerce un effet donné, rejouer un étalon ou savoir ce que vaut
> son verdict. Ailleurs : grades des preuves dans [`CLAUDE.md` § Grades](../CLAUDE.md#grades), échelon
> d'un verdict dans [`REFERENCE_LADDER.md`](REFERENCE_LADDER.md), oracle Hatari dans
> [`HATARI_AUTOMATION.md`](HATARI_AUTOMATION.md), instant d'IRQ au cycle dans
> [`CYCLE_ACCURACY.md`](CYCLE_ACCURACY.md), options du headless et paliers dans
> [`DEV.md`](../DEV.md#débogage-headless-loutil-n1), chantiers dans [`TODO.md`](../TODO.md).

Sommaire :

- Règles de la suite : [compatibilité](#compatibilité--tos-et-disquettes-sources-inchangés),
  [50/60 Hz](#fréquence-5060-hz-fixée-par-la-rom), [couverture](#couverture-de-la-suite-par-machine),
  [ROM libres et ROM Atari](#rom-libres-et-rom-atari--échec-ou-saut-recensé),
  [`--disk-ro`](#--disk-ro--images-disquette-en-lecture-seule-pendant-un-essai).
- Étalons par sous-système : [sondes `blankline_*`](#sondes-blankline_--lignes-masquées-blank--no_de--stop),
  [Shifter](#shifter-et-synchro-cpu-vidéo), [MFP](#mfp-68901-et-interruptions),
  [YM2149](#ym2149-psg-et-digidrums-pcm), [disquette](#contrôleur-disquette-wd1772-et-protections),
  [MIDI](#séquenceurs-midi--cubase-lite-joue-un-smf-2026-08-23),
  [réseau](#réseau--installer-sting-ethernec--nat-modem), [blitter](#tests-blitter-de-cyprian-2026-12-10).
- Corpus : [démos ST/STE](#démos-stste-en-étalon--portée-de-chaque-verdict),
  [démos Falcon et TT](#démos-falcon-et-tt-2026-12-04), [DSP](#falcon--dsp56001-et-crossbar),
  [FAT32](#pilote-fat32-de-tos-2026-12-15), [systèmes réels](#tt-et-falcon--systèmes-et-pilotes-réels),
  [Vroom](#vroom-ste--parcours-de-jeu-couverts).
- Harnais : [suite headless](#suite-headless-neost-toolsrun_etalonspy),
  [passe sur de vrais titres](#passe-sur-de-vrais-titres-toolscompare_titlespy),
  [micro-tests externes](#suites-de-micro-tests-externes-hatari-wsdetect).

⚠ **Redistribution** : seules les démos freeware (Cuddly Demos, Union Demo, suites de test
HW) sont rapatriables via `tools/fetch_disk.py` (domaine public / freeware). Les jeux
commerciaux (Dungeon Master, Xenon 2, Arkanoid, Enchanted Land, Turrican) ne le sont PAS —
tester avec ses propres images.

## Compatibilité : TOS et disquettes sources inchangés

**Compatibilité : TOS et disquettes sources inchangés.** Un jeu qui fonctionne
dans Hatari à configuration équivalente doit aussi fonctionner dans NeoST.
Corriger l'émulateur à partir d'un écart reproduit ; ne pas réparer le média ou
le TOS pour déclarer le jeu compatible. `compare_titles.py` vérifie les SHA-256
des sources avant/après et conserve les journaux ; les écritures du logiciel
émulé restent dans les copies de travail. Un halt CPU ou une capture manquante
invalide un rejeu. Les entrées `diagnostic` sont exclues de la suite normale :
un échec partagé avec Hatari est une observation, pas une compatibilité validée.

### Contrôler les verdicts de rejeu

`python3 tools/check_replay_cases.py` exécute 100 cas synthétiques en six groupes,
sans ROM ni jeu. Le palier rapide les reprend dans `check-game-replays`.

Dans un manifeste, chaque `id` est une chaîne non vide, unique et sans virgule
(`--only` sépare les identifiants par des virgules). `diagnostic` est un booléen JSON.
Le lecteur refuse les clés JSON en double. Une erreur de sélection rend le code 2.

Pour une comparaison Hatari, `frames` énumère des entiers strictement positifs et
distincts. Le résumé doit contenir un seul résultat au nom de la disquette demandée,
les deux indicateurs d’arrêt CPU et exactement les trames demandées. Chaque différence
doit être comprise entre 0 et 100 et ne pas dépasser `max_diff`. Les valeurs de
`scene_hashes` sont des empreintes SHA-256 RGB de 64 chiffres hexadécimaux minuscules.
Un résumé absent ou illisible fait échouer la partie concernée. Les autres continuent.

Pour les instantanés natifs, chaque disquette fournie par `--disk`, `--diskb` ou
`--disk-at` est copiée dans le dossier temporaire du parcours. Une réinsertion
réutilise la même copie. Sans `--disk`, le lecteur A démarre vide.
Le banc supprime toute capture précédente avant de demander la capture finale.

## Fréquence 50/60 Hz fixée par la ROM

**C'est la ROM TOS qui fixe la fréquence de balayage au boot**, et cela change l'image
affichée par les démos :

| ROM | Fréquence |
|-----|-----------|
| suffixes **`uk` / `fr` / `de` / `es`** (`tos102uk`, `tos162uk`, `tos206fr`, `etos192fr`, `etos256fr`…) | **50 Hz — PAL** |
| suffixe **`us`** (`tos102us`, `tos162us`, `tos206us`, `etos192us`, `etos256us`) | **60 Hz — NTSC** |

Vérification en une commande — `./build/neost-headless roms/<rom>.img --frames 120`
affiche `[headless] video: 416x276 @ NN Hz`.

**Conséquence mesurée (2026-08-01)** : les images **Spectrum 512** de
`spectrum_512_auto_diapo.st` sont calculées pour le 50 Hz. Sous une ROM NTSC, les
commutations de palette par ligne ne tombent plus au bon endroit : l'image sort
**déchirée/tramée** au lieu du dégradé 512 couleurs — **sur ST comme sur STE**, et
**à l'identique sous Hatari (0 px des deux côtés)**. C'est donc FIDÈLE, pas un bug ;
le remède est une ROM européenne (`tos102uk`, `tos102fr`, `tos162uk`…). Repères d'aire non-noire pour la diapo « coucher de
soleil » : **0,555 = rendu correct (PAL)**, **0,475 = déchiré (NTSC)**.

La règle et les ROM par défaut : [`CLAUDE.md` § Disquettes & ROM](../CLAUDE.md#disquettes--rom).

## Couverture de la suite par machine

La répartition des étalons par machine, par mémoire et par ROM est tenue dans le `_comment` de
`tools/etalons.json`, recompté par `tools/check_doc_claims.py` ; l'échelon de chacun est dans
[Les échelons](REFERENCE_LADDER.md#les-échelons). Les nouveaux étalons de démo utilisent 1 ou 2 Mo
et des TOS Atari privés. Le MegaSTE reste gardé par `tools/run_megaste_diag.py`, hors manifeste.
Une suite verte ne prouve rien hors de ces
configurations : devant un rapport « ça plante dans le GUI », commencer par lire
`neost.cfg` et rejouer la scène avec `--from-cfg neost.cfg --disk <image>`
(+ `--shot-every N PRÉFIXE` pour voir *où* ça casse) avant de soupçonner une
régression. Vérifié le 2026-08-01 : No Cooper, Cuddly Demos, Enchanted Land et
Lethal Xcess « en panne » tournaient en `machine=megast` — tous corrects en `st`.

No Cooper halte en `machine=megast` comme sous Hatari (double faute de bus en `$FF820F`, que le
chipset IMP du Mega ST fait fauter — [D] Hatari `ioMem.c:152-172 @ 36a8acf0`, qui attribue par convention l'IMP au Mega ST
et le Ricoh au ST alors que les deux chipsets existent sur les deux modèles ; aucune mesure sur machine, [F] tant
qu'un Mega ST à chipset IMP n'a pas lu `$FF820F`) : [tableau de tête de CASE_STUDIES.md](CASE_STUDIES.md#cas-tranchés--diagnostics-de-terrain), ligne
« No Cooper (1984) en `machine=megast` », avec la recette d'injection clavier.

## Sondes `blankline_*` : lignes masquées BLANK / NO_DE / STOP

`tools/make_blankline_test.py` génère des secteurs de boot autonomes libres,
sur EmuTOS PAL : huit sondes `blankline_{blank,node,node_late,stop}_{st,ste}`, puis huit sondes
NO_SYNC / SYNC_HIGH décrites sous le tableau.
Le motif RAM contient des longs successifs : un compteur vidéo qui avance
sur une ligne NO_DE ou se fige sur une ligne BLANK décale les pixels suivants.
Le fond vert distingue la palette 0 du noir. Aucune écriture palette dans
le handler : les sondes NO_DE et STOP_MIDDLE exercent le déclenchement du
rendu final sans extension de bordure.

Seize sondes en tout (`tools/etalons.json`), chacune en `_st` sous `etos192fr` et en `_ste` sous
`etos256fr` : sous `etos192fr` (TOS 1.04), `Machine::adjustMachineForTos` rétrograde un STE en ST.
La VBL depuis STOP laisse plusieurs phases de quatre cycles : `oracle_scan` cherche uniquement une
image identique, sans tolérance pixel. Aucune référence Hatari n'est admise avec une tolérance pour absorber le résidu de STOP_MIDDLE.

| Sonde | Ce qu'elle contraint | `ref_kind` (`_st`, `_ste`) | Écart connu avec Hatari |
|---|---|---|---|
| `blankline_blank` | Ligne BLANK : un compteur vidéo qui s'y fige décale les pixels suivants | `hatari`, `hatari` | Sur STE, aucune phase ne donne le BLANK du STF. [Écart ouvert « STE : écriture 60 Hz aux cycles 32-36 »](HATARI_DIVERGENCES.md#2-vidéo-glue-mmu-shifter--shiftercpp-videogluecpp-videocountercpp--videoc-spec512c) ; les 204 px d'une ligne aux phases `left+2` sont un artefact de recopie d'Hatari (« Lignes 60 Hz isolées ») |
| `blankline_node` | Ligne NO_DE : un compteur vidéo qui y avance décale les pixels suivants | `hatari`, `hatari` | 0 px ; `_ste` identique au `_st` (timings communs) |
| `blankline_node_late` | NO_DE par impulsion tardive : elle atteint la fenêtre du STF, pas celle du STE (préchargement déjà commencé). [D] Hatari `video.c:2308-2317` (STF, jusqu'à `HDE_On_Low_50`) et `2506-2515` (STE, jusqu'à `Preload_Start_Low_50` = 40, l. 1025) `@ 36a8acf0`. Écart : sur STE, NeoST ne suit pas cette borne et garde « no DE » jusqu'à 56 (entrée citée à droite) | `hatari`, `rtl` | `_st` : 0 px. L'image STE diffère de celle du STF de 10 714 px ; sur STE, écart voulu avec Hatari, « STE : impulsion hi-res tardive (40,56] » du même § 2 |
| `blankline_stop` | STOP_MIDDLE : DE raccourci, 54 octets consommés (160 − 106). [D] Hatari `video.c:484`, `2688-2694` et `4074-4078 @ 36a8acf0` | `snapshot`, `rtl` | Hatari rend trois pixels de plus au dernier groupe de plans, même résultat sur 61 captures par machine : [« Résidu STOP_MIDDLE de trois pixels », tranché le 2026-11-12](HATARI_DIVERGENCES.md#2-vidéo-glue-mmu-shifter--shiftercpp-videogluecpp-videocountercpp--videoc-spec512c) |
| `blankline_nosync`, `blankline_sync_high` | Impulsion hi-res avant HSYNC ou pendant celui-ci : DE inhibé sur la ligne suivante. [D] Hatari `video.c:2717-2739 @ 36a8acf0` ; pour HSYNC manqué sur STF, [relevé de ljbk](ATARI_FORUM_MESURES.md#hsync-manqué) | `hatari`, `hatari` | 0 px ; `_ste` identiques aux `_st` |
| `blankline_nosync_cancel`, `blankline_sync_high_cancel` | Même impulsion, retour assez tôt : l'effet est annulé. [D] Hatari `video.c:2840-2862 @ 36a8acf0` | `hatari`, `hatari` | 0 px ; `_ste` identiques aux `_st` |

Couleur des lignes masquées : BLANK et VBLANK sortent noirs quelle que soit la palette
(`src/core/Shifter.cpp`, `lineBlank`) ; NO_DE et STOP_MIDDLE gardent la palette 0. L'accord avec
Hatari ne valide pas une couleur physique : [« Couleur des lignes masquées »](HATARI_DIVERGENCES.md#2-vidéo-glue-mmu-shifter--shiftercpp-videogluecpp-videocountercpp--videoc-spec512c),
[ce qui reste à mesurer](CYCLE_ACCURACY.md#lignes-masquées-blank-no_de-stop_middle--ce-qui-reste-à-mesurer).

Sondes `blankline_{nosync,nosync_cancel,sync_high,sync_high_cancel}_{st,ste}`.
Une impulsion hi-res avant HSYNC ou pendant celui-ci inhibe DE sur la ligne
suivante ; le retour assez tôt annule l'effet. L'image contraint le masquage,
l'adresse accumulée et la ligne ajoutée au bas de l'affichage. Les mêmes
séquences dans `glueSelfTest` vérifient aussi la fenêtre de comptage Timer B,
les 32 000 octets consommés au total et l'identité des décisions live/replay.
Ce sont des comparaisons au modèle d'Hatari, pas des mesures électriques.
Les témoins annulés réécrivent la même couleur après l'impulsion pour forcer
le rendu final : une extension basse oubliée doit rester visible même si le
masque de la ligne suivante a été correctement annulé. Cette réécriture ne
change pas l'image correcte.

## ROM libres et ROM Atari : échec ou saut recensé

Un étalon dont la ROM est **absente** ne se comporte pas de la même façon selon la ROM
(`rom_is_free()`, `tools/run_etalons.py`) :

| ROM | Absente ⇒ | Pourquoi |
|-----|-----------|----------|
| `roms/etos*.img` (EmuTOS, libre) | **ÉCHEC** | elle est livrée avec le dépôt : son absence est une casse. |
| toute autre (`tos*.img`, Atari) | **SKIP recensé** | non redistribuable : le dépôt ne peut pas garantir sa présence. |

Le SKIP n'est jamais silencieux — la suite imprime un bloc
« ⚠ NON EXÉCUTÉS — ROM propriétaire absente (N) : … » et le code de sortie reste 0.

La règle vaut pour toutes les sous-suites de `run_all.py`, et elle remonte jusqu'au bilan :

| Sous-suite | Palier | Dépendance propriétaire | Traitement |
|-----------|--------|-------------------------|-----------|
| `run_selftests.py` (`diag_cart`) | `fast` | *(plus aucune)* — passée sur `etos192fr` | — |
| `run_cyclebench.py` | `fast` | *(plus aucune)* — passée sur `etos192fr` | — |
| `run_midi_sequencer.py` | `fast` | TOS 1.04 FR **et** Cubase Lite | **SKIP recensé**, sortie **77** |
| `run_megaste_diag.py` | `full` | TOS 2.06 + cartouche Field Service | **SKIP recensé**, sortie **77** |
| `run_etalons.py` | `fast` et `full` | étalons sur ROM Atari (décompte par ROM : `_comment` de `tools/etalons.json`) | SKIP recensé par étalon (`rom_is_free`), bloc « NON EXÉCUTÉS » |

**Code de sortie 77 = « sauté, recensé »** : ni succès ni échec. `run_all.py` le distingue
et termine par « TOUS LES PALIERS OK — **COUVERTURE AMPUTÉE** », en listant les étapes
qui n'ont rien vérifié.

⚠ Les **3 étalons Spectrum 512 ne sont PAS migrables** — RÉFUTÉ À L'ORACLE le 2026-08-28,
ne pas retenter. Le disque `spectrum_512_auto_diapo.st` n'a **pas de secteur de boot
exécutable** (somme des 256 mots = $FB35, pas $1234) : la diapo est lancée par le dossier
`AUTO` (`SYNC.PRG` + `SPSLIDE8.PRG`). Sous EmuTOS le programme AUTO démarre (écran noir,
glyphes rouges illisibles vers la trame 350) puis abandonne, et le bureau GEM apparaît —
écran figé de la trame 600 à la fin. Ce n'est **pas** un bug NeoST : **Hatari + `etos192fr`
rend le même bureau** (22 px d'écart, tous dans la bande de la LED disquette d'Hatari) ;
`etos256fr` échoue identiquement. Ils restent donc sur `tos102uk` / `tos162us`, et se
sautent proprement sans ces ROM. **Leur couverture est RENDUE** depuis le 2026-08-28 par
`spec512_bands`, étalon **généré** (`tools/make_spec512_test.py`) : secteur de boot
autonome, écran entièrement à l'index 1, `palette[1]` martelée trois fois par ~100
cycles. La position horizontale de chaque bascule dépend du cycle exact de l'écriture —
**0 px contre l'oracle Hatari**, sur ROM libre. ⚠ Son image n'est pas statique (période
de 4 trames : la boucle et la trame ne sont pas commensurables) ; c'est sans conséquence,
NeoST est déterministe et l'oracle a sa fenêtre de scan. Depuis le 2026-10-20,
`spec512_view` (`tools/make_spec512_view.py`) rend aussi le motif d'un VRAI
visualiseur : 48 couleurs par ligne, les 16 registres rechargés trois fois par ligne
par rafales `movem.l`, `palette[0]` compris. **0 px contre l'oracle**, re-dérivé deux
fois ; `NEOST_RAM_SLOT=0` le fait rougir de 82 152 px.

## `--disk-ro` : images disquette en lecture seule pendant un essai

`neost-headless --disk-ro` : les écritures secteur de la machine invitée restent dans
l'image **en RAM** ; le fichier hôte (`.st`, `.msa`, `.dim`, et l'overlay `.wd1772` d'une
STX) n'est jamais réécrit. Ce n'est **pas** une protection en écriture — le programme
relit ce qu'il a écrit, donc l'émulation est inchangée ; c'est le *write-through* vers le
fichier qui est coupé.

Raison d'être : une écriture de la machine invitée dans une image suivie par git ferait dériver
en silence la donnée d'entrée d'un étalon.

Qui l'utilise : `run_etalons.py` sur **toutes** ses captures, et `run_megaste_diag.py`, qui
**échoue** si ses images sacrificielles ont bougé d'un octet — c'est le garde-fou de bout
en bout (palier `full`). Au palier `fast`, `check_headless_options.py` ne vérifie que
l'existence et l'annonce de l'option : aucun programme invité n'y écrit sur disquette.

⚠ Hors périmètre : les images **ACSI** (`--acsi`, `--sd1/2`) et le disque **GEMDOS**
(`--gemdos`) écrivent toujours sur l'hôte. Une image ACSI se protège en la copiant.

## Shifter et synchro CPU-vidéo

Le ST n'a ni scrolling matériel, ni split-screen, ni copper : tout passe par la
réécriture des registres Shifter (fréquence 50/60/71 Hz, résolution, palette) à des
cycles précis du 68000 PENDANT le balayage. Fichiers NeoST et Hatari de ce sous-système : [correspondance](HATARI_MAPPING.md).

Ordre de débogage conseillé pour l'affichage, du plus simple au plus violent, chaque étape supposant
la précédente acquise : Spectrum 512 (stabilité de la palette par ligne, synchro CPU↔faisceau de
base), The Cuddly Demos (suppression des 4 bordures, timings HSYNC/VSYNC), Enchanted Land
(sync-scroll horizontal, bascule 50/60 Hz au cycle exact).

| Étalon | Éditeur | Mécanisme | Cas limite testé | Étalons du manifeste |
|--------|---------|-----------|------------------|----------------------|
| **Spectrum 512** | Inshape | Réécrit la palette plusieurs fois par ligne → >512 couleurs affichées | Synchro cycle-près `MOVE.W` ↔ position du faisceau. Défaut : couleurs décalées verticalement, bandes/flicker | `spectrum512_diapo`, `spectrum512_diapo2` (ST) et `spectrum512_diapo_ste` (STE) : 0 px contre Hatari, sans flicker ; `spec512_bands` et `spec512_view` sur ROM libre. [Re-rendu à palette roulante](IMPLEMENTED.md#vidéo-shifter) |
| **Enchanted Land** | Thalion | Scrolling horizontal pixel-près SANS Blitter : bascule 50↔60 Hz en fin de ligne pour tromper le compteur d'adresse interne du Shifter et décaler l'adresse de base | 1 cycle d'erreur → écran qui saute/déchire ou plante. Exige la géométrie variable EN COURS de trame | — |
| **No Cooper** | 1984, 1989 | Écran **greetings** : page med-res 4 bordures ouvertes (chaque ligne : hi@0/lo@12/**MED@20** + 60/50@376/384 + stab@444/456) ; écran principal : nappe raster bord à bord + scrolltext 2 px/trame | Cas d'école `Video_WriteToGlueRes` — **✅ V2 VALIDÉ 0 px vs oracle (2026-07-08)** | `nocooper` (écran principal, `--frames 6931`) et `nocooper_greetings` (`ref_kind: snapshot`, oracle archivé `nocooper_greetings_oracle.png` à 0 px, 5 espaces datés, `--frames 29700`) ; disque versionné (`disks/etalons/nocooper.msa`), les deux sous EmuTOS (`etos192fr`) |
| **The Cuddly Demos** | The Carebears (TCB), 1989 | 1ʳᵉ démo à ouvrir les **4 bordures** (haut/bas/gauche/droite) simultanément : boucles de NOP calibrées qui commutent la fréquence au moment où le canon atteint les limites de l'affichage standard. Le robot du menu est dessiné puis **effacé en course avec le faisceau** (un seul buffer) : seul un rendu échantillonné PAR LIGNE le voit (cf. `lineSnap_`, `core/VideoGlue.cpp`) | Précision des timings de génération HSYNC/VSYNC + tampons internes Shifter | `cuddly_demos` (`ref_kind: hatari`, `etos192fr`, `--frames 3655`, `disks/etalons/cuddly_demos.msa`) |
| **Closure** | Sync | Démo moderne à **rasters fins** : la palette est réécrite en cours de ligne sur des écrans denses (64→129 couleurs, puis **153 couleurs** sur la « photo fée » vers la trame 10500). Se joue en **ST + 1 Mo** ; sur **STE** et en **WS2**, la démo trace son logo par une autre ligne plein écran (haute tenue 16 cycles, sans moyenne), portée le 2026-12-05 : [CLOSURE_CHANTIER § Cycle 8](CLOSURE_CHANTIER.md#cycle-8-2026-12-05--ste-mega-ste-et-ws2--la-ligne-stabilisée-en-haute-résolution-seule) | Retrait gauche MED (`LEFT_OFF_MED`, « remove left + med stab » qu'Hatari nomme d'après cette démo, `video.c:3974-3997`). Reste 0,02 % d'écart à l'oracle : 27 px, tous sur la ligne 0 (`HATARI_DIVERGENCES.md` § 2, « Première ligne quand la bordure haute est retirée (A41) ») | `closure` (écran 153 couleurs, `--frames 10501`, ST 1 Mo, `etos192fr`) : `ref_kind: snapshot`, avec l'oracle commis à côté (`tests/reference/closure_oracle.png`) pour re-mesurer l'écart sans relancer Hatari ; disque versionné (`disks/etalons/closure.msa`), ~20 s. `closure_ste` (STE, `etos256fr`, trame 1790) : `snapshot`. `closure_ws2` (`NEOST_WS=2`, trame 1793) : `hatari`, 0 px contre Hatari ws2. Enquête et recettes : [CLOSURE_CHANTIER.md](CLOSURE_CHANTIER.md) |

### Quirk connu — PAS un bug d'émulation

- **Spectrum 512 sous ROM NTSC** : images déchirées, à l'identique sous Hatari. Voir
  [Fréquence 50/60 Hz fixée par la ROM](#fréquence-5060-hz-fixée-par-la-rom).

- **`overscan_top`** reste `ref_kind: snapshot` : ses 144 px d'écart à l'oracle sont un artefact de
  recopie d'Hatari sur les lignes de transition 60 Hz (`left+2 / right-2`), là où NeoST rend le
  décalage physique de 4 px. Détail et arithmétique : [HATARI_DIVERGENCES § 2](HATARI_DIVERGENCES.md#2-vidéo-glue-mmu-shifter--shiftercpp-videogluecpp-videocountercpp--videoc-spec512c),
  « Lignes 60 Hz isolées `left+2 / right-2` (A40) ».

- **Captain Blood** (ERE, crack 42-Crew anglais) : « KEYBOARD PROBLEM » sous TOS français, à
  l'identique sous Hatari ; lancer ce crack avec un TOS US/UK (`tos102uk`).
  [Tableau de tête de CASE_STUDIES.md](CASE_STUDIES.md#cas-tranchés--diagnostics-de-terrain), ligne « Captain Blood (1988) ».

## MFP 68901 et interruptions

Timers et IRQ poussés à fréquences extrêmes (rasters, musique, digidrums). Fichiers NeoST et Hatari de ce sous-système : [correspondance](HATARI_MAPPING.md).

| Étalon | Mécanisme | Cas limite testé |
|--------|-----------|------------------|
| **The Union Demo** (menu) | Timer B = IRQ par ligne de balayage (rasters/lignes de couleur) **+** Timer A = musique en fond | Priorité des IRQ, latence de prise en compte de l'exception 68000, **réentrance** (IRQ pendant IRQ). Défaut : blocage CPU (Line F / Bus Error) |

Étalon `union_demo` (`ref_kind: snapshot`, `tos102uk`). Instant de prise d'IRQ au cycle : [CYCLE_ACCURACY.md](CYCLE_ACCURACY.md).

## YM2149 PSG et digidrums (PCM)

Le YM2149 ne sait pas jouer d'échantillons : les jeux émulent une voix numérique en
modulant le **volume** des canaux à très haute fréquence, cadencé par le **Timer A** du
MFP (souvent >8 kHz). Fichiers NeoST et Hatari de ce sous-système : [correspondance](HATARI_MAPPING.md).

| Étalon | Mécanisme | Cas limite testé |
|--------|-----------|------------------|
| **Xenon 2: Megablast**, **Turrican** (musiques J. Hippel / D. Whittaker) | Volume des canaux YM réécrit à chaque IRQ Timer A → voix/percussions PCM | Synchro MFP↔YM2149 parfaite. Défaut : aliasing sévère, craquements, dérive de la hauteur tonale |

## Contrôleur disquette WD1772 et protections

Les protections (souvent Rob Northen) exploitent des caractéristiques PHYSIQUES non
standards du flux magnétique, qu'une émulation WD1772 « haut niveau » (logique) ne
reproduit pas. Fichiers NeoST et Hatari de ce sous-système : [correspondance](HATARI_MAPPING.md). Le format STX est pris en charge (`io/StxImage`, étape `stx-test`).

| Étalon | Éditeur | Mécanisme | Cas limite testé |
|--------|---------|-----------|------------------|
| **Dungeon Master** | FTL | « **Fuzzy bits** » : flux affaibli volontairement → le WD1772 lit alternativement 0 ou 1 à chaque passage. + secteurs de tailles exotiques (8192 o) | Fidélité au flux physique (format `.STX`/`.IPF`) : timing de rotation exact + registres d'erreur du contrôleur. Une émulation logique échoue à lancer le jeu |

## Séquenceurs MIDI — Cubase Lite joue un SMF (2026-08-23)

Le séquenceur exerce d'un coup l'ACIA 6850 (`$FFFC04/06`, TDRE/TIE à 31 250 bauds),
le Timer A du MFP (horloge MROS), le GEMDOS HD (`Pexec`, `Fopen/Fread`) et le
convertisseur `tools/midi_simplify.py`. Fichiers NeoST et Hatari de ce sous-système : [correspondance](HATARI_MAPPING.md).

| Étalon | Configuration | Ce qui est vérifié | Recette |
|--------|---------------|--------------------|---------|
| **Cubase Lite** (Steinberg, 1996, MROS, sans clé ; freeware depuis le 26.04.1999, `packaging/licenses/THIRD-PARTY.txt`) + `disks/midi/BLUES/ALBERTAM.MID` | **TOS 1.04 FR**, Mega ST, 1 Mo, mono, `--gemdos disks/midi` (EmuTOS : le MROS 2.15 d'origine panique, « Panic: Bus Error » ; le lanceur web en adapte une copie en mémoire, cf. [Cubase Lite sur le web avec EmuTOS](CASE_STUDIES.md#sous-emutos--mros-adapté-par-le-lanceur-web)) | 200 notes : hauteur, ordre, **vélocité**, durée (±12 ms + 0,2 %), **pédale CC64**, **pente de tempo** (1,001, tolérance ±0,5 %), **gigue σ < 5 ms** (mesuré 0,4-1,7 ms) | `python3 tools/run_midi_sequencer.py` (palier `fast`, ≈3 s ; **SKIP recensé + sortie 77** si le TOS 1.04 FR ou Cubase Lite manquent) ; `--song disks/midi/CHOPIN/RAINDROP.MID` pour une autre pièce ; `--keep` garde `midi.log` + la capture |

Mécanique : `DESKTOP.INF` auto-lance `CB_LITE.PRG` (ligne `#Z`, TOS 1.04) ; souris
relative `--mouse-at` vers *File → Import…* ; `--azerty` pour taper `SONG.MID` dans le
sélecteur (TOS FR = AZERTY, sinon le M se perd) ; `|` = Enter du pavé = Play ;
`--midi-dump` journalise chaque octet MIDI OUT daté du cycle 68000 ;
`tools/midi_compare.py` compare (ou convertit le journal en SMF : `--to-smf`).

Le scénario monte une copie temporaire de `diskA.st`. Pour contrôler le comparateur
seul, lancer `python3 tools/check_midi_cases.py`. Ces 100 cas synthétiques font aussi
partie de `python3 tools/run_all.py --tier fast --step check-compare-titles`.

- Le journal accepte un seul champ `cpu_hz=N` avant les données, avec N entier
  strictement positif. Sans ce champ, il reprend 8 021 248 Hz. Chaque ligne de
  données porte un cycle décimal non décroissant et un octet hexadécimal sans préfixe.
- `--min-notes` vaut au moins 1. `--max-notes 0` compare le morceau entier.
  En mode préfixe, la date du dernier octet reçu, même dans un message incomplet,
  permet de savoir si le relâchement d’une note aurait déjà dû arriver.
- Les tolérances sont finies et positives ou nulles. Les bornes de durée et de
  pente sont incluses. La pédale CC64 est comparée par canal, depuis son état
  initial jusqu’aux changements d’état dans la fenêtre. Un renvoi identique
  ne compte pas comme un nouvel appui.

Le scénario ne migre pas sur EmuTOS : il repose sur l'auto-lancement `#Z` de `DESKTOP.INF`
(« Install Application » du TOS 1.04), qu'EmuTOS n'honore pas — il lit `EMUDESK.INF`. Mesuré le
2026-08-28 : sous `etos192fr`, C: est bien monté mais Cubase ne démarre pas, **0 octet MIDI émis**,
on reste sur le bureau. Cubase Lite lui-même est versionné (`disks/cubase_lite.st`) ; ce qui reste
non redistribuable, c'est le TOS 1.04 dont le scénario dépend.

Défaut **de Cubase Lite** mesuré par ce banc (pas un bug NeoST) : note-off émis un tick interne
en avance (−1,6 ms à 150 bpm, −5 ms à 55 bpm), d'où la tolérance de durée. Ce que Cubase Lite
refuse à l'import (unisson ou note répétée sans trou, armure, méta 0x59, en cours de morceau, tempo au-delà
de 250 bpm) et la parade du convertisseur :
[Ce que Cubase Lite n'importe pas](../disks/midi/README.md#ce-que-cubase-lite-nimporte-pas).

## Réseau — installer STinG (EtherNEC + NAT, modem)

STinG 1.26 (freeware, P. Rottengatter et R. Andersson) est la pile TCP/IP de référence
des bancs réseau. → réf. NeoST : `Ne2000`, `NatBackend`, `HayesModem` ; modèle et preuves
dans [`EXTENSIONS.md`](EXTENSIONS.md). Hatari n'émule ni l'EtherNEC ni le NAT : pas d'oracle.

### Par l'EtherNEC et le NAT (chemin livré)

`disks/sting_ethernec.st` est prêt (versionné, hors paquets, sous licence CC0 d'après le mainteneur, 2026-11-04 ; licences de STinG et d'`ENEC.STX` dans
`packaging/licenses/THIRD-PARTY.txt`). Son contenu, et ce qu'il faut recopier pour installer à la main
sur un autre disque :

| Fichier | Rôle |
|---------|------|
| `AUTO\STING.PRG` | noyau STinG 1.26, chargé au démarrage |
| `AUTO\STING.INF` | une ligne : le dossier des modules, `A:\STING\` (à corriger sur C:) |
| `AUTO\STGTEST.PRG` | PRG NeoST (`tools/make_sting_test.py`) : configure le port puis DNS + GET HTTP, verdict à l'écran et sur RS-232 |
| `STING\TCP.STX`, `UDP.STX`, `RESOLVE.STX` | modules de protocole STinG 1.26 |
| `STING\ENEC.STX` | pilote EtherNEC (GPL-2, T. Redelberger, v1.15), port « EtherNet » |
| `STING\DEFAULT.CFG` | `NAMESERVER = 10.0.2.3`, `DNS_SAVE = FALSE`, `DOMAIN = sting.org` |
| `STING\ROUTE.TAB` | `0.0.0.0 0.0.0.0 EtherNet 10.0.2.2` : tout part à la passerelle du NAT |

L'adresse du port (`10.0.2.15`, masque `255.255.255.0`) se règle d'ordinaire dans
`STNGPORT.CPX`, accessoire GEM inutilisable en AUTO : `STGTEST.PRG` la pose par l'API STinG
(cookie `STiK`). Sous GEM, `STNGPORT.CPX` avec ces valeurs fait la même chose (le NAT sert
aussi DHCP, que STinG 1.26 n'utilise pas). Adresses et services du NAT :
[NAT intégré](EXTENSIONS.md#nat-intégré---nat-gui-network).

GUI : page **Network**, cocher **EtherNEC** puis **Real Internet for the NE2000**, insérer
le disque, redémarrer. Headless :

```sh
./build/neost-headless roms/etos256us.img --ethernec --nat --disk disks/sting_ethernec.st \
    --frames 3500 --serial-dump /tmp/ser.txt   # attendu : DNS=a.b.c.d puis HTTP/1.x (403 :
                                               # theoldnet veut un User-Agent, 2026-11-12)
python3 tools/run_nat_sting.py                 # même chemin, sans Internet (localhost)
```

Sur disque dur (EWeb, CAB) : `tools/make_hd_image.py --no-driver` avec `AUTO`, `STING` et
`EMUDESK.INF` (`#Z`), `STING.INF` pointé sur `C:\STING\` ; le `--gemdos` occupe le port
cartouche de l'EtherNEC et ne convient donc pas.

**EWeb ST derrière AERA-Gateway — recette et essai du 2026-11-11.** EWeb est un navigateur GEM
libre (GPL v2, <https://yaary.music/software/atari-st/eweb/>). EWeb 1.0 (`EWEBST.PRG`) a affiché
le 2026-11-11 une page HTTP d'un serveur local (titre, styles, liste, tableau), sur STE 4 Mo,
EmuTOS 256 Ko, monochrome, avec STinG et `ENEC.STX`, par le NAT. Recette : image ACSI
(`make_hd_image.py --no-driver`) portant EWeb, `AUTO`, `STING` et `EMUDESK.INF` avec `#Z`. Trois
contraintes la dictent : le `--gemdos` occupe le port cartouche de l'EtherNEC, EmuTOS démarre sur
C: dès qu'un disque est là, EWeb refuse la basse résolution. Un site en HTTP simple se passe de
passerelle. Pour les autres : `gateway/webgate.py` lancé seul sur l'hôte, sans Docker (Python
standard, avec `aeragate.py` et `translateclient.py`), port 8280 ; essayé le 2026-11-11 en boucle
locale, requête au format proxy. Ce qui reste (un lien cliqué, la passerelle et un site HTTPS, puis
un test ; EWeb non versionné) : [TODO](../TODO.md), item « EWeb ST derrière AERA-Gateway ».

SLIP par le modem Hayes (`--modem`) : non vérifié. Le seul chemin modem vérifié reste le pont
octets ↔ TCP sans pile TCP/IP côté ST (`tools/make_net_test.py`,
[EXTENSIONS.md § Modem](EXTENSIONS.md#modem-hayes-sur-rs-232---modem-gui-network)). Les trois pièces
manquantes (`SERIAL.STX`, pair SLIP côté hôte, numérotation) : [TODO](../TODO.md), item « Modem / STinG ».

## Tests BLiTTER de Cyprian (2026-12-10)

Sept programmes écrits par **Cyprian** pour juger un blitter recréé en FPGA contre le vrai
(exxosforum.co.uk, fil t=79 « Blitter recreation project », 2019-2022). Chaque couleur dit qui
tient le bus : blanc, gris et rouge pour le CPU, noir, bleu et vert pour le blitter. Ils
mesurent la prise et la restitution du bus, le partage 65/64 accès en mode partagé, le départ
après MOVE, ASL.W ou ADD.W sur `$FF8A3C` (après un MULU ou un DIVS) et la date des écritures
du blitter dans la palette. STE, basse résolution, 50 Hz. **Bloquants de release depuis la
0.7.5** (`docs/RELEASE.md`, étape 5), par décision du mainteneur : les sept tests doivent y être
verts, pas « NON EXÉCUTÉS », dans les deux passes, EmuTOS 256 FR et TOS 1.62 UK, à 0 pixel de
leur référence. Cinq sont jugés sur une image d'un STE réel (`ref_kind` `hardware` : `h6a`, `h6a4f`,
`h6a4c`, `ste`, `ste2`), deux sur une capture d'émulateur (`hatari` : `h6a4h`, `r1`).

Les quatre archives, photos du STE réel comprises, sont versionnées dans
`disks/etalons/cyprian/` depuis le 2026-12-10 (`BLiT_H6a4c.zip` depuis le 2026-12-29) : Cyprian a confirmé leur licence libre,
redistribution sans modification et avec attribution (`disks/etalons/cyprian/README.txt`).
Empreintes vérifiées à chaque lecture ; une archive absente ou altérée de ce dossier fait
échouer l'étape. Elles ne partent dans aucun paquet.

```sh
python3 tools/run_cyprian_blitter.py             # EmuTOS 256 FR (palier fast) + TOS 1.62 UK (full)
python3 tools/run_cyprian_blitter.py --photos    # remesure les photos du STE réel (Pillow)
```

| Archive (pièce jointe) | SHA-256 | Contenu |
|---|---|---|
| `BLIT_TST.zip` (2019-08-04, `file.php?id=7784`) | `d3f631d0998b9e86…` | `BLIT_H6A`, `BLiT_H6a4f`, `BLT_STE`, `BLT_STE2` et les photos de son STE réel (`BLT_STE2_HW.JPG` date de 2008) |
| `BLiT_R1.zip` (2020-10-18, `id=14761`) | `84ebc7697dad52e4…` | `BLiT_R1` et son source |
| `BLiT_H6a4h.zip` (2022-10-29, `id=28054`) | `803108fabbc892e8…` | `BLiT_H6a4h`, son source et l'image attendue |
| `BLiT_H6a4c.zip` (Atari-Forum p=313292) | `3f55f75ba8fae94a…` | `BLiT_H6a4c` et `BLiT_H6a4c.png` (`5b224dbef3a629c5…`), capture de son 1040 STE |

| Test | Échelon | Ce que vaut la référence (`tests/reference/cyprian/`) |
|---|---|---|
| `BLIT_H6A` | `hardware` | Photo : 1,62 période de bandes entre la rangée du haut et les barres verticales, NeoST 1,58. Boîte rouge de 4 accès bus, relevée par Cyprian sur un STE réel. Hatari : 0 px |
| `BLiT_H6a4f` | `hardware` | Photo : barres rouges à −184,4/+72,1 px du centre des chiffres, NeoST −185,8/+71,0. Hatari : 0 px |
| `BLiT_H6a4c` | `hardware` | Capture du 1040 STE de Cyprian (« real hardware » confirmé, Atari-Forum p=313395), blit retardé par 30 DIVS : traits noirs de 48,3 à 313,0 px ST, NeoST 48,2 à 313,0 ; bords gauches des barres rouges à −28,0 et 229,0, NeoST −28,1 et 228,7 ; bords droits à 1,8 px près, au seuil de couleur choisi dans la capture |
| `BLT_STE` | `hardware` | Photo, relevé à la main : crans à 213,8/278,5 px, NeoST 213/277. Hatari : 0 px |
| `BLT_STE2` | `hardware` | Photo : rangées 6-15 à +7,9 px des rangées 1-5, NeoST +8 ; motif du blitter sur la 1ʳᵉ ligne de la rangée 5. **Hatari : 139 px**, sur cette ligne, que la photo contredit |
| `BLiT_H6a4h` | `hatari` | Image attendue jointe = capture d'Hatari (832×552) : NeoST l'égale au pixel. Pas d'image de machine réelle |
| `BLiT_R1` | `hatari` | Image jointe = capture d'émulateur (384×270) : mêmes boîtes, police du TOS différente. Hatari : 0 px |

Les références sont des captures NeoST sous EmuTOS 256 FR ; TOS 1.62 UK rend la même image
au pixel. Leur grade vient de l'accord mesuré avec la photo, à la précision de la photo
(1 à 2 px ST, quand une erreur de timing du blitter se voit par pas de 4 px). EmuTOS 256 US
démarre à 60 Hz : `BLIT_H6A`, `BLT_STE` et `BLT_STE2` ne posent pas la fréquence et changent
d'image. Recette, preuves et histoire : [tableau de tête de CASE_STUDIES.md](CASE_STUDIES.md#cas-tranchés--diagnostics-de-terrain), ligne
« Tests BLiTTER de Cyprian ».

## Démos ST/STE en étalon : portée de chaque verdict

Les huit productions ajoutées le 15 novembre 2026 sont dans **Floppies**, sous `etalons/demos/` (neuf images avec
les deux disques de Punish Your Machine). Le nom indique machine et RAM. PAL 50 Hz :
TOS 1.02 UK pour ST, TOS 1.04 UK pour Ika et shforstv, TOS 1.62 UK pour STE.
Les ROM Atari restent privées. Le scan Floppies se rafraîchit automatiquement sous
deux secondes, ou par **Refresh**. Les versions AUTO de Blue Period, Infinite Live,
Ika et shforstv démarrent sans disque dur virtuel; exécutables inchangés.

Pour qualifier un écart, relever l’édition de la démo, la scène, le modèle, le
TOS, la RAM et la fréquence vidéo. Sur STF, relever aussi l’état de réveil du
GLUE et, s’il est connu, celui du Shifter. Les états de réveil du GLUE décrits
pour le STF changent le moment où une écriture ouvre la bordure. Le STE a
d’autres seuils. Voir la [synthèse technique ST STE Scanlines](https://temlib.org/AtariForumWiki/index.php/ST_STE_Scanlines),
la [présentation de Troed](https://blog.troed.se/posts/overscan-and-sync-scrolling/)
et le [banc GLUE sur le modèle STE, grade D](GLUE_SWEEP.md).

| Production | Étalon(s) | Portée du verdict de l'étalon | Compatibilité documentée et verdict par machine |
|---|---|---|---|
| Blue Period | `blue_period` | Effet observé identique à Hatari, grade D ; retour visuel utilisateur positif dans NeoST le 2026-11-15 | — |
| Infinite Live of the Blitter | `infinite_live_blitter` | Capture isolée identique à Hatari, grade D ; le nuage de points et le clignotement du scroll final viennent d'une interruption de la démo qui écrase A0 pendant les copies logicielles du TOS, et disparaissent quand le blitter est actif ([étude de cas](CASE_STUDIES.md#infinite-live--un-registre-écrasé-par-linterruption-de-la-démo-2026-12-27)) ; EmuTOS revient au bureau | — |
| The Overscan Demos | `overscan_demos`, `overscan_2004_st`, `overscan_2004_ste` | Menu/scroller comparé à Hatari (grade D). Les 244 pixels de fond en colonnes 410–411 des bandes stabilisées suivent le bord mesuré sur STfm WS3 : 42 px à droite, [A] DHS, STfm réel à l'OSSC, [relevé de DHS](HARDWARE_SOURCES.md#relevé-de-dhs). [Écart voulu « Overscan PAL à 230 et 224 octets »](HATARI_DIVERGENCES.md#2-vidéo-glue-mmu-shifter--shiftercpp-videogluecpp-videocountercpp--videoc-spec512c). | L’édition d’origine ciblait le STF. En 2004, Paulo Simoes a adapté les effets plein écran pour le STE tout en gardant la compatibilité STF. Les deux éditions ont des CRC distincts, indiqués dans la recette ci-dessous. L’édition 2004 passe les étalons du menu et du défilement sur les deux machines. Les écrans Spectrum 512 restent à parcourir. [Annonce de juillet 2004](https://dev.atarilegend.com/news?page=65), [fiche Atarimania de l’édition 2004](https://www.atarimania.com/games/atari-st-demos-overscan-demos-04-25901). |
| Suretrip 49% | `suretrip49_tunnel` | Tunnel comparé à Hatari (grade D). Les colonnes 410 et 411 du bord stabilisé reprennent le fond (224 pixels différents hors LED). | — |
| The LoSTE Screens | `loste_sowatt_st`, `loste_newyear_ste` | Fullscreens atteints sous TOS Atari, comparaison Hatari non tranchée ; EmuTOS bloque le chargement. Barre noire à droite de SOWATT : dessinée par la démo (couleur 15 après 384 pixels, vérifié en RAM le 2026-12-28) ; la bande à sa droite est la couleur de fond, limite d'après la capture OSSC d'un STE ([A] DHS, STe réel : 40 px à droite, [relevé de DHS](HARDWARE_SOURCES.md#relevé-de-dhs) ; l'étalon `loste_sowatt_st` tourne en `machine=st` et sa note place le fond en colonnes 410–411, bord du STfm WS3 : machine de la capture à vérifier) | SYNC a repris deux anciens écrans de SoWatt et de Swedish New Year Demo 2 pour les adapter au STE. Le logo centré seulement en WS2, décrit dans la documentation technique, concerne l’ancien écran « neige TV » de TCB. Le rendu différent de `NEWYEAR2` sur ST reste à expliquer [F]. Il faut comparer la même édition et la même scène sur matériel. [Historique de SYNC](https://demozoo.org/groups/2256/), [ST STE Scanlines](https://temlib.org/AtariForumWiki/index.php/ST_STE_Scanlines). |
| Ika I Compofylla | `ika_compofylla` | Motifs busdisplay et scroll après correction de l’historique CPU ; snapshot, phase matérielle à confirmer [F] : la phase des LOAD vient du modèle, pas d'un ST ; la capture décrite à droite la trancherait | L’auteur explique comment l’effet affiche les valeurs présentes sur le bus CPU. Sur la scène tardive comparée, NeoST montre un motif et Hatari un fond uni [D]. L’étalon actuel garde le rendu NeoST. Une capture de cette séquence sur le même modèle, avec le même exécutable, permettrait de trancher [F]. [Explication de tIn et images sur matériel](https://beyondbrown.d-bug.me/post/anatomy/), [étude du bus CPU](CASE_STUDIES.md#ika--affichage-du-bus-cpu). |
| shforstv | `shforstv`, `shforstv_ste` | Forêt en mouvement depuis disquette AUTO, Espace à 2020 et capture à 2400. Accord avec Hatari hors des deux colonnes du bord stabilisé (520 pixels de fond sur STfm WS3 ; [A] DHS, même [relevé](HARDWARE_SOURCES.md#relevé-de-dhs)). Le parcours `shforstv_ste` complète le parcours STF : TOS 1.62 UK, 2 Mo, Espace à 2020, défilement à 2400. Il garde le réveil STOP/HBL corrigé ; snapshot de non-régression, sans verdict matériel. | — |
| Punish Your Machine | `punish_your_machine`, `punish_your_machine_stcnx` | Crédits du menu ; logo devant le texte voulu par la démo ([étude de cas](CASE_STUDIES.md#punish-your-machine--le-logo-devant-le-texte-est-voulu-2026-12-27)) ; écran ST Connexion (F8 du menu HELP, disque B à 10200) identique à Hatari au pixel, grade D, depuis le décompte engagé à l'arrêt du MFP (2026-12-05) ; autres parties non couvertes | — |
| what.if.game (SYNC, 2022) | `whatifgame` | Moteur à défilement de 4 pixels par la résolution 3 du Shifter (horloge arrêtée), identique à Hatari @ 36a8acf0 sur 17 points de 2600 à 9000, grade D ; ST 4 Mo, Espace à 700, capture à 4600 ; tourne aussi sous EmuTOS 192 Ko (page web) | — |
| Just Musix 2 | parcours `just_musix_ste` | — | Production répertoriée pour STE par Pouët. Le disque 1 passe le parcours `just_musix_ste`. Sur le ST de base testé, il écrit dans le registre du Blitter à `$FF8A20`, suivi d’un arrêt CPU. Hatari reproduit l’arrêt sous TOS 1.02 UK. Ce résultat porte sur un ST sans Blitter. [Catalogue de Dead Hackers Society](https://www.pouet.net/groups.php?which=227), [trace NeoST](FX68K_BENCH.md#démonstrations-ste-démarrées-sur-st--pc-empilé-sur-berr). |
| Omega Demo | `omega_ws2`, `omega_ws2_filmed` | — | L’effet Full Overscan présente déjà des défauts sur la capture PAL d’un vrai ST publiée par DHS [A]. Le défileur d’origine donne lui-même des conseils de réchauffement et de remise sous tension. Dans NeoST, la bordure gauche s’ouvre en WS2 du STF, avec deux états du Shifter couverts par `omega_ws2` et `omega_ws2_filmed`. Le rendu rogné observé sur STE reste un résultat d’émulation [D]. [Capture DHS](https://vdb.dhs.nu/omega-omegademo.mp4), [historique de l’effet](https://aldabase.com/2016/01/15/full-overscan-by-omega/). [État du Shifter du STF à la mise sous tension](HARDWARE_SOURCES.md#état-du-shifter-du-stf-à-la-mise-sous-tension). |
| Closure | `closure_sync_ste`, `closure_xdisting_ste`, `closure_bigscroll_st`, `closure_bigscroll_ste` ; `closure`, `closure_ste` et `closure_ws2` : [Shifter](#shifter-et-synchro-cpu-vidéo) | — | SYNC cible les deux familles. Le brouillage des logos SYNC et X-DISTING et du BIGSCROLL sur STE était une régression NeoST du rejeu du Shifter. Les étalons couvrent les deux logos sur STE et BIGSCROLL sur ST et STE. [Fiche de la production](https://demozoo.org/productions/151601/), [diagnostic et recettes](CLOSURE_CHANTIER.md). |

Un snapshot vert signifie uniquement « comportement inchangé », même lorsque le
comportement est incorrect. Les améliorations à faire vivent au TODO, item
**Démos du 15 novembre : rendu et couverture à compléter**. Audio non validé.

État de la campagne du 15 novembre, repris du TODO :

- **Ika I Compofylla** : busdisplay CPU corrigé, motifs et texte retrouvés. Restent à confirmer la
  phase absolue des LOAD sur un ST réel et les effets où un autre maître pilote le bus.
- **The Overscan Demos et Suretrip 49%** : écarts résolus le 2026-11-18 (retrait gauche standard
  décalé de 4 px), oracles Hatari posés. Overscan : ajouter les écrans Spectrum 512.
- **The LoSTE Screens** : divergences Hatari non tranchées (Hatari montre un autre contenu), ne pas
  aligner sans preuve matérielle.
- **Punish Your Machine** : atteindre Best Part Of The Creation ; ST Connexion est couvert par
  `punish_your_machine_stcnx` depuis le 2026-12-05.

Les snapshots conservent le comportement observé, pas un verdict de fidélité.

### Rejouer The Overscan Demos sur ST et STE

Choisir **The Overscan Demos - 2004 (ST-STE 1MB).st**, PAL, 1 Mo, puis
Espace aux trames 1000 et 3000 (8 trames par appui). Les étalons
`overscan_2004_st` et `overscan_2004_ste` capturent le menu et ses deux
défileurs à 4000 sous EmuTOS français 192 et 256 Ko respectivement.
Sous TOS 1.02 FR et 1.62 FR, les cinq comparaisons entre machines de
3500 à 4500 par pas de 250 ne diffèrent qu’en colonnes 408 et 409.
Sous EmuTOS, la même limite vaut pour chacune des 181 images de 3910 à 4090.

Les deux éditions se distinguent par leur CRC32 dans `data/compdisks/Fingerprints.tsv`.
Sur STE, à la trame 4000, ligne 35, `NEOST_SYNC_TRACE=1` donne pour
l’impulsion haute résolution les cycles 4 et 12 avec l’image de 1990
(`5cf01694`), 0 et 12 avec celle de 2004 (`c623d105`). La première
laisse la bordure gauche fermée, la seconde l’ouvre. Le compteur avance
alors de 230 octets au lieu de 204. Le banc [GLUE](GLUE_SWEEP.md)
confirme la limite du cycle 4 sur le modèle STE [D]. L’étalon
`overscan_demos` conserve le parcours ST avec le disque de 1990.

L’étalon ST retrouve l’image Hatari 3993 avec la règle du bord droit
de 1990. Sur STE, on garde un snapshot. Aucune des 181 images Hatari
des trames 3910 à 4090 ne correspond exactement à la capture NeoST.
À 3995, le menu est brouillé dans Hatari. Sur cette séquence, dans
le bandeau inférieur (x 0–407, y 210–272 du cadre 416 × 276), la part
de pixels différents de la première image reste sous 5,3 % dans NeoST.
Elle dépasse 50 % sur 12 images dans Hatari. La comparaison porte
sur la stabilité du bandeau, la fidélité reste à vérifier sur STE réel.

## Démos Falcon et TT (2026-12-04)

Corpus réuni pour le critère de l'auteur : « le TT et le Falcon lancent sans erreurs des
démos rasters complexes ». Freeware de la scène, jamais versionné. Le banc reconstitue le
corpus dans un dossier vide, SHA-256 vérifiés, puis le rejoue :

```sh
python3 tools/run_falcon_demos.py --fetch /chemin/du/corpus    # environ 200 Mo
python3 tools/run_falcon_demos.py --corpus /chemin/du/corpus   # ou NEOST_DEMO_CORPUS
```

URL, empreintes et dossiers d'extraction sont dans `tools/demo_corpus.py`. `--fetch` se
relance sans rien reprendre de ce qui est en place, et `--only TITRE` le limite à un titre.
⚠ Les archives d'Atari (hôte « atr » au `zipinfo`) n'ont pas de droits Unix : `unzip` crée
leurs fichiers en mode 000, illisibles par le disque GEMDOS (Electric Night, 124 Beers…).
`--fetch` extrait avec `cmake -E tar xf` ; après `unzip`, il faut `chmod -R u+r`.
Lancement par le disque GEMDOS hôte et `--auto` (Hatari : `--harddrive` et `--auto`).
Falcon : TOS 4.04, 4 Mio, RGB. TT : TOS 3.06 UK, 4 + 4 Mio, VGA (ECL pour Monscape),
Espace à la trame 800. URL relevées sur pouet.net le 2026-12-04. La table de compatibilité
de Hatari (`extern/hatari/doc/compatibility.html`) a désigné les titres dont le VIDEL y est
faux. Verdicts titre par titre : `docs/CASE_STUDIES.md` § *Démos Falcon et TT*.

| Titre | Groupe, année | Configuration exigée |
|---|---|---|
| Chipo Django 1 | Rabenauge, 2021 | STE ou Falcon, RGB |
| Are You Experienced? | EKO, 1994 | Falcon RGB |
| Electric Night | Dune, 2016 | Falcon 4 Mio, DSP, RGB ou VGA |
| in2ition | Mystic Bytes, 2013 | Falcon 4 Mio, FPU, RGB |
| Joy 1.1 | New Beat, 2019 | Falcon 4 Mio, DSP, RGB ou VGA 50 Hz |
| 1600 x 600 | Archangel, 1995 | Falcon RGB, deux touches |
| E.K.O System | EKO, 1995 | Falcon, 3,5 Mio libres, DSP |
| Hmmm | Escape, 2001 | Falcon 4 Mio 16 MHz, RGB (VGA 100 Hz) |
| Sonolumineszenz 1.2 | Avena, 1997 | Falcon, DSP, RGB ; Espace |
| Lost Blubb | Lazer, 1995 | Falcon, 3,6 Mio libres, RGB seulement, menu à la souris |
| Papa Was A Bladerunner | EKO, 1994 | Falcon RGB (pas VGA) |
| Warum | Lazer, 1993 | Falcon |
| Autowaschen Verboten | Lazer, 1994 | Falcon |
| Obnoxious | Inter, 1995 | Falcon RGB/TV PAL, 3,6 Mio |
| Enraged | Avena & Digital Chaos, 1995 | Falcon ; Espace |
| Lockup 1.3 | Mystic Bytes, 2018 | Falcon 4 Mio (14 Mio selon Hatari) |
| Beams | tSCc, 2005 | Falcon 4 Mio, RGB ou VGA ; archive d'untergrund.net (`80b7a9c0…`), dossier `tt/beams_v01`, cas `beams` |
| Delta | Lineout, 2003 | Falcon 3,4 Mio, menu au clavier |
| Yepyha | Toons, 1996 | Falcon |
| X-tasie | Trio | Falcon, MMU, souris |
| Whirlpool 128k | Extream | Falcon |
| 124 Beers Later | Trio, 1994 | Falcon VGA, DSP |
| Chaos A.D. | DNT Crew, 1994 | Falcon ; touche |
| Agony | DNT Crew, 1994 | Falcon ; nom de module à taper |
| TT-Highres | tSCc, 2008 | TT 4 + 4 Mio, VGA |
| Dynamite | Unit 17, 1992 | STE, Mega STE ou TT, 2 Mio |
| Glasstro (512 o) | tSCc, 2002 | TT ou Falcon |
| 256MBROT (256 o) | tSCc, 2001 | TT ou Falcon (ST basse) |
| TT-Noise (128 o) | KÜA, 2010 | TT |
| Monscape | Escape, 2022 | TT 4 Mio, moniteur ECL |
| Elegant Machinery | Evolution, 2019 | TT, plus de 16 Mio de TT-RAM (32 Mio essayés) |
| Entracte | EXA, 1996 | Falcon RGB ; compte les cycles du 68030 au départ |
| Cycedelic Knockout | Mugwumps, 1994 | Falcon, bureau en mode Falcon |
| Silly Venture 2k19 invitro | Mystic Bytes, 2019 | Falcon, 14 Mio |
| Bound 4 | Crac, 1994 | Falcon |
| Stocasto | NoCrew | Falcon |
| Atari UK demos (PLASMA50) | Black Scorpion Software, 1993 | Falcon RGB/TV |
| Time Out | Mystic Bytes, 1998 | Falcon |
| Terrorise Your Soul | tSCc | Falcon (MMU selon Hatari) |

### Shower 1.1 sur Falcon030

La [compilation Floppyshop](https://www.exxosforum.co.uk/atari/PDL/FLOPPYSHOP/index.htm)
`FALC-4787.zip` contient `F-4787/SHOWER/SHOWER.TTP` et sa notice du 4 juillet
1995, signée Blade of New Core. SHA-256 du TTP
`800d8a5d48fbf313b50670161f1403f3c3f22259564b61e2266cff7cc3d4703d`.
Le [catalogue NewCore](https://demozoo.org/groups/2218/) répertorie les versions
1.0 et 1.1. Le lien avec le [dépôt de Tord Bärnfors](https://github.com/tordbarnfors/shower/tree/2421ff39c6150249efb2f89e24cbb3165e5be68a)
reste à confirmer.

Configuration de l'essai manuel : Falcon030, TOS 4.04, 4 Mo, lecteur
GEMDOS C: en lecture seule. Le lanceur de `tools/run_falcon_demos.py`
(`launcher_program`, 5 VBL) appelle le TTP par Pexec avec le chemin absolu
de l’image dans la ligne de commande, précédé de sa longueur. Espace aux
trames 450 et 850, capture à 5200. Le damier DEGAS PI1 et le dégradé TGA
24 bits non compressé (320 × 200 chacun) s’affichent en RGB et en VGA.
En VGA, le PI1 est centré dans 640 × 480 et le TGA dans 320 × 240.
Ces quatre essais vérifient le chargement et l’affichage initial.

### Catalogue Demozoo TT et Falcon

Le relevé local du 2026-12-07 contient **79 entrées TT et 1 392 entrées
Falcon**. Il conserve les identifiants, titres, types et dates tels qu'affichés
par Demozoo. Une même production peut figurer sur les deux plates-formes.
Chaque lien affiché par le harnais ouvre la fiche de la production.
[TT](https://demozoo.org/productions/?platform=58) ·
[Falcon](https://demozoo.org/productions/?platform=17)

Le catalogue **ST/E** recense **25 008 productions** issues de l'export
public Demozoo. Il inclut les démos, intros, jeux et utilitaires associés à
la plate-forme. Le relevé local se régénère avec `tools/import_demozoo.py`
à partir de `demozoo-export.sql.gz`. [Index ST/E](https://demozoo.org/productions/?platform=9)

```sh
python3 tools/run_falcon_demos.py --list-demozoo ste --only 'Super Scaler'
python3 tools/run_falcon_demos.py --list-demozoo tt
python3 tools/run_falcon_demos.py --list-demozoo falcon --only Beams
```

**Super Scaler Scrolly Thing**, intro de RetroHQ, est testée sur STE, TOS
1.62 UK, 1 Mio. `--fetch` extrait `4KSSST.PRG` de la disquette `4kssst.msa` dans
`ste/super-scaler`. Le cas `super-scaler` vérifie deux
captures du défilement. SHA-256 de l'archive
`bc5d9444208097da24d89e11a923ddc597b4a6b2204d79e703f2d6320152f972`.
[Fiche Demozoo](https://demozoo.org/productions/400817/) ·
[Archive](https://files.dhs.nu/party/sillyventure2026/4kssst.zip)

Trois productions trouvées par ce catalogue ont été ajoutées aux tests par
empreinte. `--fetch` les place dans le corpus local, à côté des autres démos. Les captures fixent le rendu observé dans NeoST.

| Production | Archive et SHA-256 | Dossier et cas |
|---|---|---|
| [bRagG 256](https://demozoo.org/productions/9632/), ray | [BRAGG256.ZIP](https://fujiology.org/TT/TSCC/BRAGG256.ZIP), `0d5e32ac679cfe8f66685ff23ea3891a05398b123ad17f0f6e719a124f59c506` | Décompresser dans `tt/bragg`. Cas `bragg`, TOS 3.06 UK, VGA. |
| [Beams](https://demozoo.org/productions/9631/), The Sirius Cybernetics Corporation | [BEAMS_V01.ZIP](https://fujiology.org/FALCON/TSCC/BEAMS_V01.ZIP), `966aed1c4fe32357d2373734199dd7db1908bbbcd102b5af171f31842d080e24` | Archive de fujiology.org, distincte de celle du corpus principal (`BEAMS_V01-fujiology.ZIP` dans `tools/demo_corpus.py`). Décompresser dans `falcon` pour obtenir `falcon/beams`. Cas `beams-falcon`, TOS 4.04, RGB, 4 Mio. |
| [Falkenflug](https://demozoo.org/productions/396102/), Mrnother | [falkenflug_030.zip](https://files.scene.org/view/parties/2026/breakout26/wild/falkenflug_030.zip), `fe8a7cfce14f365c04c8f9c1dccf535553004aeedce6f4538d31c9f84a5e3669` | Décompresser dans `falcon/falkenflug`. Cas `falkenflug`, TOS 4.04, RGB, 14 Mio et MC68882. |

```sh
python3 tools/run_falcon_demos.py --corpus /chemin/du/corpus --only bragg --only beams-falcon --only falkenflug
```

**Falkenflug.** Sans coprocesseur, l'instruction `$F227 $E07C` de
`DEMO.TOS` déclenche le gestionnaire de l'exception ligne F de TOS 4.04
(`$E00FB6`), puis le TOS termine le processus. Le Falcon possède un socket
optionnel ([B] *Atari Falcon030 Service Guide*, C303062-001, § 2.1.2).
Avec le MC68882 activé, la démo affiche `RESULT: OK` et `3D: DSP AKTIV`.
Appuyer sur Espace à `Press a key...` pour poursuivre. La recette vérifie
des captures du jeu spatial et du plasma. Un rejeu à 60 Hz jusqu'à la
trame 16750 montre aussi les balles, le ruban, le nœud 3D et les crédits.
Le signal audio est présent après le départ.

Dans l'interface, choisir Falcon030, TOS 4.04, 14 Mio, RGB et le MC68882
dans la page Machine. Monter le dossier extrait en lecteur GEMDOS, ouvrir
`DEMO.TOS` et appuyer sur Espace après l'autotest.

## Falcon — DSP56001 et Crossbar

Juges réels libres du DSP, jamais versionnés (dossier neuf du scratch à chaque essai).

| Logiciel | Source, licence, empreinte | Résultat (2026-12-04, TOS 4.04, 4 Mio, VGA 640 × 480) |
|---|---|---|
| EPlay 1.69 (AERA, Erez Yaary) | <https://github.com/whomper/EPlay/releases/download/v1.69/eplay-1.69.zip> ; GPL v2 (dépôt `whomper/EPlay`) ; SHA-256 `634a3a234004129ef5439039151f900136dca5b6d46c09b2b117f2346b25931a` | MP3 (décodé sur le DSP) et WAV 44,1 kHz (rééchantillonné sur le DSP, entrée par le DMA et le SSI) : tons exacts, sans inversion des voies, égaux à l'oracle Hatari a03cd7c3 après deux corrections ([guide Falcon](FALCON_BRINGUP.md#dsp56001-dans-la-machine)). Non essayés : VGM/OPL sur le DSP, radio, sortie FDI. |

Recette (scratch) : un dossier GEMDOS C: avec `EPLAY\` (contenu du zip), un fichier
son forgé par `ffmpeg` (sinusoïdes de fréquences distinctes par voie), et un lanceur
`RUN.PRG` qui fait `Pexec(0, "C:\EPLAY\EPLAY.PRG", fichier)` comme un dépôt sur le
programme. EPlay exige 640 points ; le bureau de TOS 4.04 sans `NEWDESK.INF` s'ouvre en ST
basse (INF de la ROM, [C]), et l'INF virtuel de `--auto` aussi : une disquette A: porte un
`NEWDESK.INF` (`#Z 01 C:\RUN.PRG@`, `#E 18 04 00 06 00 1A …`), comme sur le fer.
Hatari : `--harddrive C --disk-a inf.st --sound 48000`, piste son de l'AVI. Le son
commence vers 26 s chez NeoST, 48 s chez Hatari.

### Fraktal (Mandelbrot)

[Archive Atari-PD FA_009](https://www.atari-pd.de/public-domain/index.php?rubrik=falcon&q=DSP),
SHA-256 `071f1a8d00a930a531730319b74db28daf1a3b2f0d71d63138320f2d4103bc56`.
Le dossier `FA_009/FRACTAL` contient `MANDELBR.PRG`, `MANDELBR.LOD` et
`COL64.PAL`, à garder ensemble. Le README identifie le programme comme PD et
crédite Andreas Binner et Harald Schönfeld. Il cite NeXT pour le code DSP
original, adapté au Falcon par Andreas Binner.

Configuration : TOS 4.04, 4 Mio, RGB et bureau True Color.
Le mode ST basse affiche une demande de passer en True Color. Le bouton
Start génère un Mandelbrot 128 × 128 avec une profondeur de 64. Un clic
dans l'image en mode Fly change le centre. Un clic droit restaure la vue
initiale. Avec `--dsp-break 0088`, le DSP s'arrête sur le symbole
`no_break` du LOD à la trame 1967, sur une multiplication de la boucle.
Ce relevé porte sur NeoST.

```sh
./build/neost-headless roms/tos404.img --machine falcon --mem 4m --monitor rgb \
  --no-disk --gemdos /tmp/fraktal --gemdos-ro --auto 'C:\MANDELBR.PRG' \
  --desk-mode 0004 --mouse-at 1900 'RRRRRRRRRRRRDDDDDD..12' \
  --mouse-at 2950 'LLLLLLLLLLLLLLLLLLLLLLUUUUUUUU..1' \
  --mouse-at 3800 '2RRRRRRRRRRRR' --frames 4500 --shot-every 900 /tmp/fraktal-
```

## Pilote FAT32 de TOS (2026-12-15)

[`agranlund/tos-fat32`](https://github.com/agranlund/tos-fat32) (Anders Granlund, GPL v2 ou
ultérieure, FatFs de ChaN) : `FAT32.PRG` en AUTO rend les partitions FAT32 lisibles sous TOS
monotâche. Épingle `1d06006b`, `fat32.prg` SHA-256
`f454d1892678b7e6c12fba78fad94e08a804ad0c0bb7bcb7c884e94020978445`, téléchargé par le banc,
jamais versionné.

`python3 tools/run_fat32.py` (palier `full`, ≈ 40 s ; 77 sans mtools ni pilote ;
`--configs` pour un sous-ensemble). Disque à table MBR, en ordre disque comme une carte
formatée sur PC : C: FAT16 (type $04, AUTO), D: FAT32 (type $0C, 40 Mo, 80 627 grappes d'un
secteur). Le programme `FAT32TST.PRG`, forgé par le banc, fait 15 appels GEMDOS sur D:
(Fopen et Fread d'un fichier posé par l'hôte, Dcreate, Fcreate, Fwrite, Fsfirst, Frename,
Fdelete, 128 Ko écrits, Dfree, Pexec d'un programme posé sur D:). Il écrit son compte rendu
dans `C:\RESULT.TXT`, sans NatFeats ni lecteur `--gemdos` : il tournerait tel quel sur la
machine. L'hôte relit ce fichier et D: par mtools, puis contrôle le volume par `fsck_msdos`
ou `fsck.fat`.

| Bus, machine (EmuTOS) | Témoin sans pilote | Avec `FAT32.PRG` |
|---|---|---|
| ACSI, ST 192 Ko (68000, trame courte) | étape 1, −33 | 15 étapes, relecture identique, volume propre |
| ACSI, TT 512 Ko (68030, `_longframe`) | étape 1, −33 | idem |
| SCSI, TT 512 Ko | étape 1, −33 | idem |
| IDE, Falcon 512 Ko (MBR inversé vu du 68030) | étape 1, −33 | idem |
| SCSI, Falcon 512 Ko | étape 1, −33 | idem |

Le pilote parcourt la table AHDI de `$516` et lit par `Rwabs` physique. Le banc exerce donc
les trois pilotes de bus d'EmuTOS en accès physique, l'inversion d'octets de l'IDE du Falcon,
et les trappes GEMDOS et BIOS détournées dans les deux formats de trame. Le programme
d'essai doit faire `Mshrink` : sans lui, il garde toute la mémoire et le `Pexec` rend
ENSMEM (−39), comme sur la machine.

## TT et Falcon — systèmes et pilotes réels

**Linux/m68k**, lui, est versionné (GPL) : [`linux/`](../linux/README.md), lancé par
`python3 tools/run_linux.py falcon030|falcon040|tt` (GUI) ou `all --check` (headless,
~90 s, hors paliers).

Juges de la PMMU, des fautes du 68030, du SCSI, de l'IDE et de la TT-RAM. Rien n'est
versionné ; `tools/run_os_judges.py --media DIR` vérifie l'empreinte de chaque fichier
et rend 77 sans eux (hors paliers).

| Logiciel | Source, licence, SHA-256 | Juge et résultats |
|---|---|---|
| FreeMiNT 1.19, instantané `428c9f2f` (noyau `mint030`, XaAES, TeraDesk) | <https://atari.joska.no/snapshots/freemint/bootable/freemint-1-19-428c9f2f-tt_falcon_clones.zip> ; GPL v2 ; `9858002a1d3b4e5ae4e75a184908f6b59a589f2d89e2961ce3d2bea880fe93de` | [TT](TT_BRINGUP.md#systèmes-et-pilotes-réels), [Falcon](FALCON_BRINGUP.md#systèmes-et-pilotes-réels) |
| FreeMiNT 1.19, instantané `816d5f70` (noyau `mint040`) | <https://atari.joska.no/snapshots/freemint/bootable/freemint-1-19-816d5f70-tt_falcon_clones.zip> · GPL v2 · `d3fbff3c42b936ad56312d85cd79c8ccec98ea8f4855d94b94e39805b38c601e` | `--only mint-falcon040` : [Falcon](FALCON_BRINGUP.md#systèmes-et-pilotes-réels) |
| Pilote EtherNEC `ENEC3.MIF` pour MiNTnet, 68020 et plus | Thomas Redelberger, GPL v2 ; <https://raw.githubusercontent.com/EmmanuelKasper/ethernec/afb8bf40ba3034d00073166e9a0757b72ad589f6/ENEC3.MIF> ; `a1387636211ea096b4a478fc26343771c4965447698be7d56c9b9f6e296e9d37` | `--only mint-netusbee` : [NetUSBee](NETUSBEE.md#freemint-sur-falcon-040) |
| HDDRIVER 13.02 démo (Uwe Seimet) | <https://www.hddriver.net/downloads/hddrdemo130_scsi.img> (et `_ide.img`, les mêmes octets échangés par paires ; `hddrdemo130.zip`) ; gratuit, non libre ; SCSI `e03f3a4ce32eeaeaf9dc0c37b0d16d3a814b82c642c84ae8ad6d4e60513e61e7`, IDE `e13cd5f8661b7fac0c8fabf346da9c2d4337d3fe938fa6d81b9d6eeea7fc0406`, zip `d858410db5a24c56f5e82d4101e937541c236545403eef455b89af66875197a0` | [TT](TT_BRINGUP.md#systèmes-et-pilotes-réels), [Falcon](FALCON_BRINGUP.md#systèmes-et-pilotes-réels) |
| NetBSD 11.1/atari : `loadbsd.ttp`, noyaux `netbsd-ATARITT.gz` et `netbsd-FALCON.gz`, `sysinst.fs.gz` | <https://cdn.netbsd.org/pub/NetBSD/NetBSD-11.1/atari/> (`installation/misc`, `binary/kernel`, `installation/miniroot`) ; BSD ; `d8f8e725…16182`, `27443b09…26db9`, `94c97c47…30a68`, `1408905b…96d77` (SHA-512 des trois premiers vérifiés contre les fichiers `SHA512` du miroir) | [TT](TT_BRINGUP.md#systèmes-et-pilotes-réels), [Falcon](FALCON_BRINGUP.md#systèmes-et-pilotes-réels) |

Recettes des juges FreeMiNT et NetBSD (dont `--drive-b off` pour NetBSD) : en tête de
`tools/run_os_judges.py` et dans les deux guides.

## Suite headless NeoST (`tools/run_etalons.py`)

Infra de non-régression par captures PPM (déterministe, sans GUI) :

```sh
# 1. Rapatrier les disques freeware listés dans tools/etalons.json
python3 tools/fetch_etalons.py

# 2. Générer les captures de référence (1ʳᵉ fois ou après correctif validé)
python3 tools/run_etalons.py --update-ref

# 3. Régression (compare NeoST vs tests/reference/*.ppm)
python3 tools/run_etalons.py

# Sous-ensemble + oracle Hatari pour une nouvelle référence externe
python3 tools/run_etalons.py --only spectrum512_diapo --oracle
python3 tools/compare_screenshot.py tests/out/foo_neost.ppm tests/reference/foo.png --crop active
```

Liste des étalons : `python3 tools/run_etalons.py --list` ; le `_comment` de `tools/etalons.json`
rappelle la couverture réelle. Un champ `env` du manifeste rejoue un auto-test sous un verrou
d'émulation, pour ~0,1 s : `glue_selftest_attr` est le même auto-test Glue rejoué avec
`NEOST_LINELEN_ATTR=0` (grille fixe), parce qu'un chemin que personne n'exécute pourrit.

Paliers : `python3 tools/run_all.py --tier fast` (environ 3 min, avant de pousser) et `--tier full`
(environ 45 min), cf. [`CLAUDE.md` § Commandes](../CLAUDE.md#commandes). Le contenu de chaque palier est
la liste `FAST` ou `FULL` de `tools/run_all.py`. Options du headless :
[DEV § Débogage headless](../DEV.md#débogage-headless-loutil-n1).

### Auto-tests logique pure (P0 — ms, sans boot ni oracle)

```sh
./build/neost-selftest                                        # logique PURE : chemins hôte, neost.cfg
./build/neost-headless roms/etos256us.img --glue-selftest      # machine Glue (bordures)
./build/neost-headless roms/etos256us.img --spec512-selftest   # re-rendu Spectrum 512 (borderless + bordé)
./build/neost-headless roms/etos256us.img --bus-selftest       # whitelist bus error (par octet)
./build/neost-headless roms/etos256us.img --mfp-selftest       # GPIP forcé / fronts AER-DDR / Timer B
./build/neost-headless roms/etos256us.img --msa-selftest       # ré-encodage .msa (aller-retour)
./build/neost-headless roms/etos256us.img --enec-selftest      # NE2000/EtherNEC (bouclage)
./build/neost-headless roms/etos256us.img --serloop-selftest   # bouclage du port série
./build/neost-headless roms/etos256us.img --gemdos-selftest    # disque dur GEMDOS
./build/neost-headless roms/etos256us.img --usatan-selftest    # UltraSatan (fil ACSI : INQUIRY, paquets 'US', RTC)
./build/neost-headless roms/etos256us.img --netusbee-selftest  # NetUSBee (ISP1160 + NE2000 en coexistence)
python3 tools/run_cyclebench.py [--update]                    # golden du modèle de cycle 68000
```

`--spec512-selftest` construit une RAM vidéo synthétique (tous pixels = index 1), injecte des
écritures palette datées et vérifie **octet-exact** la couleur de chaque pixel contre le modèle
`f(kSpec512AlignCyc, géométrie)`. Toute dérive d'alignement palette↔pixel (la cause du « scramble
spec512 ») décale les frontières → exit 1. La constante elle-même est ÉPINGLÉE par la première
vérification du test (`chk("kSpec512AlignCyc", …, -25)`) : la changer suffit à faire tomber le
test — c'est le contrôle négatif. Intégré à la suite via `run_etalons.py` (type `spec512_selftest`).

### Auto-tests à verdict série (P1 — s, déterministe, sans oracle)

Convention : une ROM écrit sur le port série RS-232 (UDR `$FFFA2F`, capturé par
`--serial-dump FILE`) une ligne par test :

```
NEOST-TEST: <nom> PASS
NEOST-TEST: <nom> FAIL <détail>
```

```sh
python3 tools/make_selftest_cart.py disks/etalons/selftest_cart.bin   # cartouche diagnostic $FA52235F
python3 tools/run_selftests.py                                        # génère si absent, lance, scanne, exit 0/1
python3 tools/run_selftests.py --list
```

`tools/make_selftest_cart.py` produit une **cartouche diagnostic** (magic `$FA52235F` → le TOS saute
à `$FA0004` au reset, pré-TOS, sans disque ; mécanisme, `--keys` et `--loopback` :
[DEV § Recettes](../DEV.md#recettes--cartouches-de-diagnostic---loopback-trace_diff-oracles-hatari)) qui teste :
- **`cpu`** — invariants arithmétiques (garde-fou cœur 68000) ;
- **`timing`** — sentinelle liveness : le compteur vidéo `$FF8209` n'est pas figé (anti-clock-morte) ;
- **`frame`** — cycle-exact : installe les vecteurs HBL/VBL (`$68`/`$70`) et **compte les HBL par trame**
  par interruptions (262 pré-TOS, déterministe) → flague une dérive grossière (50 Hz→313, 71 Hz→501) ;
- **`ipl`** — latence d'exception : le handler HBL de la ligne 100 fait un délai puis lit `$FF8209`
  (position faisceau = phase d'entrée IACK+prologue, 224±4 déterministe).

`--break cpu|timing|frame|ipl` force le FAIL correspondant (valide que le runner l'attrape). Le verdict
**`fpu`** vient de `make_fpu_testrom.py` (Mega STE + `--fpu`, 54 tests MC68881), qui émet désormais
`NEOST-TEST: fpu PASS|FAIL` sur le série (en plus de `D7` pour la trace). Le runner
`tools/run_selftests.py` (manifeste `tools/selftests.json`) lance le headless avec `--cart`/rom +
`--serial-dump`, scanne les verdicts et sort 0/1.

- **`usatan_netusbee`** — carte SD `disks/etalons/usatan_sd.img` (`tools/make_usatan_hd.py`), EmuTOS
  192 Ko, `--ultrasatan --sd1 … --netusbee` ; contenu, règles d'amorçage d'EmuTOS et contrôle négatif
  sous Hatari : [Tests UltraSatan + NetUSBee](EXTENSIONS.md#tests-ultrasatan--netusbee).

### Provenance des références & diff par ligne (P2)

Chaque étalon pixel déclare son échelon `ref_kind` dans `etalons.json` :
[Les échelons](REFERENCE_LADDER.md#les-échelons). Un étalon qui démarre d'un disque porte
`oracle_scan: N`, parce que la numérotation des trames d'Hatari change d'un run à l'autre :
[Hatari n'est pas déterministe](HATARI_AUTOMATION.md#hatari-nest-pas-déterministe--graine-et-oracle_scan).

```sh
python3 tools/run_etalons.py --verify-refs      # contrôle la provenance (oracle = .png ≥832px)
python3 tools/compare_screenshot.py A.ppm B.png --crop active --report   # diff PAR SCANLINE
python3 tools/compare_screenshot.py A.ppm B.png --crop buffer --tolerate 0,274,416,2   # zone tolérée
```

Une référence PNG doit contenir une seule capture. Le comparateur vérifie les
dimensions, le couple type de couleur/profondeur, la palette et l’ordre des blocs
critiques selon la [spécification PNG du W3C](https://www.w3.org/TR/png-3/#11-critical-chunks).
Il refuse les données après `IEND`. Une erreur de structure interrompt la comparaison
(code 2). Les PNG 8 bits non entrelacés en gris ou RVB, avec ou sans alpha, sont
décodés en Python. Les formats indexés, entrelacés ou d’une autre profondeur
passent par ffmpeg. Pour rejouer les 100 cas synthétiques PNG, PPM et rectangles,
lancer `python3 tools/check_screenshot_cases.py` (sept groupes de sous-tests).

Un écart connu et accepté se déclare par sa **zone** (`"tolerated_zones": [[x, y, w, h], …]`
dans `etalons.json`, coordonnées de la zone comparée), pas par un nombre : `max_diff_px`
laissait passer n'importe quel autre jeu de pixels faux de même effectif. Hors zone, le
seuil reste `max_diff_px` (0 pour `blitter_timer` et `rtl_low_pal`). Chaque rectangle
doit être entièrement dans la zone comparée avec largeur et hauteur positives.
Une bande `--right-background` doit aussi laisser libre le dernier pixel de la ligne,
qui sert de témoin.

`--report` affiche le 1ᵉʳ pixel divergent (x/y) et les pires scanlines — un décalage vertical spec512
apparaît en bande contiguë, un décalage horizontal en petit compte réparti sur beaucoup de lignes.
`run_etalons.py` passe `--report` automatiquement (diagnostic en cas d'échec).

### Pont config GUI↔headless (P3)

Les bugs « seulement en GUI » viennent d'une config ≠ headless : `--from-cfg neost.cfg` rejoue la
configuration du bureau, et les options placées après la surchargent
([DEV § Options et pilotage daté](../DEV.md#options-et-pilotage-daté)).

---

## Passe sur de vrais titres (`tools/compare_titles.py`)

Compare NeoST à l'Hatari épinglé sur une liste de disques, à plusieurs trames. Pour chaque trame NeoST, l'outil cherche
l'image Hatari la plus proche dans une fenêtre ([Hatari n'est pas déterministe](HATARI_AUTOMATION.md#hatari-nest-pas-déterministe--graine-et-oracle_scan)). Il
produit `summary.json` et une planche à regarder. Il capture par le débogueur d'Hatari : son AVI s'arrête au premier
changement de résolution. C'est un outil de repérage, qui ne prouve aucune fidélité. Un écart d'une unité sur les
lignes en moyenne résolution est un arrondi de la moyenne des deux pixels. Il exige Pillow et ffmpeg.

```sh
python3 tools/compare_titles.py /tmp/passe disks/st/demos/*.msa --machine ste --rom roms/tos162uk.img \\
        --frames 1500,3000,4500,6000 --window 30
```

## Suites de micro-tests externes (Hatari, WSDETECT)

Micro-tests formalisés par la communauté (Hatari, Steem), à exécuter au headless plutôt
que jeu par jeu. Le banc Moira↔fx68k a son document : [FX68K_BENCH.md](FX68K_BENCH.md).

| Suite | Cible de validation | Réf. |
|-------|---------------------|------|
| **Hatari Test Suite** | Micro-tests 68000 (instructions/exceptions non documentées) + Shifter | dépôt Hatari (`tests/`) ; `tools/run_hatari_suite.py`, [périmètre du rejeu](HATARI_AUTOMATION.md#suite-de-tests-dhatari-rejouée-sous-neost) |
| **WSDETECT** (Troed / Sync) | Wakestate GLUE/CPU par une ligne dont la longueur change selon l'état (ST WS1-WS4, STE) ; seul programme de test publié par Troed. `disks/wsdetect.st` : licence CC0 d'après le mainteneur (2026-11-04), versionné, hors paquets | `tools/run_wsdetect.py`, [ce que le banc juge](REFERENCE_LADDER.md#les-verdicts-hors-étalons-pixel) |
| **Anatool / Discovery Cartridge** | Lignes de statut WD1772 lors du formatage / lecture de pistes corrompues | utilitaire bas niveau ; ni outil ni recette au dépôt |

## Vroom STE : parcours de jeu couverts

Seule l'image `[cr Elite]` reste requise dans la ludothèque.
`vroom_elite_ste` couvre uniquement
la sortie d'intro ; `vroom_elite_ste_race` ajoute le menu, la grille, l'accélération
et le braquage sous TOS 1.62, avec contrôle snapshot des scènes inspectées.
`vroom_elite_tos206_ste_race` couvre ces mêmes étapes sous TOS 2.06 UK,
avec des entrées souris/joystick décalées de 2224 trames ; ses quatre
captures passent face à Hatari à 0,02–0,18 % (seuil 0,5 %).

Les deux parcours natifs Elite de `tests/replays/vroom_laps.json` partent du reset
sur STE 1 Mo, avec le FDC normal et la graine 1. Les captures du 2027-01-01
montrent toutes deux « Stage 1 Lap 1 », en pleine course.

| TOS UK | Première pression sur Espace (trame) | Trames rejouées | Score final |
|---|---:|---:|---:|
| 1.62 | 2 004 | 15 401 | 2 060 |
| 2.06 | 2 000 | 18 001 | 1 065 |

Le banc exige la taille et l’empreinte RGB du cadre entier (416 × 285).
La comparaison des 276 lignes communes aux anciens parcours
reste un diagnostic. Pour reproduire les écarts de novembre avec le cœur actuel,
remplacer le manifeste ci-dessous par `tests/replays/archive/vroom_laps_2026-11.json`.

```sh
python3 tools/run_game_replay.py --manifest tests/replays/vroom_laps.json
```

Ce sont des gardes **snapshot**, comptées séparément des comparaisons Hatari.
Elles ne ferment pas les défauts connus de ce titre.

Diagnostics, qui reproduisent des états fautifs sans valider la compatibilité :
`tests/replays/vroom_elite_tos206_diagnostics.json`, par `--manifest` et `--only`. Scénarios de
l'image sans suffixe, retirée le 2026-11-05 : `tests/replays/archive/vroom_retired.json`, rejouables
après restauration explicite du média privé. Défauts, mécanisme des bordures, recettes et preuves :
[CASE_STUDIES.md](CASE_STUDIES.md#vroom-ste--image-elite-rejouée-image-sans-suffixe-retirée-2026-11-05).
