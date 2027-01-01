# NeoST — règles et routage

Émulateur Atari ST, Mega ST, STE, Mega STE, TT030 et Falcon030, en C++17. Le `Bus` **est** le plan mémoire : il distribue
chaque accès aux puces. `neost_core` ignore les frontends (bureau, headless, web, libretro, Android). Processeur : Moira.
Bureau : GLFW, OpenGL et Dear ImGui.

**Mode d’emploi** : lire les règles, trouver sa ligne dans « Router », ouvrir **ce** document (gros : viser la section par
`grep -n '^#'`), puis lancer **ce** banc.

**Correction de l’émulation ou révision d’un grade** — commencer par
[les mesures et les cinq catalogues locaux](docs/HARDWARE_SOURCES.md#retrouver-une-preuve).
Les originaux sous `extern/datasheets/` sont hors Git. Pour les chercher, utiliser `rg --no-ignore` dans ce dossier.

## Règles

1. **Le silicium juge.** Un vrai Atari prime sur Hatari, Steem, MAME et le RTL. Deux émulateurs d’accord ne prouvent que
   leur accord.
2. **On corrige NeoST, jamais une démo ni un jeu.** Pas de cas particulier par titre : celui d’un autre émulateur signale un
   phénomène matériel à trouver. Un logiciel réel qui marche sur le fer l’emporte sur un modèle.
3. **Toute affirmation matérielle porte son grade et sa source** (§ Grades). Une incertitude reste écrite, avec ce qui la
   lèverait.
4. **Rien de privé ne sort.** ROM Atari et Roland, ROM du clavier et jeux commerciaux restent locaux : ni Git, ni paquet, ni
   page web. Les jeux viennent de l’utilisateur, jamais d’un téléchargement.
5. **Langues.** Français : commentaires, documentation, commits. Anglais : interface, journaux, `README.md`, notes de
   version.
6. **Monter une copie.** L’émulateur écrit dans l’image montée : jamais un original de `disks/` ou `hd/` dans un essai.
7. **Git.** Indexer par chemins : l’arbre contient souvent des fichiers de l’utilisateur. Commit, fusion et push sur demande,
   sauf pour suivre Moira amont une fois ses vérifications vertes.

## Router

### Je corrige ou j’étudie l’émulation

Avant d’instrumenter : le cas est-il déjà tranché ([études de cas](docs/CASE_STUDIES.md)), l’écart déjà connu
([Hatari](docs/HATARI_DIVERGENCES.md), [Steem](docs/STEEM_DIVERGENCES.md), [MAME](docs/MAME_DIVERGENCES.md)) ou ouvert
([TODO](TODO.md)) ?

| Sujet | Code | Document | Banc (`tools/` ou étape de `run_all`) |
| --- | --- | --- | --- |
| Bordures, synchro, lignes truquées | `core/VideoGlue`, `VideoCounter` | [précision cycle](docs/CYCLE_ACCURACY.md), [GLUE](docs/GLUE_SWEEP.md) | `run_glue_sweep`, `run_wsdetect`, `run_ossc_overscan` |
| Pixels, palette, Spectrum 512 | `core/Shifter*` | [CPU et GSTMCU](docs/STCPU_BENCH.md) | `run_spec512_truth`, `run_stcpu_raster`, `run_etalons` |
| Cycles et IRQ du 68000 | `core/Cpu68k`, `extern/moira` | [fx68k](docs/FX68K_BENCH.md), [porte du cœur](docs/CPU_SWAP_GATE.md) | `run_fx68k_bench`, `run_cyclebench`, `cpu_swap_gate` |
| Plan mémoire, bus errors, DMA | `core/Bus`, `MmuGlue.hpp` | [DEV § Le Bus](DEV.md#le-bus), [MAME](docs/MAME_DIVERGENCES.md) | `run_hatari_suite`, `run_gstmcu_bench` |
| Blitter | `core/Blitter` | [blitter](docs/STBLITTER_BENCH.md) | `run_stblitter_bench`, `run_cyprian_blitter`, `run_blittime` |
| Timers, IACK | `io/Mfp` | [MFP et IACK](docs/MFP_IACK_MEASUREMENT.md) | `run_timing_oracle` |
| Son YM, DMA, Microwire | `core/YM2149`, `DmaSound`, `AudioMix` | [IMPLEMENTED](docs/IMPLEMENTED.md) | `compare_sound`, `run_hwtst_loop` |
| Clavier, souris, vrai 6301 | `io/Ikbd*`, `io/Hd6301` | [LLE ou HLE](docs/LLE_HLE.md) | `neost-selftest`, `run_game_replay` |
| Disquette, protections | `io/Fdc`, `StxImage`, `IpfImage` | [IMPLEMENTED](docs/IMPLEMENTED.md) | étapes `stx-test`, `fuzz-disk` |
| Disques durs, GEMDOS, CD | `io/GemdosHd`, `Acsi`, `Ncr5380`, `CdRom` | [DEV § GEMDOS](DEV.md#disque-dur-gemdos-gemdoshd) | `run_gemdos_ab`, `run_cdrom`, `run_fat32` |
| Mega STE : 16 MHz, cache | `core/Cpu68k`, `Blitter` | [Mega STE](docs/HATARI_MEGASTE_AUDIT.md) | `run_megaste_*` |
| TT030 | `io/Tt*`, `Scc`, `Scu.hpp` | [TT030](docs/TT_BRINGUP.md), [héritages du ST](docs/HYPOTHESES_ST.md) | `run_tt_*` |
| Falcon030 : VIDEL, DSP, crossbar | `core/Videl`, `Crossbar`, `io/Dsp56001*` | [Falcon030](docs/FALCON_BRINGUP.md), [héritages du ST](docs/HYPOTHESES_ST.md) | `run_falcon_*` |
| Falcon030 de série, VIDEL, COMBEL, rafraîchissement, DMA et blitter | `core/Cpu68k`, `Videl`, `Blitter` | [Mesures Saleae et Exxos](docs/BUS_FALCON_MESURES.md), [tracé du VIDEL](docs/ATARI_FORUM_MESURES.md#videl-et-jeux-de-registres) | [Recompter les fronts](docs/BUS_FALCON_MESURES.md#refaire-les-comptages), `run_bus030_bench`, `run_nembench` |
| Future CT60/CT63, 68060, ABE-60 et SDR-60 | [TODO](TODO.md) § 10 | [Schémas, chronogrammes et révisions](docs/CT60_SOURCES.md) | [Tests à préparer](docs/CT60_SOURCES.md#tests-du-68060-et-du-système) |
| Linux/m68k, MMU, FPU | `core/Cpu68k`, `io/Fpu` | [linux/](linux/README.md) | `run_linux`, `run_fpu_oracles` |
| Réseau, USB, MIDI, clés, imprimante | `io/Ne2000`, `Isp1160`, `src/net`, `audio/Midi*` | [extensions](docs/EXTENSIONS.md), [NetUSBee](docs/NETUSBEE.md) | `run_nat_sting`, `run_midi_sequencer`, `run_printer` |
| « Ce titre plante ou s’affiche mal » | selon le diagnostic | [logiciels étalons](docs/TEST_SOFTWARE.md), [rustines](docs/RUSTINES.md) | `compare_titles`, `run_game_replay --only ID` |

### Je travaille autour de l’émulation

| Sujet | Code | Document | Banc |
| --- | --- | --- | --- |
| Interface du bureau | `src/gui` (fenêtre : l’inscrire dans `Panels.cpp`) | [DEV § Architecture](DEV.md#architecture) | `run_gui_windows`, `run_heatmap_gestures` |
| Borne | `gui/KioskMenu` | [borne](docs/KIOSK.md) | à la main |
| Headless, traces, serveur | `src/headless` | [DEV § Débogage headless](DEV.md#débogage-headless-loutil-n1), [serveur](docs/SERVER.md) | `check_headless_options`, `run_server_equiv` |
| libretro | `src/libretro` | [libretro](docs/LIBRETRO.md) | `run_libretro` |
| Web, Android | `src/web`, `src/android` | [DEV § Builds](DEV.md#builds-spécialisés), [Android](packaging/android/README.md) | CI |
| Vitesse, PGO | | [performances](docs/PERFORMANCE.md) | `run_perfbench`, `run_coremark` |
| Publier une version | `CMakeLists.txt`, `packaging/` | [release](docs/RELEASE.md) | CI verte de `main` **avant** le tag |

### Je cherche une preuve ou un morceau de code

- **Relevés sur machine** — [Atari-Forum](docs/ATARI_FORUM_MESURES.md) pour le 68000, le Mega STE, le YM et le Falcon.
  [Bus et diagnostics Atari](docs/SILICIUM_MESURES.md) pour GLUE, DMA/ACSI, GAL et DSP.
- **Code** : `graphify query "…"`, `graphify explain` ou `graphify path`, puis lire la source. La carte oriente, elle ne prouve
  rien. Vue d’ensemble : [index du wiki](graphify-out/wiki/index.md). [Commandes](docs/GRAPHIFY.md)
- **Fiche, schéma, RTL** : `tools/setup_silicon_refs.sh` (dans `extern/`). **Mesures publiées** :
  [sources du fer](docs/HARDWARE_SOURCES.md). **Vidéos de vrais Atari** : `data/dhs_videodb_atari.tsv`.
- **Hatari** : [correspondance des fichiers](docs/HATARI_MAPPING.md), [l’automatiser](docs/HATARI_AUTOMATION.md).
- **« NeoST gère-t-il X ? »** : [IMPLEMENTED](docs/IMPLEMENTED.md). **Histoire du cœur** :
  [migration](docs/MIGRATION_MOIRA_070.md), [WinUAE](docs/MOIRA_WINUAE_CONVERGENCE.md). **Machines hôtes déjà essayées** :
  [registre](docs/HW_VALIDATION.md).

## Grades

Pour repérer les commentaires à relire, lancer `python3 tools/grade_census.py --details` et consulter
[le recensement](docs/REFERENCE_LADDER.md#recensement-des-grades) et [le TODO](TODO.md) §§ 3, 5 et 10.
Lire la pièce d’origine avant de relever un grade. Séparer la grandeur mesurée de l’explication qui reste à tester.

| Grade | Source | Citer |
| --- | --- | --- |
| **A** | Mesure sur machine réelle | qui, quelle machine, où |
| **B** | Fiche de puce, schéma, document Atari | titre, édition, page ou §, empreinte d’`extern/datasheets` |
| **C** | ROM désassemblée : le contrat attendu par le logiciel | version et adresse |
| **D** | Émulateur ou RTL | `fichier:ligne` **vérifié** @ révision |
| **E** | Affirmation sans source | à remplacer |
| **F** | Hypothèse ou approximation | ce qui la trancherait |

```cpp
// [B] MC68901 datasheet (Motorola) § 3.4 — le timer recharge sur le front.
// [F] Phase incertaine — à trancher par une capture de ce signal sur un vrai ST.
```

Entre deux sources D, le RTL épinglé (fx68k, MiSTery) passe avant Hatari pour un signal tiré d’un schéma. Le verdict d’un
**test** se lit sur une autre échelle, `ref_kind` : `hatari` = d’accord avec Hatari, `snapshot` = n’a pas bougé.
[Échelle des références](docs/REFERENCE_LADDER.md)

## Commandes

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j3
./build/neost <rom> <disquette>                        # sans argument : neost.cfg, sinon EmuTOS UK
./build/neost-selftest                                 # logique pure, secondes
python3 tools/run_all.py --tier fast                   # environ 12 min : avant de pousser
python3 tools/run_all.py --tier full                   # environ 45 min : avant de conclure sur le rendu
python3 tools/run_all.py --tier full --step stcpu-raster   # une étape, avec ses prérequis

./build/neost-headless <rom> --disk <copie> --frames N --screenshot s.ppm
./build/neost-headless <rom> --frames N --trace t.txt --regs --irq       # --irq : indispensable pour une IRQ
./build/neost-headless --from-cfg neost.cfg --shot-every N PRÉFIXE       # reproduire ce que montre le bureau
```

Après un changement de timing : parcours de jeu, et `--arch-hash-every` avant et après. Cartouche de diagnostic : `--cart` et
`--keys`, rapport sur le port série, `--loopback` après les touches. Script de souris : `L/R/U/D` déplace, `l/r/u/d` glisse,
`1/2` clique.

## Si je touche à…

| Changement | À faire aussi |
| --- | --- |
| Code C++ ou Python | `graphify update . && graphify export wiki` depuis un worktree propre, dans un commit séparé |
| Champ d’un état sauvegardé | monter `kStateVersion` et lire le champ sous condition de `version` ; relire un état de la version publiée |
| Variable `NEOST_*` lue par le cœur | la classer dans `tools/env_locks.json` |
| Étape du palier rapide | l’inscrire dans `tools/fast_guards.json` |
| Composant tiers | `README.md` et `packaging/licenses/THIRD-PARTY.txt` |
| `extern/moira` | [NEOST_VENDOR.md](extern/moira/NEOST_VENDOR.md) et [porte du cœur](docs/CPU_SWAP_GATE.md) |
| Niveau d’émulation d’une partie | `core/EmulationLevels.cpp` et [LLE ou HLE](docs/LLE_HLE.md) |
| Bibliothèque Windows liée | la liste admise de `packaging/windows/build_mingw.sh` |
| Version de `project()` | le cache : `NEOST_VERSION_STR` forcée y reste prioritaire |

## Pièges

- **68000 gros-boutiste** : assembler les mots octet par octet. Un accès word ou long ne faute que si **tous** ses octets
  fautent.
- **GPIP** : moniteur (bit 7), FDC (bit 5) et ACIA (bit 4) sont des entrées, qu’une écriture du CPU n’écrase pas. Bit 7 à 1 =
  couleur, à 0 = monochrome, haute résolution.
- **Mega STE, cartouche de diagnostic** : VME et FPU « not found » est le bon verdict.
- **zsh** : `$var` n’est pas découpée en mots, utiliser un tableau ; un motif sans correspondance annule la commande.
  macOS n’a pas `timeout`.
- Les autres, par modèle : [DEV § Pièges matériels](DEV.md#pièges-matériels-vérifiés-en-debug).

## Disquettes & ROM

- **EmuTOS par défaut** : 192 Ko pour ST et Mega ST, 256 Ko pour STE et Mega STE, 512 Ko pour TT et Falcon. Un TOS ≤ 1.04 sur
  STE ou Mega STE fait tourner un ST (`adjustMachineForTos`).
- **50 ou 60 Hz vient de la ROM** (bit PAL) : `us` = 60 Hz, `uk` et `fr` = 50 Hz. Une démo européenne se déchire à 60 Hz, sur un vrai
  ST aussi. Lire la ligne `video: … @ NN Hz` du headless avant de chercher un défaut.
- `tools/fetch_disk.py` : domaine public, freeware et démos seulement. `tools/make_floppy.py` régénère `disks/diskA.st`.
  `tools/make_private_archives.py` range ROM et médias de test hors du dépôt.

## Où écrire

| Quoi | Où |
| --- | --- |
| Ce qui reste à faire, et seulement cela | [TODO.md](TODO.md) |
| Ce qui est fait, par puce | [docs/IMPLEMENTED.md](docs/IMPLEMENTED.md) |
| Ce qui a changé, daté | [CHANGELOG.md](CHANGELOG.md) |
| Architecture, commandes, pièges | [DEV.md](DEV.md) |
| Écart avec un autre émulateur | `docs/*_DIVERGENCES.md` |
| Modèle, mesure ou recette d’un sous-système | son document, qui cite l’item du TODO par son titre |
| Dossier clos | [docs/archive/](docs/archive/) |
