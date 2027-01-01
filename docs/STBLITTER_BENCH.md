# Banc du blitter — NeoST contre `stBlitter.sv` et fx68k

(c) 2026 VERHILLE Arnaud. **Ce que le blitter de NeoST fait de différent d'un RTL, accès par accès.**
Posé le 2026-11-04. Instrument : `tools/run_stblitter_bench.py`.

- Échelon : `rtl`, grade **D** ([`REFERENCE_LADDER.md`](REFERENCE_LADDER.md)). Un accord dit « d'accord
  avec un modèle du circuit », pas « fidèle au silicium ». Un relevé sur machine n'est cité que pour les 63 ou 64
  accès d'une tranche ([TODO § 3.3](../TODO.md#33-blitter), « Tranche du blitter après une fin de tranche du
  processeur ») ; la largeur de 2 cycles de la fenêtre reste sans mesure.
- Limites du banc : [Ce que le banc du blitter ne couvre pas](#ce-que-le-banc-du-blitter-ne-couvre-pas).
- Historique du correctif du 2026-11-04 (colonnes « Avant » des cinq défauts et des tranches, chiffres de l'écart avec Hatari) :
  [CHANGELOG 0.6](archive/CHANGELOG_0.6.md#banc-du-blitter-contre-stblittersv-et-la-netlist-st-4082-2026-11-04).

## Pourquoi un banc du blitter

`stBlitter.sv` (Jorge Cwik) est un bloc « fort » de l'échelon `rtl`, resté sans banc. Le blitter de
NeoST est un port d'Hatari : tout désaccord est donc une question qu'aucun des étalons `hatari` ne pouvait poser.
L'arbitrage dépend du 68000 d'en face : le banc câble les deux RTL du même auteur, comme MiSTery,
et les confronte au code réel de NeoST (`Cpu68k`, `Bus`, `Blitter`, `Scheduler`).

## Pièces et commandes du banc du blitter

| Pièce | Rôle |
|---|---|
| `tools/make_blitter_programs.py` | Assemble les programmes : registres, départ, attente de BUSY, relecture. Source et destination pseudo-aléatoires. |
| `tools/stblitter_bench_top.sv` | fx68k + stBlitter sur un même bus, mux de `atarist_sdram.sv` @ `a00deb5b`. |
| `tools/stblitter_bench.cpp` | Pilote Verilator. RAM plate, ou créneaux de 4 cycles avec `--slot`. |
| `tools/blitter_bare_bench.cpp` (cible `neost-blitter-bare`) | Le même programme sur le code de NeoST, sans `Machine`. |
| `tools/run_stblitter_bench.py` | Compare, et garde les verdicts dans `tests/reference/stblitter_bench.json`. Palier `full` ; SKIP (77) sans Verilator ou sans les RTL. |

**Ce qui est comparé** : chaque accès du blitter (sens, adresse, donnée, date), et les écritures du CPU
dans une fenêtre témoin en `$3000`. Une écriture juste avant le départ date la prise de bus ; la
relecture des registres passe par cette fenêtre. Les lectures et préfetchs du CPU ne sont pas tracés côté NeoST.
Les dates comparées sont les intervalles entre accès consécutifs de cette liste.

```sh
cmake --build build --target neost-blitter-bare
python3 tools/run_stblitter_bench.py                 # verdicts contre la référence
python3 tools/run_stblitter_bench.py --flat          # sans créneaux, pour lire un écart
python3 tools/run_stblitter_bench.py --only gap2_exg --verbose
```

## Verdicts du banc et règles retenues

**78 programmes sur 78 concordent** avec les créneaux, accès, données et dates. Ils couvrent les 16 opérations
logiques, les 4 HOP, FXSR, NFSR, SMUDGE, lignes de 1 et 2 mots, incréments négatifs ou impairs, masques qui forcent
la lecture, pause et reprise, et le mode HOG, au cycle près.

**Cinq règles** retenues le 2026-11-04, par la règle 2 de [`REFERENCE_LADDER.md`](REFERENCE_LADDER.md) : la netlist
d'abord, puis le RTL d'un bloc « fort », à titre provisoire. La netlist est ST-4082 « BLT CELL »,
15 sept. 1988 (`4082.pdf`, sha256 `bfb30f91…`), révision du ST non repérée.

| Sujet | RTL, et NeoST | Source |
|---|---|---|
| SMUDGE en HOP 0 | Source lue, résultat inchangé | [B] feuille 1, HOP<1> OU SMUDGE |
| Adresse source relue en plein mot | Avance avec la lecture | [D] `stBlitter.sv:505` et `:616` (module `bltCounters`, l. 516) @ `a00deb5b` : `updSrc` aux états de lecture de la source, `srcAddr` avance alors |
| Fenêtre qui coûte un accès à la tranche | 2 cycles : seul l'accès qui suit sans cycle interne compte | [D] fx68k + `stBlitter.sv` ; [B] feuille 1 pour le compteur, § 5.2.2 pour le mécanisme |
| Accès CPU retenu par la prise de bus | Compté : tout front d'AS compte | [B] feuille 1, compteur cadencé par AS, remis à zéro par BUSY |
| Crédit de cycles recouverts | Ne couvre que des cycles internes | [D] banc `gap2_exg` (`tools/make_blitter_programs.py:253`) contre fx68k @ `0602ee46` et `stBlitter.sv` @ `a00deb5b` ; verdict `same` dans `tests/reference/stblitter_bench.json` |

**NFSR et lecture de la destination (2026-12-27).** [B] Le manuel du BLiTTER (Atari, 17 juin 1987, § 3, p. PDF 9, impr. 7 ;
`Atari_BLiTTER_Manual_1987-06-17.pdf`, sha256 `0658761c…`) annonce,
avec NFSR, un read-modify-write au dernier mot quel que soit ENDMASK. [B] ST-4082 ne le montre pas : feuille 4, la
demande de lecture /FDR (P4022) ne vient que des verrous « masque différent de $FFFF » (P4009, P4018, P4024) ;
feuille 1, NFSR ne supprime que la lecture de la source (P1060, P1008) ; feuille 2, il commande le décalage du
tampon (P2021). NeoST et `stBlitter.sv` suivent le schéma, et le programme `nfsr` du banc garde ce cas. Réserve :
une révision antérieure de la puce, que le manuel décrirait, n'est pas exclue.

Tranche après tranche, à +k cycles entre deux accès du CPU :

| Accès CPU suivant | Tranche |
|---|---|
| +0 (NOP) | 63 accès |
| +2 (EXG) | 64 accès |
| +4 et au-delà (ADDQ.L, LSL) | 64 accès |

[B] M68000UM Rev 8 § 5.2.2 p. 5-15 donne le mécanisme sans le chiffrer : BG est retardé seulement si le
processeur a déjà décidé son prochain cycle. Hatari (`blitter.c:69-79 @ f0736b24`) annonce 4 cycles
et précise « my guess ». Un relevé sur machine est cité pour les 63 ou 64 accès, **aucun ne tranche la largeur de la
fenêtre** : sources et test à faire dans l'item « Tranche du blitter après une fin de tranche du processeur » du
[TODO § 3.3](../TODO.md#33-blitter).

Écart avec Hatari qui en résulte, accepté (`blitter_timer`, `blitter_shared_large`, `blitter_shared_ram`) :
[Blitter — écarts voulus](HATARI_DIVERGENCES.md#blitter--écarts-voulus-ne-pas-réaligner).

## Ce que le banc du blitter ne couvre pas

Ce qui reste à faire est au [TODO § 3.3](../TODO.md#33-blitter).

- **Mega STE à 16 MHz et son cache** : NeoST y garde la fenêtre de 4 cycles d'Hatari, seul témoin. La porte
  d'échange y rejoue, NeoST contre NeoST, le blitter, le DMA disquette et le blit sur ses propres
  registres ([`CPU_SWAP_GATE.md`](CPU_SWAP_GATE.md)) ; aucun verdict extérieur.
- **Disputes de bus** : son DMA, disquette, et l'attente du blitter pendant ces accès.
- **Le blitter qui s'écrit lui-même** ou qui lit ses registres, les zones fautives (bus errors) et les interruptions.
- **La mémoire** est une RAM à créneaux de 4 cycles.
- **Le mode `--flat`** reste à 1 ou 2 cycles d'écart dans l'arbitrage : le CPU y est en phase impaire, ce
  qui n'arrive pas sur un ST, dont la RAM aligne les accès. Écart non poursuivi.
