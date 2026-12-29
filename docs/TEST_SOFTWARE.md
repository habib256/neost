# Logiciels étalons — cas limites d'émulation

> (c) 2026 VERHILLE Arnaud — catalogue des jeux/démos/suites qui poussent un émulateur ST
> dans ses retranchements, classés par **sous-système** matériel.
>
> Complète la **méthode imposée** (`CLAUDE.md`) : comparer les implémentations
> (`extern/hatari/src`), vérifier leur accord avec le matériel, puis valider
> avec du logiciel réel. Ne pas reproduire un défaut confirmé d’Hatari. Chaque cible ci-dessous
> exerce un effet non documenté (affichage détourné, timing au cycle près, astuce de
> synchro HW) qui ne sort que si l'émulation est fidèle. Les chantiers correspondants
> sont dans [`TODO.md`](../TODO.md) ; le rendu attendu se valide à l'oracle Hatari
> ([`HATARI_AUTOMATION.md`](HATARI_AUTOMATION.md)) et l'instant d'IRQ au cycle via
> [`CYCLE_ACCURACY.md`](CYCLE_ACCURACY.md).

⚠ **Redistribution** : seules les démos freeware (Cuddly Demos, Union Demo, suites de test
HW) sont rapatriables via `tools/fetch_disk.py` (domaine public / freeware). Les jeux
commerciaux (Dungeon Master, Xenon 2, Arkanoid, Enchanted Land, Turrican) ne le sont PAS —
tester avec ses propres images.

## ⚠ Configuration : PAL/NTSC et couverture de la suite

**Compatibilité : TOS et disquettes sources inchangés.** Un jeu qui fonctionne
dans Hatari à configuration équivalente doit aussi fonctionner dans NeoST.
Corriger l'émulateur à partir d'un écart reproduit ; ne pas réparer le média ou
le TOS pour déclarer le jeu compatible. `compare_titles.py` vérifie les SHA-256
des sources avant/après et conserve les journaux ; les écritures du logiciel
émulé restent dans les copies de travail. Un halt CPU ou une capture manquante
invalide un rejeu. Les entrées `diagnostic` sont exclues de la suite normale :
un échec partagé avec Hatari est une observation, pas une compatibilité validée.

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
le remède est une ROM européenne. Repères d'aire non-noire pour la diapo « coucher de
soleil » : **0,555 = rendu correct (PAL)**, **0,475 = déchiré (NTSC)**.

**Couverture de la suite** (recomptée 2026-11-15 : 67 étalons « machine », hors auto-tests) : `ste` ×34, `st` ×31, `megast` ×2. Les nouveaux étalons de démo utilisent 1 ou 2 Mo et des TOS Atari privés. Le MegaSTE reste gardé par `tools/run_megaste_diag.py`, hors manifeste. Une suite verte ne prouve rien hors de ces
configurations : devant un rapport « ça plante dans le GUI », commencer par lire
`neost.cfg` et rejouer la scène avec `--from-cfg neost.cfg --disk <image>`
(+ `--shot-every N PRÉFIXE` pour voir *où* ça casse) avant de soupçonner une
régression. Vérifié le 2026-08-01 : No Cooper, Cuddly Demos, Enchanted Land et
Lethal Xcess « en panne » tournaient en `machine=megast` — tous corrects en `st`.

⚠ **Ce que « en panne » veut dire, mesuré le 2026-08-30 sur No Cooper** : ce n'est pas
une image fausse, c'est un **halt CPU**. En `machine=megast`, dès que la démo prend la
touche qui fait avancer la partie, le 68000 part en **double faute de bus** (exception
vecteur 2) et la machine gèle. **Hatari HALTE PAREIL** sur la même configuration
(`Bus Error reading at address $ffff820f, PC=$58` → `Detected double bus/address error
=> CPU halted!`) : c'est **FIDÈLE**, pas un bug NeoST. **La cause est matérielle** : l'adresse fautive `$FF820F` est l'une des deux que le
chipset **Ricoh** du ST simple laisse « void » et que le chipset **IMP** du Mega ST fait
FAUTER (Hatari `IoMem_FixVoidAccessForST`/`ForMegaST`, ioMem.c:156-196 ; NeoST
`Bus.cpp`). Le profil machine seul est donc en cause, pas la ROM — matrice
`{megast, st}` × `{tos104fr, etos192fr, tos102uk}` : halt sur les trois `megast`, aucun
sur les trois `st`. Détail et recette d'injection clavier :
[`CASE_STUDIES.md`](CASE_STUDIES.md).

### Lignes masquées ST/STE (2026-10-19)

`tools/make_blankline_test.py` génère huit secteurs de boot autonomes libres,
sur EmuTOS PAL : `blankline_{blank,node,node_late,stop}_{st,ste}`.
Le motif RAM contient des longs successifs : un compteur vidéo qui avance
sur une ligne NO_DE ou se fige sur une ligne BLANK décale les pixels suivants.
Le fond vert distingue la palette 0 du noir. Aucune écriture palette dans
le handler : les sondes NO_DE et STOP_MIDDLE exercent le déclenchement du
rendu final sans extension de bordure, absent avant correction.

L'impulsion tardive atteint la fenêtre NO_DE du STF mais pas celle du STE
(préchargement déjà commencé). STOP_MIDDLE raccourcit DE et consomme 54 octets.
Les huit variantes `_ste` tournent sous `etos256fr` (EmuTOS 256 Ko PAL, TOS 2.06)
depuis le 2026-10-20 : sous `etos192fr` (TOS 1.04), `Machine::adjustMachineForTos`
les rétrogradait en ST et leurs références copiaient celles des `_st`. Revalidées
contre Hatari (épingle f0736b24, `--machine ste`) : `node`, `nosync(_cancel)` et
`sync_high(_cancel)` à 0 px et identiques aux `_st` (timings communs, attendu) ;
`node_late` à 0 px et différent du `_st` (10 714 px : préchargement STE) ; `blank`
capture la trame 402 (phase NO_DE, 0 px) — sur STE aucune phase ne donne le BLANK
du STF, et les phases `left+2` (32/36 cycles) divergent de 204 px sur une ligne,
artefact de recopie A40 d'Hatari ; `stop` reste un snapshot inchangé (Hatari STE :
3 px documentés).
La VBL depuis STOP laisse plusieurs phases de quatre cycles : `oracle_scan`
cherche uniquement une image identique, sans tolérance pixel, pour les six
sondes BLANK/NO_DE. Elles sont des oracles Hatari. Les deux STOP_MIDDLE sont
des snapshots NeoST : Hatari rend trois pixels de plus au dernier groupe
de plans (même résultat sur 61 captures par machine). Aucune référence
Hatari n'est admise avec une tolérance pour absorber ce résidu. Le masquage
par palette 0 est une convention comparative ; sa couleur physique n'est
pas validée par l'accord avec Hatari. NO_SYNC/SYNC_HIGH ne sont pas couverts
par ces huit premières sondes.

Complément : `blankline_{nosync,nosync_cancel,sync_high,sync_high_cancel}_{st,ste}`.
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

### ROM libres vs ROM propriétaires (depuis le 2026-08-19)

Un étalon dont la ROM est **absente** ne se comporte plus de la même façon selon la ROM
(`rom_is_free()`, `tools/run_etalons.py`) :

| ROM | Absente ⇒ | Pourquoi |
|-----|-----------|----------|
| `roms/etos*.img` (EmuTOS, libre) | **ÉCHEC** | elle est livrée avec le dépôt : son absence est une casse. |
| toute autre (`tos*.img`, Atari) | **SKIP recensé** | non redistribuable : le dépôt ne peut pas garantir sa présence. |

Le SKIP n'est jamais silencieux — la suite imprime un bloc
« ⚠ NON EXÉCUTÉS — ROM propriétaire absente (N) : … » et le code de sortie reste 0.

**Depuis le 2026-08-28, la règle vaut pour TOUT le palier `fast`** (purge § BLOQUANT,
pas 2), et elle remonte jusqu'au bilan :

| Sous-suite | Dépendance propriétaire | Traitement |
|-----------|-------------------------|-----------|
| `run_selftests.py` (`diag_cart`) | *(plus aucune)* — passée sur `etos192fr` | — |
| `run_cyclebench.py` | *(plus aucune)* — passée sur `etos192fr` | — |
| `run_midi_sequencer.py` | TOS 1.04 FR **et** Cubase Lite | **SKIP recensé**, sortie **77** |
| `run_megaste_diag.py` | TOS 2.06 + cartouche Field Service | **SKIP recensé**, sortie **77** |
| `run_etalons.py` | 4 étalons sur `tos102uk`/`tos162us` | SKIP recensé par étalon (`rom_is_free`) |

**Code de sortie 77 = « sauté, recensé »** : ni succès ni échec. `run_all.py` le distingue
et termine par « TOUS LES PALIERS OK — **COUVERTURE AMPUTÉE** », en listant les étapes
qui n'ont rien vérifié. Avant, ces sous-suites sortaient 0 : leur SKIP était imprimé au
milieu de centaines de lignes puis englouti par un « TOUS LES PALIERS OK » plein — le
« vert creux » que ce dossier combat.

Pourquoi `diag_cart` et le cycle-bench ont pu migrer sans rien changer : **leurs deux
programmes prennent la main AVANT le TOS** (cartouche $FA52235F pour l'un, cartouche bench
pour l'autre), la ROM ne sert qu'à construire la machine. Vérifié plutôt que supposé —
dump série identique octet pour octet sous `tos102uk` (50 Hz), `etos192fr` (50 Hz) et
`etos192us` (60 Hz) ; golden `tests/reference/cyclebench.json`, posé sous `tos102uk`,
passe tel quel sous EmuTOS avec sa tolérance de **0 cycle** (il n'a pas été régénéré).

Pourquoi le séquenceur MIDI, lui, ne peut PAS migrer : son scénario repose sur
l'auto-lancement `#Z` de `DESKTOP.INF` (« Install Application » du TOS 1.04), qu'EmuTOS
n'honore pas — il lit `EMUDESK.INF`. Mesuré le 2026-08-28 : sous `etos192fr`, C: est bien
monté mais Cubase ne démarre pas, **0 octet MIDI émis**, on reste sur le bureau.
`disks/sting_ethernec.st` et `disks/wsdetect.st` sont sous licence CC0, d'après le mainteneur (2026-11-04). Versionnés, hors paquets.

Cubase Lite lui-même est le freeware Steinberg du 26.04.1999 (`disks/cubase_lite.st`) ;
ce qui reste non redistribuable, c'est le TOS 1.04 dont le scénario dépend.
Sans les deux ROM Atari, il reste **11 auto-tests + 39 étalons machine** (ST ×20, STE ×19 au manifeste, recompté 2026-10-20) — c'était **5** avant les deux passes d'A10 du 2026-08-28 : migration de trois démos sur EmuTOS, puis l'étalon spec512 GÉNÉRÉ.

Les **4 étalons à disque généré** (`overscan_top`, `trace_odd`, `scroll_8264`,
`scroll_8265`) ont été migrés sur EmuTOS le 2026-08-19 : leur programme est un secteur de
boot autonome (il pose lui-même résolution, palette et base écran), donc le TOS ne fait que
le charger. Vérifié plutôt que supposé — capture EmuTOS vs capture TOS propriétaire = 0 px,
oracle Hatari EmuTOS vs oracle Hatari TOS = 0 px, références inchangées.

Trois **démos** de plus ont été migrées le 2026-08-28 (chantier A10) : `cuddly_demos`,
`nocooper`, `nocooper_greetings` passent de `tos102uk` à `etos192fr`. Elles ne bootent pas
d'un secteur autonome — c'est le TOS qui les charge — mais l'image, elle, n'en dépend pas :
**seule la durée du boot change**, donc la numérotation des trames. Preuve : la capture
NeoST sous EmuTOS est **byte-identique** (0 px / 114816, crop `buffer_noled`) à la
référence oracle Hatari posée sous TOS 1.02, et les références commises sont INCHANGÉES ;
contre-épreuve à l'oracle sur `cuddly_demos` (Hatari + EmuTOS rend la même image, trame
3720 ↔ trame NeoST 3654). Recalage : `--frames` 3500 → 3655, 6802 → 6932, 29500 → 29700.
**Méthode** : balayer les trames à **pas 1** et retenir CELLE qui est à 0 px, jamais la
moins pire — sur ces écrans animés la trame voisine est déjà à 7 548 px (`cuddly_demos`)
ou 19 069 px (`nocooper`).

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

### Les images disquette ne sont plus modifiées par les runs (A14, 2026-08-28)

`neost-headless --disk-ro` : les écritures secteur de la machine invitée restent dans
l'image **en RAM** ; le fichier hôte (`.st`, `.msa`, `.dim`, et l'overlay `.wd1772` d'une
STX) n'est jamais réécrit. Ce n'est **pas** une protection en écriture — le programme
relit ce qu'il a écrit, donc l'émulation est inchangée ; c'est le *write-through* vers le
fichier qui est coupé.

Pourquoi : deux images **suivies par git** avaient été modifiées dans l'arbre par des runs
(Eliminator le 2026-08-25, `disks/diskA.st` par le test F du diagnostic le 2026-08-27), et
`disks/etalons/` en compte 13 — une écriture invitée y ferait dériver la donnée d'entrée
d'un étalon en silence.

Preuve, sur le seul programme de la pyramide qui formate vraiment une disquette (test F du
diagnostic MegaSTE, qui écrit sur A **et** B) : avec et sans l'option, le dump série est
**byte-identique** (11 Pass, 0 Fail, « Q Tests Completed », « No VME board ») ; sans
l'option les deux fichiers changent de md5, avec l'option ils sont intacts.

Qui l'utilise : `run_etalons.py` sur **toutes** ses captures, et `run_megaste_diag.py`, qui
**échoue** si ses images sacrificielles ont bougé d'un octet — c'est le garde-fou de bout
en bout d'A14 (palier `full`). Au palier `fast`, `check_headless_options.py` ne vérifie que
l'existence et l'annonce de l'option : aucun programme invité n'y écrit sur disquette.

⚠ Hors périmètre : les images **ACSI** (`--acsi`, `--sd1/2`) et le disque **GEMDOS**
(`--gemdos`) écrivent toujours sur l'hôte. Une image ACSI se protège en la copiant.

## Ordre de débogage affichage conseillé

Du plus simple au plus violent, chaque étape suppose la précédente acquise :

1. **Spectrum 512** — ✅ **RÉSOLU** (100 % pixel-identique à Hatari, sans flicker) : stabilité
   de la palette par ligne (synchro CPU↔faisceau de base).
2. **The Cuddly Demos** — suppression des 4 bordures (timings HSYNC/VSYNC).
3. **Enchanted Land** — sync-scroll horizontal (bascule 50/60 Hz au cycle exact).

---

## 1. Shifter / synchro CPU-vidéo

Le ST n'a ni scrolling matériel, ni split-screen, ni copper : tout passe par la
réécriture des registres Shifter (fréquence 50/60/71 Hz, résolution, palette) à des
cycles précis du 68000 PENDANT le balayage. → réf. NeoST : `Shifter`, `Machine::runFrame` ;
Hatari : `video.c`, `spec512.c`.

| Étalon | Éditeur | Mécanisme | Cas limite testé | TODO NeoST |
|--------|---------|-----------|------------------|------------|
| **Spectrum 512** | Inshape | Réécrit la palette plusieurs fois par ligne → >512 couleurs affichées | Synchro cycle-près `MOVE.W` ↔ position du faisceau. Défaut : couleurs décalées verticalement, bandes/flicker | ✅ **RÉSOLU** — diaporama étalon **0 px vs Hatari** (4 images), flicker éliminé. Reste : scroll fin mi-ligne |
| **Enchanted Land** | Thalion | Scrolling horizontal pixel-près SANS Blitter : bascule 50↔60 Hz en fin de ligne pour tromper le compteur d'adresse interne du Shifter et décaler l'adresse de base | 1 cycle d'erreur → écran qui saute/déchire ou plante. Exige la géométrie variable EN COURS de trame | « Suppression de bordures » (géométrie mi-trame) |
| **No Cooper** | 1984, 1989 | Écran **greetings** : page med-res 4 bordures ouvertes (chaque ligne : hi@0/lo@12/**MED@20** + 60/50@376/384 + stab@444/456) ; écran principal : nappe raster bord à bord + scrolltext 2 px/trame | Cas d'école `Video_WriteToGlueRes` — **✅ V2 VALIDÉ 0 px vs oracle (2026-07-08)** | Étalons `nocooper` (écran principal, ~6800) et `nocooper_greetings` (`ref_kind: snapshot`, oracle archivé `nocooper_greetings_oracle.png` à 0 px, 5 espaces datés, ~29700) — fetch fujiology auto ; les deux sur **EmuTOS** depuis le 2026-08-28 (A10) |
| **The Cuddly Demos** | The Carebears (TCB), 1989 | 1ʳᵉ démo à ouvrir les **4 bordures** (haut/bas/gauche/droite) simultanément : boucles de NOP calibrées qui commutent la fréquence au moment où le canon atteint les limites de l'affichage standard. Le robot du menu est dessiné puis **effacé en course avec le faisceau** (un seul buffer) : seul un rendu échantillonné PAR LIGNE le voit (cf. `lineSnap_`, commit 08b58e1) | Précision des timings de génération HSYNC/VSYNC + tampons internes Shifter | « Suppression de bordures » (BORDERMASK_*) |
| **Closure** | Sync | Démo moderne à **rasters fins** : la palette est réécrite en cours de ligne sur des écrans denses (64→129 couleurs, puis **153 couleurs** sur la « photo fée » vers la trame 10500). Se joue en **ST + 1 Mo** ; sur **STE** et en **WS2**, la démo trace son logo par une autre ligne plein écran (haute tenue 16 cycles, sans moyenne), portée le 2026-12-05 : étalons `closure_ste` (STE, EmuTOS 256 FR, trame 1790) et `closure_ws2` (`NEOST_WS=2`, trame 1793, 0 px contre Hatari ws2) — cf. `docs/CLOSURE_CHANTIER.md` § Cycle 8. | **A40 : SOLDÉ le 2026-08-30 — le retrait gauche MED (`LEFT_OFF_MED`, « remove left + med stab » qu'Hatari nomme d'après cette démo, `video.c:3974-3997`).** Posée en étalon le 2026-08-30, elle a immédiatement montré un écart oracle de 64 % dont la cause était GÉOMÉTRIQUE, pas chromatique : palettes identiques, et un décalage de +4 px ST ramenait l'écart à 3,2 %. Cause établie par le calcul puis mesurée : Hatari RECOPIE la ligne dans un tampon de 208 o à partir de `raster + 2 + VideoOffset` PUIS applique `STF_PixelScroll` — son ancrage est donc déjà 4 px à droite du faisceau, d'où `shEff = 4 + scrollFinal` = **−4** et non −8. Avec la règle qui va avec (les 8 dernières colonnes du buffer, « entrées » sans source par le décalage, restent à l'index 0), l'écart tombe à **0,02 % (27 px, tous sur la ligne 0)** — le reste est suivi en A41 | Étalon `closure` (écran 153 couleurs, `--frames 10501`, ST 1 Mo, `etos192fr`) — **`ref_kind: snapshot`** tant qu'A41 n'est pas fermé, mais l'oracle est désormais COMMIS à côté (`tests/reference/closure_oracle.png`) : la self-capture garde la non-régression au pixel, l'oracle permet de re-mesurer l'écart sans relancer Hatari. Le disque est dans le dépôt (`disks/etalons/closure.msa`), pas de fetch. ~20 s, 2ᵉ mur du palier pixel. Journal d'enquête : `docs/CLOSURE_CHANTIER.md` |

### Quirk connu — PAS un bug d'émulation

- **Spectrum 512 sous ROM NTSC** : images déchirées/tramées au lieu du dégradé 512
  couleurs, parce que la ROM `…us` démarre la machine en 60 Hz (cf. § *Configuration :
  PAL/NTSC* en tête de document). Identique sous Hatari (0 px), sur ST **et** sur STE.
  Lancer ces disques avec `tos102uk`/`tos102fr`/`tos162uk`…

- **`overscan_top` : 144 px d'écart oracle qui ne se refermeront PAS** (A40, tranché le
  2026-08-30). Sur les 5 lignes de transition 60 Hz (`left+2 / right-2`), les deux
  émulateurs sont d'accord sur l'état Glue — la trace `--trace video_border_h` d'Hatari
  dit `detect left+2 / right-2 60Hz 53<->373`, exactement le masque de NeoST. L'écart
  vient de la RECOPIE d'Hatari, qui range les 2 octets « left+2 » dans les 2 derniers
  octets de la bordure gauche de son tampon : en basse résolution 2 octets ne sont pas
  4 pixels mais **un mot de plan sur 16 pixels**, d'où 16 px de plans mixtes à chaque
  bout (index 8 = $333 en tête, index 7 = $555 en queue). NeoST rend le décalage
  physique de 4 px. Détail et arithmétique : `docs/HATARI_DIVERGENCES.md` §
  2, « Lignes 60 Hz isolées `left+2 / right-2` (A40) ». **Cet étalon reste donc `ref_kind: snapshot`.**

- **Captain Blood** (ERE, crack 42-Crew anglais) : au chargement, le jeu scanne la ROM
  TOS à la recherche de la chaîne `AZER` (table clavier AZERTY, code en RAM `$1d69a`).
  TOS **français** détecté → affiche « KEYBOARD PROBLEM » (Cconws VT52) puis attend une
  touche et **reboote**. Comportement IDENTIQUE sous Hatari (oracle vérifié trame à
  trame) : ce n'est pas l'IKBD/ACIA. **Lancer ce crack avec un TOS US/UK** (`tos102uk`)
  → le jeu démarre (écran planète) et se joue normalement.

## 2. MFP 68901 / interruptions

Timers et IRQ poussés à fréquences extrêmes (rasters, musique, digidrums). → réf. NeoST :
`Mfp`, `Scheduler` ; Hatari : `mfp.c`, `cycInt.c`.

| Étalon | Mécanisme | Cas limite testé | TODO NeoST |
|--------|-----------|------------------|------------|
| **The Union Demo** (menu) | Timer B = IRQ par ligne de balayage (rasters/lignes de couleur) **+** Timer A = musique en fond | Priorité des IRQ, latence de prise en compte de l'exception 68000, **réentrance** (IRQ pendant IRQ). Défaut : blocage CPU (Line F / Bus Error) | Timer B/A faits ; reste latence IRQ au cycle (cf. `cycle-accuracy`) |

## 3. YM2149 PSG / digidrums (PCM)

Le YM2149 ne sait pas jouer d'échantillons : les jeux émulent une voix numérique en
modulant le **volume** des canaux à très haute fréquence, cadencé par le **Timer A** du
MFP (souvent >8 kHz). → réf. NeoST : `YM2149`, `Mfp::timerA_*` ; Hatari : `psg.c`, `sound.c`.

| Étalon | Mécanisme | Cas limite testé | TODO NeoST |
|--------|-----------|------------------|------------|
| **Xenon 2: Megablast**, **Turrican** (musiques J. Hippel / D. Whittaker) | Volume des canaux YM réécrit à chaque IRQ Timer A → voix/percussions PCM | Synchro MFP↔YM2149 parfaite. Défaut : aliasing sévère, craquements, dérive de la hauteur tonale | Timer A event-count fait ; reste « décodage son sur l'horloge d'émulation » (précision cycle) |

## 4. Contrôleur disquette WD1772 / protections

Les protections (souvent Rob Northen) exploitent des caractéristiques PHYSIQUES non
standards du flux magnétique, qu'une émulation WD1772 « haut niveau » (logique) ne
reproduit pas. → réf. NeoST : `Fdc` ; Hatari : `fdc.c`, `floppies/stx.c`.

| Étalon | Mécanisme | Cas limite testé | TODO NeoST |
|--------|-----------|------------------|------------|
| **Dungeon Master** | FTL | « **Fuzzy bits** » : flux affaibli volontairement → le WD1772 lit alternativement 0 ou 1 à chaque passage. + secteurs de tailles exotiques (8192 o) | Fidélité au flux physique (format `.STX`/`.IPF`) : timing de rotation exact + registres d'erreur du contrôleur. Une émulation logique échoue à lancer le jeu | « Support STX (Pasti) » + « Timing réel » (FDC cycle-exact) |

## 4 bis. Séquenceurs MIDI — Cubase Lite joue un SMF (2026-08-23)

Le séquenceur exerce d'un coup l'ACIA 6850 (`$FFFC04/06`, TDRE/TIE à 31 250 bauds),
le Timer A du MFP (horloge MROS), le GEMDOS HD (`Pexec`, `Fopen/Fread`) et le
convertisseur `tools/midi_simplify.py`. → réf. NeoST : `MidiAcia`, `Mfp`, `GemdosHd` ;
Hatari : `acia.c`, `midi.c`, `gemdos.c`.

| Étalon | Configuration | Ce qui est vérifié | Recette |
|--------|---------------|--------------------|---------|
| **Cubase Lite** (Steinberg 1996, MROS, sans clé) + `disks/midi/BLUES/ALBERTAM.MID` | **TOS 1.04 FR**, Mega ST, 1 Mo, mono, `--gemdos disks/midi` (EmuTOS : MROS panique, incompatibilité connue) | 200 notes : hauteur, ordre, **vélocité**, durée (±12 ms + 0,2 %), **pédale CC64**, **pente de tempo** (1,001, tolérance ±0,5 %), **gigue σ < 5 ms** (mesuré 0,4-1,7 ms) | `python3 tools/run_midi_sequencer.py` (palier `fast`, ≈3 s ; **SKIP recensé + sortie 77** si le TOS 1.04 FR ou Cubase Lite manquent) ; `--song disks/midi/CHOPIN/RAINDROP.MID` pour une autre pièce ; `--keep` garde `midi.log` + la capture |

Mécanique : `DESKTOP.INF` auto-lance `CB_LITE.PRG` (ligne `#Z`, TOS 1.04) ; souris
relative `--mouse-at` vers *File → Import…* ; `--azerty` pour taper `SONG.MID` dans le
sélecteur (TOS FR = AZERTY, sinon le M se perd) ; `|` = Enter du pavé = Play ;
`--midi-dump` journalise chaque octet MIDI OUT daté du cycle 68000 ;
`tools/midi_compare.py` compare (ou convertit le journal en SMF : `--to-smf`).

Quirks **de Cubase Lite** mesurés ainsi (pas des bugs NeoST, cf. `disks/midi/README.md`) :
note-off émis un tick interne en avance (−1,6 ms à 150 bpm, −5 ms à 55 bpm) ;
doublure à l'unisson ou note répétée sans trou → note coupée à 2 ms (`--detach` du
convertisseur) ; **armure (méta 0x59) en cours de morceau → piste de notes jetée à
l'import** (le convertisseur ne garde que celle du tick 0).

## 4 quater. Réseau — installer STinG (EtherNEC + NAT, modem)

STinG 1.26 (freeware, P. Rottengatter et R. Andersson) est la pile TCP/IP de référence
des bancs réseau. → réf. NeoST : `Ne2000`, `NatBackend`, `HayesModem` ; modèle et preuves
dans [`EXTENSIONS.md`](EXTENSIONS.md). Hatari n'émule ni l'EtherNEC ni le NAT : pas d'oracle.

### Par l'EtherNEC et le NAT (chemin livré)

`disks/sting_ethernec.st` est prêt (versionné, licences de STinG et d'`ENEC.STX` dans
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
aussi DHCP, que STinG 1.26 n'utilise pas).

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
cartouche de l'EtherNEC et ne convient donc pas (recette EWeb, `TODO.md`).

### Par le modem Hayes en SLIP (banc à poser)

Le modem (`--modem`) est un pont transparent `ATDT hôte:port` ↔ socket TCP. Pour STinG en
SLIP, il manque trois choses, recensées le 2026-11-12 :

1. **`SERIAL.STX`**, le module STinG des ports série (« Modem 1 » = USART du MFP) : il est
   dans l'archive STinG 1.26 mais **pas** sur `disks/sting_ethernec.st` ni ailleurs dans le
   dépôt. `tools/make_sting_test.py` ne le recopie pas.
2. **Un pair SLIP côté hôte** : après `CONNECT`, les octets sont des trames SLIP (RFC 1055)
   qu'il faut router. NeoST n'en a pas ; sous Linux `slattach` ou un `slirp` en mode SLIP
   derrière un serveur TCP feraient l'affaire, rien de tel sur macOS sans Docker. Piste
   retenue : un numéro réservé du modem branché sur le NAT intégré, qui jouerait le serveur
   de terminaux d'un fournisseur d'accès de l'époque.
3. **La numérotation** : STinG ne compose pas lui-même ; il faut son `DIALER` (dans
   l'archive) ou un PRG qui envoie `ATDT …` avant d'activer le port, avec `ROUTE.TAB` sur
   `Modem 1` et une adresse IP fixe.

Sans ces trois pièces, le seul chemin modem vérifié reste le pont octets ↔ TCP sans pile
TCP/IP côté ST (`tools/make_net_test.py`, `EXTENSIONS.md` § Modem).

## Tests BLiTTER de Cyprian (2026-12-10)

Sept programmes écrits par **Cyprian** pour juger un blitter recréé en FPGA contre le vrai
(exxosforum.co.uk, fil t=79 « Blitter recreation project », 2019-2022). Chaque couleur dit qui
tient le bus : blanc, gris et rouge pour le CPU, noir, bleu et vert pour le blitter. Ils
mesurent la prise et la restitution du bus, le partage 65/64 accès en mode partagé, le départ
après MOVE, ASL.W ou ADD.W sur `$FF8A3C` (après un MULU ou un DIVS) et la date des écritures
du blitter dans la palette. STE, basse résolution, 50 Hz. **Bloquants de release depuis la
0.7.5** (`docs/RELEASE.md`, étape 5).

Les trois archives, photos du STE réel comprises, sont versionnées dans
`disks/etalons/cyprian/` depuis le 2026-12-10 : Cyprian a confirmé leur licence libre,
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

| Test | Échelon | Ce que vaut la référence (`tests/reference/cyprian/`) |
|---|---|---|
| `BLIT_H6A` | `hardware` | Photo : 1,62 période de bandes entre la rangée du haut et les barres verticales, NeoST 1,58. Boîte rouge de 4 accès bus, relevée par Cyprian sur un STE réel. Hatari : 0 px |
| `BLiT_H6a4f` | `hardware` | Photo : barres rouges à −184,4/+72,1 px du centre des chiffres, NeoST −185,8/+71,0. Hatari : 0 px |
| `BLT_STE` | `hardware` | Photo, relevé à la main : crans à 213,8/278,5 px, NeoST 213/277. Hatari : 0 px |
| `BLT_STE2` | `hardware` | Photo : rangées 6-15 à +7,9 px des rangées 1-5, NeoST +8 ; motif du blitter sur la 1ʳᵉ ligne de la rangée 5. **Hatari : 139 px**, sur cette ligne, que la photo contredit |
| `BLiT_H6a4h` | `hatari` | Image attendue jointe = capture d'Hatari (832×552) : NeoST l'égale au pixel. Pas d'image de machine réelle |
| `BLiT_R1` | `hatari` | Image jointe = capture d'émulateur (384×270) : mêmes boîtes, police du TOS différente. Hatari : 0 px |

Les références sont des captures NeoST sous EmuTOS 256 FR ; TOS 1.62 UK rend la même image
au pixel. Leur grade vient de l'accord mesuré avec la photo, à la précision de la photo
(1 à 2 px ST, quand une erreur de timing du blitter se voit par pas de 4 px). EmuTOS 256 US
démarre à 60 Hz : `BLIT_H6A`, `BLT_STE` et `BLT_STE2` ne posent pas la fréquence et changent
d'image. Recette, preuves et histoire : `CASE_STUDIES.md` « Tests BLiTTER de Cyprian ».

## Démos ajoutées le 15 novembre 2026

Les huit productions sont dans **Floppies**, sous `etalons/demos/` (neuf images avec
les deux disques de Punish Your Machine). Le nom indique machine et RAM. PAL 50 Hz :
TOS 1.02 UK pour ST, TOS 1.04 UK pour Ika et shforstv, TOS 1.62 UK pour STE.
Les ROM Atari restent privées. Le scan Floppies se rafraîchit automatiquement sous
deux secondes, ou par **Refresh**. Les versions AUTO de Blue Period, Infinite Live,
Ika et shforstv démarrent sans disque dur virtuel; exécutables inchangés.

| Production | Étalon(s) | Portée du verdict |
|---|---|---|
| Blue Period | `blue_period` | Effet observé identique à Hatari, grade D ; retour visuel utilisateur positif dans NeoST le 2026-11-15 |
| Infinite Live of the Blitter | `infinite_live_blitter` | Capture isolée identique à Hatari, grade D ; le nuage de points et le clignotement du scroll final viennent d'une interruption de la démo qui écrase A0 pendant les copies logicielles du TOS, et disparaissent quand le blitter est actif ([étude de cas](CASE_STUDIES.md#infinite-live--un-registre-écrasé-par-linterruption-de-la-démo-2026-12-27)) ; EmuTOS revient au bureau |
| The Overscan Demos | `overscan_demos` | Menu/scroller comparé à Hatari (grade D). Les 244 pixels de fond en colonnes 410–411 des bandes stabilisées suivent le bord mesuré sur STfm WS3. |
| Suretrip 49% | `suretrip49_tunnel` | Tunnel comparé à Hatari (grade D). Les colonnes 410 et 411 du bord stabilisé reprennent le fond (224 pixels différents hors LED). |
| The LoSTE Screens | `loste_sowatt_st`, `loste_newyear_ste` | Fullscreens atteints sous TOS Atari, comparaison Hatari non tranchée ; EmuTOS bloque le chargement. Barre noire à droite de SOWATT : dessinée par la démo (couleur 15 après 384 pixels, vérifié en RAM le 2026-12-28) ; la bande à sa droite est la couleur de fond, limite d'après la capture OSSC d'un STE |
| Ika I Compofylla | `ika_compofylla` | Motifs busdisplay et scroll après correction de l’historique CPU ; snapshot, phase matérielle à confirmer |
| shforstv | `shforstv` | Forêt en mouvement depuis disquette AUTO, Espace à 2020 et capture à 2400. Accord avec Hatari hors des deux colonnes du bord stabilisé (520 pixels de fond sur STfm WS3). |
| Punish Your Machine | `punish_your_machine`, `punish_your_machine_stcnx` | Crédits du menu ; logo devant le texte voulu par la démo ([étude de cas](CASE_STUDIES.md#punish-your-machine--le-logo-devant-le-texte-est-voulu-2026-12-27)) ; écran ST Connexion (F8 du menu HELP, disque B à 10200) identique à Hatari au pixel, grade D, depuis le décompte engagé à l'arrêt du MFP (2026-12-05) ; autres parties non couvertes |
| what.if.game (SYNC, 2022) | `whatifgame` | Moteur à défilement de 4 pixels par la résolution 3 du Shifter (horloge arrêtée), identique à Hatari @ 36a8acf0 sur 17 points de 2600 à 9000, grade D ; ST 4 Mo, Espace à 700, capture à 4600 ; tourne aussi sous EmuTOS 192 Ko (page web) |

Un snapshot vert signifie uniquement « comportement inchangé », même lorsque le
comportement est incorrect. Les améliorations à faire vivent au TODO, item
**Démos du 15 novembre : rendu et couverture à compléter**. Audio non validé.

Le harnais `compare_titles.py` active désormais `--patch-tos on` avec un disque
GEMDOS virtuel : sous EmuTOS, `off` empêchait de choisir C: comme lecteur de boot.
Le boot rapide reste désactivé et les disquettes natives conservent `off`. A/B
Blue Period contre Hatari `f0736b24`, `Fopen A:\EMUDESK.INF` sans démarrage contre
`Fopen C:\EMUDESK.INF` puis `Pexec C:\BLUE_PRD.PRG`. Cela corrige le protocole
de comparaison ; aucune modification de l'émulation matérielle n'en découle.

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

## Compatibilité des démos sur STF et STE

Pour qualifier un écart, relever l’édition de la démo, la scène, le modèle, le
TOS, la RAM et la fréquence vidéo. Sur STF, relever aussi l’état de réveil du
GLUE et, s’il est connu, celui du Shifter. Les états de réveil du GLUE décrits
pour le STF changent le moment où une écriture ouvre la bordure. Le STE a
d’autres seuils. Voir la [synthèse technique ST STE Scanlines](https://temlib.org/AtariForumWiki/index.php/ST_STE_Scanlines),
la [présentation de Troed](https://blog.troed.se/posts/overscan-and-sync-scrolling/)
et le [banc GLUE sur le modèle STE, grade D](GLUE_SWEEP.md).

| Production | Compatibilité documentée et verdict NeoST |
|---|---|
| **The Overscan Demos** | L’édition d’origine ciblait le STF. En 2004, Paulo Simoes a adapté les effets plein écran pour le STE tout en gardant la compatibilité STF. Les deux éditions ont des CRC distincts, indiqués dans la recette ci-dessus. L’édition 2004 passe les étalons du menu et du défilement sur les deux machines. Les écrans Spectrum 512 restent à parcourir. [Annonce de juillet 2004](https://dev.atarilegend.com/news?page=65), [fiche Atarimania de l’édition 2004](https://www.atarimania.com/games/atari-st-demos-overscan-demos-04-25901). |
| **Just Musix 2** | Production répertoriée pour STE par Pouët. Le disque 1 passe le parcours `just_musix_ste`. Sur le ST de base testé, il écrit dans le registre du Blitter à `$FF8A20`, suivi d’un arrêt CPU. Hatari reproduit l’arrêt sous TOS 1.02 UK. Ce résultat porte sur un ST sans Blitter. [Catalogue de Dead Hackers Society](https://www.pouet.net/groups.php?which=227), [trace NeoST](FX68K_BENCH.md#démonstrations-ste-démarrées-sur-st--pc-empilé-sur-berr). |
| **Omega Demo** | L’effet Full Overscan présente déjà des défauts sur la capture PAL d’un vrai ST publiée par DHS [A]. Le défileur d’origine donne lui-même des conseils de réchauffement et de remise sous tension. Dans NeoST, la bordure gauche s’ouvre en WS2 du STF, avec deux états du Shifter couverts par `omega_ws2` et `omega_ws2_filmed`. Le rendu rogné observé sur STE reste un résultat d’émulation [D]. [Capture DHS](https://vdb.dhs.nu/omega-omegademo.mp4), [historique de l’effet](https://aldabase.com/2016/01/15/full-overscan-by-omega/). |
| **The LoSTE Screens** | SYNC a repris deux anciens écrans de SoWatt et de Swedish New Year Demo 2 pour les adapter au STE. Le logo centré seulement en WS2, décrit dans la documentation technique, concerne l’ancien écran « neige TV » de TCB. Le rendu différent de `NEWYEAR2` sur ST reste à expliquer [F]. Il faut comparer la même édition et la même scène sur matériel. [Historique de SYNC](https://demozoo.org/groups/2256/), [ST STE Scanlines](https://temlib.org/AtariForumWiki/index.php/ST_STE_Scanlines). |
| **Closure** | SYNC cible les deux familles. Le brouillage des logos SYNC et X-DISTING et du BIGSCROLL sur STE était une régression NeoST du rejeu du Shifter. Les étalons couvrent les deux logos sur STE et BIGSCROLL sur ST et STE. [Fiche de la production](https://demozoo.org/productions/151601/), [diagnostic et recettes](CLOSURE_CHANTIER.md). |
| **Ika I Compofylla** | L’auteur explique comment l’effet affiche les valeurs présentes sur le bus CPU. Sur la scène tardive comparée, NeoST montre un motif et Hatari un fond uni [D]. L’étalon actuel garde le rendu NeoST. Une capture de cette séquence sur le même modèle, avec le même exécutable, permettrait de trancher [F]. [Explication de tIn et images sur matériel](https://beyondbrown.d-bug.me/post/anatomy/), [étude du bus CPU](CASE_STUDIES.md#ika--affichage-du-bus-cpu). |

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

| Titre | Groupe, année | Configuration exigée | Archive | SHA-256 |
|---|---|---|---|---|
| Chipo Django 1 | Rabenauge, 2021 | STE ou Falcon, RGB | <https://files.scene.org/get/parties/2021/deadline21/wild/django01-final.zip> | `7b80fe6819f99e0388b2a7f5d4fc0add7e82f24964a57c3a1f1b4827d6c0539c` |
| Are You Experienced? | EKO, 1994 | Falcon RGB | <http://falcdemos.atari.org/archive/extremly_kriminal_organisation/1994.are_you_experienced/r_u_exp.zip> | `40fb02d796c6d0b5d5420a07681b707d2e0869c32850c90abb3d7c86a3ea057f` |
| Electric Night | Dune, 2016 | Falcon 4 Mio, DSP, RGB ou VGA | <https://ftp.untergrund.net/users/ltk_tscc/fujiology/FALCON/DUNE/ELECTRIC.ZIP> | `e74a0daaafb7abc4df1d0fe2c2cf7d9f2b56649fc0ebf6e0d7560e9820274b1a` |
| in2ition | Mystic Bytes, 2013 | Falcon 4 Mio, FPU, RGB | <http://files.dhs.nu/party/sillyventure2013/in2ition.zip> | `6691a592e38660abfef3d2bc2cac1f76d9c65ae91c7895f0d8482e9abae014aa` |
| Joy 1.1 | New Beat, 2019 | Falcon 4 Mio, DSP, RGB ou VGA 50 Hz | <http://nb.atari.org/productions/JOY11.ZIP> | `72f5f7e039600308e1fb3ccb2cdb7a19ed9f91f5301256d554d872ec76b32f08` |
| 1600 x 600 | Archangel, 1995 | Falcon RGB, deux touches | <http://no-fragments.atari.org/no_fragments_04/archive/demos/arch/1600x600.zip> | `8d29c72908bf1d2ae665ff3cc7ded93e6bf120f3eb5991e15ec89b7b954a9645` |
| E.K.O System | EKO, 1995 | Falcon, 3,5 Mio libres, DSP | <http://no-fragments.atari.org/no_fragments_04/archive/demos/eko/exosys.zip> | `1d09c50f38be60ecd6621cfe53a5f174f41d68cec3f04aaf36268b1838da9fcc` |
| Hmmm | Escape, 2001 | Falcon 4 Mio 16 MHz, RGB (VGA 100 Hz) | <http://no-fragments.atari.org/no_fragments_04/archive/demos/escape/hmmm.zip> | `33f58c6f69ea1e785f6a661c5878f9dfc580ddb90fcee4643cfe6873c56ddf86` |
| Sonolumineszenz 1.2 | Avena, 1997 | Falcon, DSP, RGB ; Espace | <http://no-fragments.atari.org/no_fragments_04/archive/demos/avena/sono1_2.zip> | `46553d544df743be2bb6b5cd471a03c6bb5ba270888d11f4e1ea3dab0480b4f8` |
| Lost Blubb | Lazer, 1995 | Falcon, 3,6 Mio libres, RGB seulement, menu à la souris | <https://ftp.untergrund.net/users/ltk_tscc/fujiology/FALCON/LAZER/BLUBB.ZIP> | `90c1ed85cd9a2345384aee705164643eb727f63542d0bbcfb1b34efc379ec242` |
| Papa Was A Bladerunner | EKO, 1994 | Falcon RGB (pas VGA) | <http://no-fragments.atari.org/no_fragments_04/archive/demos/eko/bladerun.zip> | `248353d735004ecad1d8dfc7b802b7603b06630079961940d9da389a999d2c71` |
| Warum | Lazer, 1993 | Falcon | <http://no-fragments.atari.org/no_fragments_04/archive/demos/lazer/warum.zip> | `0a59b93cf118c1b01849063027532ac7a85f1630b0af9d2238452f75d40455c0` |
| Autowaschen Verboten | Lazer, 1994 | Falcon | <http://falcdemos.atari.org/archive/lazer/1994.autowashen_verboten/autoverb.zip> | `6071c1a8e7910f9b26ba91de1eb46536a006ecdbce2847ebd59cdb77addb4cb6` |
| Obnoxious | Inter, 1995 | Falcon RGB/TV PAL, 3,6 Mio | <http://falcdemos.atari.org/archive/inter/1995.obnoxious/obnox.zip> | `285985e8147cc4602b8b02e181d427f064a97b9bf307ee6995d1af0b399b46aa` |
| Enraged | Avena & Digital Chaos, 1995 | Falcon ; Espace | <https://ftp.untergrund.net/users/ltk_tscc/fujiology/FALCON/AVENA/ENRAGE.ZIP> | `8e8f556e43e6cb0b1486021fd442cd9fcce58117a51b634fe69064c976be4967` |
| Lockup 1.3 | Mystic Bytes, 2018 | Falcon 4 Mio (14 Mio selon Hatari) | <http://files.dhs.nu/files_demo/Lockup_v13.zip> | `27fb4a54c12f33eadef553ce146574358ec847bbe7bb0823af7e171c56b3fe58` |
| Beams | tSCc, 2005 | Falcon 4 Mio, RGB ou VGA | <https://ftp.untergrund.net/users/ltk_tscc/fujiology/FALCON/TSCC/BEAMS_V01.ZIP> | `80b7a9c063b06f11bc4a21bc1e7b97f2f6ee9136a57b42831bf567bd90e857f8` |
| Delta | Lineout, 2003 | Falcon 3,4 Mio, menu au clavier | <http://files.dhs.nu/files_demo/delta.zip> | `a2b86bf34ef20edc7e458027f66d2d41c5d164455db346362050989be0f3348c` |
| Yepyha | Toons, 1996 | Falcon | <https://ftp.untergrund.net/users/ltk_tscc/fujiology/FALCON/TOONS/YEPYHA.ZIP> | `450ebde719ea08c50b2d4e1fa0a55f80429c604fb0f4e1f12f9c066a4efd66d2` |
| X-tasie | Trio | Falcon, MMU, souris | <http://pmandin.atari.org/download/bin/xtasie.zip> | `30d75fec3eea19702d8ddfa68c6cb8b0bed8ba05889add0c10664574f8d0bd58` |
| Whirlpool 128k | Extream | Falcon | <http://no-fragments.atari.org/no_fragments_04/archive/demos/xtream/whirl.zip> | `52f83db26fba48417729ae102cfd89c82c67ce2ba457ebe980e157a76995f7a8` |
| 124 Beers Later | Trio, 1994 | Falcon VGA, DSP | <http://pmandin.atari.org/download/bin/124beers.zip> | `01ca95fd656c241105eb3ee3075f93bab0787b48aed09b226de13aa73ce7c29d` |
| Chaos A.D. | DNT Crew, 1994 | Falcon ; touche | <http://no-fragments.atari.org/no_fragments_04/archive/demos/dnt_crew/chaosad.zip> | `2d817dcefb26d38e6e9e9016ac1264802f0d377671e1a2888b8bd70cf546b29d` |
| Agony | DNT Crew, 1994 | Falcon ; nom de module à taper | <http://falcdemos.atari.org/archive/dnt_crew/1994.agony/agony.zip> | `3a855ea717cbc028fbecb414effc4e95812451f2b2c1b3a73d9122f18b62f11e` |
| TT-Highres | tSCc, 2008 | TT 4 + 4 Mio, VGA | <http://files.dhs.nu/files_demo/tt_hires.zip> | `514921f633dbaac72c589f73c89c6b273e3c87e32eeec91ccb4a1e99dc4ffc0f` |
| Dynamite | Unit 17, 1992 | STE, Mega STE ou TT, 2 Mio | <http://files.dhs.nu/files_demo/dynamite.zip> | `a1acf940f30c04bb1c97c642245aa4428bc4d966a5eefe49efe510c34e8439ba` |
| Glasstro (512 o) | tSCc, 2002 | TT ou Falcon | <https://ftp.untergrund.net/users/ltk_tscc/fujiology/TT/TSCC/GLASSTRO.ZIP> | `a37517d4a490937139111e97fbb53008043267c7fd2910b16c9f969db9a3fdb2` |
| 256MBROT (256 o) | tSCc, 2001 | TT ou Falcon (ST basse) | <https://ftp.untergrund.net/users/ltk_tscc/fujiology/TT/TSCC/MANDEL.ZIP> | `fa3146f976dea1b83c3ffdd5e1a3da190dcfed2f1761d72e3d2675644a248673` |
| TT-Noise (128 o) | KÜA, 2010 | TT | <https://www.fujiology.org/TT/KUA/TTNOISE.ZIP> | `d8592fc1eef76ac7374ce05b3df4769c10fed11fba7c4abf53d147a16466d01c` |
| Monscape | Escape, 2022 | TT 4 Mio, moniteur ECL | <http://files.dhs.nu/party/sommarhack2022/demo/monscape.zip> | `d8511d8d84a7d72393e024b383151e8ef2c19a856935594bb65a2f954d44ea5b` |
| Elegant Machinery | Evolution, 2019 | TT, plus de 16 Mio de TT-RAM (32 Mio essayés) | <http://files.dhs.nu/files_demo/elegant.zip> | `3287f3a211b0bba7efc3dbe5d3134b9e70076a5a8a4dc2a726df0b083a52cfda` |
| Entracte | EXA, 1996 | Falcon RGB ; compte les cycles du 68030 au départ | <http://falcdemos.atari.org/archive/exa/1996.entracte.96k/entracte.zip> | `21a79d1adb68601f18eb5ce90392783ebd9d8234ade93ea68b027865acfda87d` |
| Cycedelic Knockout | Mugwumps, 1994 | Falcon, bureau en mode Falcon | <http://falcdemos.atari.org/archive/mugwumps/cycedelic_knockout/knockout.zip> | `57bb67a77f54372dca9ff8b86a86a8edc5cf5f2e566e7d127ff8324c7aa10146` |
| Silly Venture 2k19 invitro | Mystic Bytes, 2019 | Falcon, 14 Mio | <http://files.dhs.nu/files_demo/sv2019inv.zip> | `17f4259ecfdefc2479f4ee968d34389945117e0e8cf7dcb2e26e8d2ddae1b892` |
| Bound 4 | Crac, 1994 | Falcon | <http://falcdemos.atari.org/archive/crac/1994.bound4/bound4.zip> | `4818be8c8478f7fdbb6bdb44541bec3f403fce1bf50c2272a2af35130451527b` |
| Stocasto | NoCrew | Falcon | <http://files.dhs.nu/files_demo/stocasto.zip> | `6e4bc549d77ac4f03408ee7f2246f1c1c32763db7c8fab9e464225507bd1f21d` |
| Atari UK demos (PLASMA50) | Black Scorpion Software, 1993 | Falcon RGB/TV | <https://ftp.untergrund.net/users/ltk_tscc/fujiology/FALCON/BSS/UKDEMOS.ZIP> | `e533a6900c80d78b547ee319c4b70f36ab2a5ce78517a0a0272b02d722b60fc5` |
| Time Out | Mystic Bytes, 1998 | Falcon | <http://falcdemos.atari.org/archive/mystic_bytes/1998.time_out/time_out.zip> | `a6fc5aa28ad17fefee5a07a7266b727e1a2b58718363b5b3cead49455c1c05ee` |
| Terrorise Your Soul | tSCc | Falcon (MMU selon Hatari) | <https://ftp.untergrund.net/users/ltk_tscc/fujiology/FALCON/TSCC/TERRORF.ZIP> | `0bc2e09265df9828196829ca204f178a3264c6fa546daf4a62ee09cdfcbe0c13` |

### Shower 1.1 sur Falcon030

La [compilation Floppyshop](https://www.exxosforum.co.uk/atari/PDL/FLOPPYSHOP/index.htm)
`FALC-4787.zip` contient `F-4787/SHOWER/SHOWER.TTP` et sa notice du 4 juillet
1995, signée Blade of New Core. SHA-256 du TTP
`800d8a5d48fbf313b50670161f1403f3c3f22259564b61e2266cff7cc3d4703d`.
Le [catalogue NewCore](https://demozoo.org/groups/2218/) répertorie les versions
1.0 et 1.1. Le lien avec le [dépôt de Tord Bärnfors](https://github.com/tordbarnfors/shower/tree/2421ff39c6150249efb2f89e24cbb3165e5be68a)
reste à confirmer.

Essai manuel NeoST le 14 décembre 2026, Falcon030, TOS 4.04, 4 Mo, lecteur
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
| [Beams](https://demozoo.org/productions/9631/), The Sirius Cybernetics Corporation | [BEAMS_V01.ZIP](https://fujiology.org/FALCON/TSCC/BEAMS_V01.ZIP), `966aed1c4fe32357d2373734199dd7db1908bbbcd102b5af171f31842d080e24` | Décompresser dans `falcon` pour obtenir `falcon/beams`. Cas `beams-falcon`, TOS 4.04, RGB, 4 Mio. |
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
`NEWDESK.INF` (`#Z 01 C:\RUN.PRG@`, `#E 18 04 00 06 00 1A …`), comme sur le fer. (Du
2026-12-04, 1ee68297, au correctif de la même journée, l'INF virtuel prenait le mode de la
NVRAM, ce que le TOS ne fait pas.) Hatari : `--harddrive C --disk-a inf.st --sound 48000`, piste son de l'AVI. Le son
commence vers 26 s chez NeoST, 48 s chez Hatari.

### Fraktal (Mandelbrot)

[Archive Atari-PD FA_009](https://www.atari-pd.de/public-domain/index.php?rubrik=falcon&q=DSP),
SHA-256 `071f1a8d00a930a531730319b74db28daf1a3b2f0d71d63138320f2d4103bc56`.
Le dossier `FA_009/FRACTAL` contient `MANDELBR.PRG`, `MANDELBR.LOD` et
`COL64.PAL`, à garder ensemble. Le README identifie le programme comme PD et
crédite Andreas Binner et Harald Schönfeld. Il cite NeXT pour le code DSP
original, adapté au Falcon par Andreas Binner.

Essai NeoST du 2026-12-07 avec TOS 4.04, 4 Mio, RGB et bureau True Color.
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

| Logiciel | Source, licence, SHA-256 | Résultat |
|---|---|---|
| FreeMiNT 1.19, instantané `428c9f2f` (noyau `mint030`, XaAES, TeraDesk) | <https://atari.joska.no/snapshots/freemint/bootable/freemint-1-19-428c9f2f-tt_falcon_clones.zip> ; GPL v2 ; `9858002a1d3b4e5ae4e75a184908f6b59a589f2d89e2961ce3d2bea880fe93de` | Sous EmuTOS 512k : TT 4 + 16 Mio sur SCSI, Falcon 14 Mio + 68882 sur IDE et SCSI ; sous TOS 3.06 et 4.04 avec HDDRIVER démo. « Memory protection enabled », XaAES et TeraDesk. Script bash : MD5 des binaires lus, écriture relue, bloc libéré lu → SIGBUS (« MEMORY VIOLATION … AA=… PC=… » exacts). `/kern/cpuinfo` : TT 32,0 MHz, 8,01 BogoMIPS ; Falcon 15,8-15,9 MHz, 3,92-3,99 BogoMIPS. |
| FreeMiNT 1.19, instantané `816d5f70` (noyau `mint040`) | <https://atari.joska.no/snapshots/freemint/bootable/freemint-1-19-816d5f70-tt_falcon_clones.zip> · GPL v2 · `d3fbff3c42b936ad56312d85cd79c8ccec98ea8f4855d94b94e39805b38c601e` | `--only mint-falcon040` (2026-12-10). Falcon 040 à 32 MHz, EmuTOS 512 Ko, 14 + 64 Mio, IDE maître. Six binaires lus, 700 000 octets écrits et relus. XaAES journalise le chemin de TeraDesk et un script invité observe son processus dans `/proc`. Ce noyau indique `MMU: none` dans cette configuration. |
| Pilote EtherNEC `ENEC3.MIF` pour MiNTnet, 68020 et plus | Thomas Redelberger, GPL v2 ; <https://raw.githubusercontent.com/EmmanuelKasper/ethernec/afb8bf40ba3034d00073166e9a0757b72ad589f6/ENEC3.MIF> ; `a1387636211ea096b4a478fc26343771c4965447698be7d56c9b9f6e296e9d37` | `--only mint-netusbee` (2026-12-12), avec l'instantané `816d5f70` et ses pilotes USB. Falcon 040 : `en0`, `ping` et TCP par le NAT, disque et clavier USB ([NetUSBee](NETUSBEE.md#freemint-sur-falcon-040)). |
| HDDRIVER 13.02 démo (Uwe Seimet) | <https://www.hddriver.net/downloads/hddrdemo130_scsi.img> (et `_ide.img`, les mêmes octets échangés par paires ; `hddrdemo130.zip`) ; gratuit, non libre ; SCSI `e03f3a4ce32eeaeaf9dc0c37b0d16d3a814b82c642c84ae8ad6d4e60513e61e7`, IDE `e13cd5f8661b7fac0c8fabf346da9c2d4337d3fe938fa6d81b9d6eeea7fc0406`, zip `d858410db5a24c56f5e82d4101e937541c236545403eef455b89af66875197a0` | TT TOS 3.06 SCSI, Falcon TOS 4.04 SCSI et IDE : balayage des bus, « Drives: C », `_drvbits` = 7, `_bootdev` = C:. Greffé par `make_hd_image.py --driver-from` sur une image de 24 Mio, il amorce FreeMiNT. |
| NetBSD 11.1/atari : `loadbsd.ttp`, noyaux `netbsd-ATARITT.gz` et `netbsd-FALCON.gz`, `sysinst.fs.gz` | <https://cdn.netbsd.org/pub/NetBSD/NetBSD-11.1/atari/> (`installation/misc`, `binary/kernel`, `installation/miniroot`) ; BSD ; `d8f8e725…16182`, `27443b09…26db9`, `94c97c47…30a68`, `1408905b…96d77` (SHA-512 des trois premiers vérifiés contre les fichiers `SHA512` du miroir) | TT (EmuTOS, 4 + 16 Mio) : autoconfiguration complète, ramdisk de sysinst chargé depuis A:, `init`, menu de l'installeur, shell, `dd` sur `sd0` relu à l'hôte. Falcon : autoconfiguration (wd0, ncrscsi0) jusqu'au root device ; le ramdisk se charge à un secteur par tour. |

Recette FreeMiNT : `exec u:/bin/bash u:/c/test.sh` inséré avant `GEM=` dans `mint.cnf` ; le
script écrit `/c/result.txt`, relu par `mtools` avec `MTOOLS_SKIP_CHECK=1` (MiNT marque le
FAT16 « sale »). Le bash de ce paquet exige un coprocesseur : `--fpu` sur Falcon.
Recette NetBSD : un PRG d'AUTO forgé fait `Mshrink` puis `Pexec("C:\LOADBSD.TTP", "-b
C:\NETBSD")` ; sysinst.fs en A: (`--disk-at`), `md2a` au root device. `--drive-b off` : avec
deux lecteurs, `fddone()` de NetBSD (`atari/dev/fd.c`, netbsd-11) lit la file d'attente d'une
unité jamais ouverte et panique (défaut de NetBSD, pas de NeoST).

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

Étalons intégrés aujourd'hui : **glue_selftest** (+ `glue_selftest_attr`), **spec512_selftest**, **bus_selftest**,
**mfp_selftest**, **serloop_selftest**, **msa_selftest**, **enec_selftest**, **gemdos_selftest**,
**usatan_selftest**, **netusbee_selftest** (P0, logique pure),
**EmuTOS STE boot**, **spectrum512_diapo** + **spectrum512_diapo2** (ST) +
**spectrum512_diapo_ste** (STE, scramble FIDÈLE == oracle Hatari STE), **overscan_top**,
**trace_odd**, **scroll_8264** / **scroll_8265** (scroll fin STE), **nocooper** et
**nocooper_greetings** (V2, réf. oracle archivée), **closure**, et les sondes générées
(`spec512_bands`/`spec512_view`, `freq_switch`, `scroll_336*`, `blitter_timer`/`blitter_hog`,
`mfp_poll`, `dmasnd_poll`, `vblank_on`/`off`, 16 `blankline_*`) ; fetch auto : **Cuddly Demos**
(`disks/etalons/cuddly_demos.msa`), **No Cooper** (`disks/etalons/nocooper.msa`),
**union_demo** (`optional` : SKIP tant que la disquette n'est pas rapatriée).
Soit **66 entrées** dans `tools/etalons.json` (2026-11-04) : 11 auto-tests et **55 étalons machine**, dont
le `_comment` du fichier rappelle la couverture réelle.
L'auto-test `glue_selftest_attr` (A16b, 2026-08-28) : le MÊME auto-test Glue
rejoué avec le verrou `NEOST_LINELEN_ATTR=0` (grille fixe, l'A/B depuis que V3 est le défaut, 2026-09-01). Un chemin que
personne n'exécute pourrit — celui-là segfautait depuis des semaines sans qu'aucun palier
ne puisse le voir. Un champ `env` du manifeste sert à ça : rejouer un auto-test sous un
verrou d'émulation, pour ~0,1 s.

### Auto-tests logique pure (P0 — ms, sans boot ni oracle)

```sh
./build/neost-selftest                                        # logique PURE : chemins hôte, neost.cfg
./build/neost-headless roms/etos256us.img --glue-selftest      # machine Glue (bordures)
./build/neost-headless roms/etos256us.img --spec512-selftest   # re-rendu Spectrum 512 (borderless + bordé)
./build/neost-headless roms/etos256us.img --bus-selftest       # whitelist bus error (par octet)
./build/neost-headless roms/etos256us.img --mfp-selftest       # GPIP forcé / fronts AER-DDR / Timer B
./build/neost-headless roms/etos256us.img --msa-selftest       # ré-encodage .msa (aller-retour)
./build/neost-headless roms/etos256us.img --enec-selftest      # NE2000/EtherNEC (bouclage)
./build/neost-headless roms/etos256us.img --usatan-selftest    # UltraSatan (fil ACSI : INQUIRY, paquets 'US', RTC)
./build/neost-headless roms/etos256us.img --netusbee-selftest  # NetUSBee (ISP1160 + NE2000 en coexistence)
python3 tools/run_cyclebench.py [--update]                    # golden du modèle de cycle 68000
```

`--spec512-selftest` construit une RAM vidéo synthétique (tous pixels = index 1), injecte des
écritures palette datées et vérifie **octet-exact** la couleur de chaque pixel contre le modèle
`f(kSpec512AlignCyc, géométrie)`. Toute dérive d'alignement palette↔pixel (la cause du « scramble
spec512 ») décale les frontières → exit 1. La constante elle-même est ÉPINGLÉE par la première
vérification du test (`chk("kSpec512AlignCyc", …, -25)`) : la changer suffit à faire tomber le
test — c'est le contrôle négatif. (L'ancien `NEOST_ALIGN_OFF` n'existe plus : le poser ne fait
plus rien, le test reste vert.) Intégré à la suite via `run_etalons.py` (type `spec512_selftest`).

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
à `$FA0004` au reset, pré-TOS, sans disque) qui teste :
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

- **`usatan_netusbee`** (2026-08-21) — carte SD `disks/etalons/usatan_sd.img` (générée par
  `tools/make_usatan_hd.py` : 16 Mo, partition GEM FAT16 portant `AUTO\USTEST.PRG`), EmuTOS
  192 Ko, `--ultrasatan --sd1 … --netusbee`. EmuTOS amorce sur la carte, monte C: et lance le
  PRG (`tools/make_usatan_test.py`, relogeable, `Super()`), qui parle à l'UltraSatan **comme
  `US_CONF.TOS`** (séquence LongRW, attente IRQ GPIP5) et au NetUSBee **comme le pilote FreeMiNT**
  (lectures MOT, primitives raw). ⚠ Règles EmuTOS apprises ici : disque dur présent ⇒ disquette
  non amorcée ; secteur racine exécuté seulement sans partition reconnue ; FAT12/16 par le
  nombre de clusters (> 4084 ⇒ FAT16), d'où 16 Mo. Variante disquette (`A:\AUTO`, même PRG) :
  `tools/make_usatan_test.py OUT.st`, à utiliser SANS carte SD.
  **Contrôle négatif Hatari** (vérifié 2026-08-21) : la même carte sous l'oracle —
  `hatari --machine st --tos roms/etos192us.img --acsi disks/etalons/usatan_sd.img --rs232-in
  /dev/null --rs232-out OUT --run-vbls 900` — monte C: et lance le PRG (`uscdrv PASS`) mais rend
  **FAIL** sur les six verdicts matériels : Hatari n'a ni UltraSatan ni NetUSBee. Le test
  discrimine donc bien l'émulation des cartes, il ne passe pas « par construction ».

### Orchestration par paliers + hook pre-push

```sh
python3 tools/run_all.py --tier fast      # P0 (logique pure + tous les *_selftest) + P1 (verdicts série)
                                          # + cycle-bench + round-trip save-state + disquette
                                          # livrée + boot GUI + 4 étalons pixel rapides
                                          # — ~12 s (mesuré 2026-08-27)
python3 tools/run_all.py --tier full      # fast + P2 (étalons pixel + --verify-refs)
python3 tools/run_all.py --install-hook    # hook git pre-push (opt-in) → lance --tier fast
python3 tools/run_all.py --uninstall-hook
```

### Étalons qui BOOTENT un disque : `oracle_scan` (2026-08-19)

Hatari sème son RNG sur `time(NULL)` et s'en sert pour la position angulaire initiale de
la disquette : **la numérotation des trames de son AVI change d'un run à l'autre**. Un
`frame:` figé ne peut donc pas servir de référence oracle pour un étalon qui boote un
disque. Les entrées concernées (32 au 2026-10-20) portent `oracle_scan: N` : `--oracle` extrait la fenêtre
`[frame−N, frame+N]` et retient la trame **identique** à la capture NeoST (jamais la moins
pire ; aucune correspondance ⇒ échec bruyant = vraie divergence). Détail et mesures →
`docs/HATARI_AUTOMATION.md`.

### Provenance des références & diff par ligne (P2)

Chaque étalon pixel déclare son échelon `ref_kind` dans `etalons.json`, parmi les six de
[`REFERENCE_LADDER.md`](REFERENCE_LADDER.md) ; une valeur absente ou inconnue est refusée.
- **`hatari`** → comparé à la capture de l'**Hatari épinglé** `tests/reference/<id>.png`
  (jamais une self-capture). Vert = « d'accord avec Hatari », pas « fidèle ».
- **`snapshot`** → comparé à la self-capture NeoST `<id>.ppm` (non-régression ; repli `.png`).

```sh
python3 tools/run_etalons.py --verify-refs      # contrôle la provenance (oracle = .png ≥832px)
python3 tools/compare_screenshot.py A.ppm B.png --crop active --report   # diff PAR SCANLINE
python3 tools/compare_screenshot.py A.ppm B.png --crop buffer --tolerate 0,274,416,2   # zone tolérée
```

Un écart connu et accepté se déclare par sa **zone** (`"tolerated_zones": [[x, y, w, h], …]`
dans `etalons.json`, coordonnées de la zone comparée), pas par un nombre : `max_diff_px`
laissait passer n'importe quel autre jeu de pixels faux de même effectif. Hors zone, le
seuil reste `max_diff_px` (0 pour `blitter_timer` et `rtl_low_pal`).

`--report` affiche le 1ᵉʳ pixel divergent (x/y) et les pires scanlines — un décalage vertical spec512
apparaît en bande contiguë, un décalage horizontal en petit compte réparti sur beaucoup de lignes.
`run_etalons.py` passe `--report` automatiquement (diagnostic en cas d'échec).

### Pont config GUI↔headless (P3)

Les bugs « seulement en GUI » viennent d'une config ≠ headless. `--from-cfg neost.cfg` rejoue la config
EXACTE du GUI (machine/TOS/mem/cpu/disque/cart/mono/fastfdc/fpu/gemdos/acsi) ; les chemins `./../` du
GUI sont résolus vers la racine. Les options CLI placées **après** surchargent :

```sh
# Reproduire headless ce que le GUI a lancé, capturer, diff Hatari
./build/neost-headless --from-cfg neost.cfg --frames 1651 --screenshot s.ppm
python3 tools/compare_screenshot.py s.ppm tests/reference/<oracle>.png --crop active --report
```

---

## 4 ter. Passe sur de vrais titres (`tools/compare_titles.py`)

Compare NeoST à l'Hatari épinglé sur une liste de disques, à plusieurs trames. Pour chaque trame NeoST, l'outil cherche
l'image Hatari la plus proche dans une fenêtre, car Hatari tire la position angulaire de la disquette au hasard. Il
produit `summary.json` et une planche à regarder. Il capture par le débogueur d'Hatari : son AVI s'arrête au premier
changement de résolution. C'est un outil de repérage, qui ne prouve aucune fidélité. Un écart d'une unité sur les
lignes en moyenne résolution est un arrondi de la moyenne des deux pixels. Il exige Pillow et ffmpeg.

```sh
python3 tools/compare_titles.py /tmp/passe disks/st/demos/*.msa --machine ste --rom roms/tos162uk.img \\
        --frames 1500,3000,4500,6000 --window 30
```

## 5. Suites de test automatisées

- **Banc Moira↔fx68k** (`tools/run_fx68k_bench.py`, palier `full`, SKIP sans Verilator) : le
  cœur 68000 nu contre le RTL cycle-exact, accès bus par accès bus, prise d'IPL et STOP sur
  huit phases. Verdicts posés dans `tests/reference/fx68k_bench.json`. → `docs/FX68K_BENCH.md`.

Micro-tests formalisés par la communauté (Hatari, Steem), à exécuter au headless plutôt
que jeu par jeu.

| Suite | Cible de validation | Réf. |
|-------|---------------------|------|
| **Hatari Test Suite** | Micro-tests 68000 (instructions/exceptions non documentées) + Shifter | dépôt Hatari (`tests/`) |
| **WSDETECT** (Troed / Sync) | Wakestate GLUE/CPU par une ligne dont la longueur change selon l'état (ST WS1-WS4, STE) ; seul programme de test publié par Troed (un « ST-STE Hardware Test » cité ici auparavant reste introuvable, recherche du 2026-11-10) | `tools/run_wsdetect.py` |
| **Anatool / Discovery Cartridge** | Lignes de statut WD1772 lors du formatage / lecture de pistes corrompues | utilitaire bas niveau |

## Reprise FDC du 2026-11-04

Switchblade utilise désormais la graine NeoST 8, ancien blocage : titre à 0 pixel
d’écart avec Hatari, médias originaux ; balayage 1–64 également vert au titre.
Les 16 autres rejeux passent sans patch TOS. Lemmings passe après alignement
mesuré par traces : menu `$4370` à 2615/3159, captures Hatari décalées de +545
(chargement + convention de trame). Seuil 0,5 % et fenêtre ±30 inchangés ;
le rejeu couvre seulement le menu animé. Une partie à la souris reste à tester.
Le halt TOS 2.06 à graine 4 reste ouvert, reproduit sur `diskA.st`.


## Vroom : périmètre des parcours STE (2026-11-05)

Seule l'image `[cr Elite]` reste requise dans la ludothèque.
`vroom_elite_ste` couvre uniquement
la sortie d'intro ; `vroom_elite_ste_race` ajoute le menu, la grille, l'accélération
et le braquage sous TOS 1.62, avec contrôle snapshot des scènes inspectées.
`vroom_elite_tos206_ste_race` couvre ces mêmes étapes sous TOS 2.06 UK,
avec des entrées souris/joystick décalées de 2224 trames ; ses quatre
captures passent face à Hatari à 0,02–0,18 % (seuil 0,5 %).
Les deux parcours natifs Elite de `tests/replays/vroom_laps.json`
franchissent un tour complet (« Lap 1 »), puis continuent à rouler.
Rejoués depuis le reset sur **15 401 trames sous 1.62** et **18 001 sous
2.06**, ils retrouvent exactement leurs captures inspectées,
sans halt ni modification des médias :

```sh
python3 tools/run_game_replay.py --manifest tests/replays/vroom_laps.json
```

Ce sont des gardes **snapshot**, comptées séparément des comparaisons Hatari.
Elles ne ferment pas les défauts ci-dessous.

Elite sous 2.06 : la trame d'intro 8500 rayée se rétablit dès 8501,
sans nouvelle entrée. Hatari reproduit aussi cette séquence : 20 occurrences
sur 1 000 trames sans entrée hôte, dont 8054 (capture à VBL 8055).
La sonde `tools/probe_vroom_intro_glue.py` retrouve les mêmes 230/184 octets
avec GSTMCU et NeoST ; la datation sur matériel reste à mesurer.
Le Game Over à zéro point affiche deux bombes
dans les deux émulateurs : les données de scores de ce média sont invalides.
Le premier témoin Hatari marquait 60 points, ce qui masquait le défaut.
Les quatre diagnostics de
`tests/replays/vroom_elite_tos206_diagnostics.json` se sélectionnent par
`--manifest` et `--only` : ils reproduisent ces états, sans valider la
compatibilité. Mécanisme des bordures et recettes dans CASE_STUDIES.md.

L'image sans suffixe a été retirée le 2026-11-05 à la demande du mainteneur.
Ses six scénarios sont archivés dans `tests/replays/archive/vroom_retired.json`.
Sous TOS 2.06, `vroom_tos206_ste_race` conduisait cette image mais reste
un diagnostic rouge (écart final de 12,35 %). `vroom_tos206_audio_stop` garde
un autre échec : sortie du titre à 6040, relance du timer audio, bombes puis
halt NeoST. La réussite d'un autre moment d'appui ne ferme pas ce défaut.
Les archives se rejouent seulement avec `--manifest tests/replays/archive/vroom_retired.json`
et `--only`, après restauration explicite du média privé correspondant.
Recettes et preuves : [CASE_STUDIES.md](CASE_STUDIES.md#vroom-ste--vérifier-la-conduite-et-larrêt-audio-2026-11-05).

Le parcours `shforstv_ste` complète le parcours STF : TOS 1.62 UK, 2 Mo, Espace à 2020, défilement à 2400. Il garde le réveil STOP/HBL corrigé ; snapshot de non-régression, sans verdict matériel.
