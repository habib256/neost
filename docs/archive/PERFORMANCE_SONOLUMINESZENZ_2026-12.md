# Sonolumineszenz dans le GUI d'un MacBook Air (2026-12-10) : signalement et passes sous charge (dossier clos)

Ce que couvre cette archive : le signalement de ralentissements rares de Sonolumineszenz 1.2 dans le GUI, les passes
chronométrées sous charge hôte du 2026-12-10, le profil `sample` du GUI et ce qui restait après l'allègement du rattrapage du DSP56001.
Texte d'origine de la ligne 348 et suivantes de [`docs/PERFORMANCE.md`](../PERFORMANCE.md) § 8, sorti de ce document lors du
nettoyage du 2027-01-01.
Le document vivant [`docs/PERFORMANCE.md` § 8](../PERFORMANCE.md#8-dsp56001--coût-hôte-du-rattrapage-et-de-linterpréteur-sonolumineszenz-2026-12-10)
y renvoie : la recette du banc, les gains acquis et les pistes éliminées y restent. Les passes de référence qui manquent sont
au [`TODO.md`](../../TODO.md), « TT030 et Falcon030 hors du bureau : essais réels ».

## Signalement du 2026-12-09

L'auteur a vu de rares ralentissements de Sonolumineszenz 1.2 (Avena) dans
le GUI, le 2026-12-09, sur le MacBook Air M1 8 Gio de développement (Falcon030 RGB,
EmuTOS 512 Kio, 4 Mio). Ce jour-là, plusieurs agents, builds et Hatari tournaient en même
temps (charge 8 à 11).

## Recette des passes headless et GUI

Démo : `disks/etalons/falcon/sono1_2.zip` (empreinte dans
`tools/run_falcon_demos.py`), décompressée dans un dossier temporaire.

```sh
# Émulation seule : une ligne de sonde par trame, vidée à chaque ligne (Observe.hpp),
# horodatée à l'arrivée par un lecteur de stdout (perf_counter_ns).
./build/neost-headless roms/etos512us.img --machine falcon --mem 4m --monitor rgb \
    --no-disk --gemdos DIR/SONO1_2 --gemdos-ro --auto 'C:\SL1_2.PRG' \
    --keys-at 2000 " " --key-hold 10 --frames 18000 --probe-every 1
# GUI : neost.cfg isolé par XDG_CONFIG_HOME (machine=falcon, mem=4m, falcon_monitor=rgb,
# gemdos=DIR/SONO1_2, rewind=0), chaque trou du son signalé en --verbose.
XDG_CONFIG_HOME=CFG /usr/bin/time -l ./build/neost --verbose --auto 'C:\SL1_2.PRG' \
    --scancode-at 2000 39 --run-frames 15000
```

## Mesures sous charge hôte (autre build en cours, charge 4,2 à 5,6)

Toutes les mesures ont été faites pendant un autre build en `make -j3` (charge 4,2 à 5,6) ; la
passe de référence sur un Mac au repos n'a pas été faite :

| Passe | Résultat |
|---|---|
| Headless, 18 000 trames, une trame sur 50 datée | ×2,57 du temps réel ; pire tranche de 50 trames ×1,84 (7 800-7 850) ; trames 11 000-15 000 vers ×1,9 |
| Headless, 18 000 trames, chaque trame datée | médiane 8,1 ms, p99 12,5 ms, p99,9 19,9 ms pour 20 ms de budget ; une rafale de 173 ms (12 996-13 021) absente de la première passe : l'hôte, pas la démo |
| GUI, 15 000 trames | aucun trou du son, 294,7 s murales, 48 % d'un cœur |

## Profil `sample` du GUI vers la trame 12 300

`sample` du GUI, 6 s vers la trame 12 300 : émulation 66 % du fil principal,
sommeil 24 %, présentation, événements et dessin environ 10 %. Dans l'émulation, près de
la moitié revient au DSP56001, rattrapé par deux voies : le 68030 qui lit le port hôte
(`btst #7,$ffffa201` → `Bus::rdDsp` → `Machine::syncDsp`) et la lecture DMA de la matrice
(`Crossbar::slotDmaPlay` → `Dsp56001::runUntil`).

## Lecture des mesures

La démo seule tient le temps réel avec une marge d'environ ×2 au pire passage,
build parallèle compris : les ralentissements demandent une charge hôte plus forte (non
reproduite). La piste d'optimisation est le coût du rattrapage du DSP. Reste : la passe de
référence au repos et une passe sous la charge du jour du signalement ([`TODO.md`](../../TODO.md), « TT030 et
Falcon030 hors du bureau : essais réels »).

## Ce qui restait après l'allègement du rattrapage (2026-12-10)

**Reste** : l'interpréteur lui-même (`dsp56k_execute_instruction`, `dsp_calc_ea`, `dsp_pm_*`,
`read_memory`, `dsp_write_reg`, environ les trois quarts du temps du DSP) ; la boucle de
`runUntil` (une dizaine de cycles par instruction, l'état relu après chaque appel opaque) ;
les dates des trois domaines de la matrice recalculées à chaque `Crossbar::runTo`, puis
dans `notifyNext`.
