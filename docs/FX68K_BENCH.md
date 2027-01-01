# Banc différentiel Moira ↔ fx68k — le 68000 nu contre le RTL

(c) 2026 VERHILLE Arnaud. **Ce que le cœur 68000 de NeoST fait de différent d'un RTL
cycle-exact, accès bus par accès bus.** Posé le 2026-11-03. Instrument : `tools/run_fx68k_bench.py`.

- Échelon : `rtl`, grade **D** des deux côtés ([`REFERENCE_LADDER.md`](REFERENCE_LADDER.md)). Un
  écart **localise** une question ; il ne dit pas qui a raison. Rien ici n'ajuste Moira.
- Ce que le banc ne voit pas : la carte mère. Créneaux RAM, états d'attente, E-clock, bus
  errors du GLUE sont hors du modèle (RAM plate, DTACK immédiat). C'est voulu : un écart
  ici est un écart **de cœur**, pas de Bus.
- Les questions ouvertes qui en sortent vivent dans [`../TODO.md`](../TODO.md) § 9.

## Ce que le banc apporte

Le 68000 porte tout le reste : chaque datation vidéo, MFP ou blitter de NeoST est posée sur
l'horloge de Moira. `run_timing_oracle.py` compare les programmes à Hatari (grade D).
`run_moira_runner.sh` rejoue les suites officielles, dont le corpus d'instructions
individuelles du 68000 enregistré sous MAME. fx68k (Jorge Cwik, épingle `0602ee46`)
est un RTL dérivé du microcode,
« cycle exact » selon son auteur, bloc **fort** de l'échelon `rtl`. Le simuler sous Verilator
donne, pour la première fois, la **position** de chaque cycle bus, la prise d'IPL et les
séquences d'exception, sur le même programme que Moira.

## Pièces du banc, datation et comparaison

| Pièce | Rôle |
|---|---|
| `tools/make_fx68k_programs.py` | Assemble les programmes (vecteurs en $0, code en $1000, données en $2000, pile sous $8000, sentinelle = écriture dans $F00000). Pas d'assembleur 68000 dans la chaîne : encodages à la main, [B] M68000UM § 8. |
| `tools/fx68k_bench.cpp` | Pilote Verilator de `fx68k.sv`. RAM plate 16 Mio, DTACK sans attente, interruptions vectorisées ($40+niveau sur D0-D7, broche relâchée à l'IACK). `--no-assert-case` : `fx68kAlu.sv:313 @ 0602ee46` est un `unique case` qui ne couvre pas l'état d'avant reset. |
| `tools/moira_bare_bench.cpp` (cible CMake `neost-moira-bare`) | Moira **tel que NeoST le compile** (MoiraConfig.h de `build/generated`), sur le même modèle mémoire, même format de trace. `--ipl-fetch` active le port de WinUAE `ipl_fetch_next` (ce que fait `NEOST_IPLFETCH=1`). |
| `tools/run_fx68k_bench.py` | Bâtit, exécute, compare, et garde les verdicts dans `tests/reference/fx68k_bench.json`. Palier `full` de `run_all.py` ; SKIP (77) sans Verilator ou sans `extern/fx68k` (`tools/setup_silicon_refs.sh`). |

**Datation.** Chaque accès est daté au **front descendant d'AS**, en cycles CPU.
[B] M68000UM Rev 8 § 5.1.1 p. 5-4 : AS tombe au front montant de S2, un cycle après S0. Côté
fx68k c'est observé sur la broche ; côté Moira c'est `clock − 1` au rappel `read16`/`write16`,
parce que Moira encadre chaque cycle bus de `willAccessBus` (S0), `SYNC(2)`, accès, `SYNC(2)`
(`MoiraDataflow_cpp.h`). Le second transfert d'un cycle lecture-modification-écriture (TAS,
AS reste bas) est daté à la retombée de DS moins un cycle : [B] § 5.1.2 p. 5-6, une écriture
pose DS à S4, un cycle après AS ; § 5.1.3 p. 5-9, le RMW le pose à S16. L'IACK est daté
`clock − 3` côté Moira : les quatre cycles qui précèdent la lecture du vecteur
(`SYNC(iackSyncBefore = 4)`) sont le cycle bus d'IACK. Son écart est rapporté à part
(`iack_skew`).

**Comparaison.** Les deux traces sont alignées sur leur premier accès (lecture du vecteur de
reset), puis comparées sur la **nature** de chaque accès (FC, sens, taille, adresse,
donnée) et sur l'**intervalle** avec l'accès précédent. Des intervalles plutôt que des dates
absolues : un écart ne masque pas les suivants, et le rapport compte. Deux mots d'un même
long écrits dans l'ordre inverse comptent comme un `swap` ; un accès présent d'un seul côté
est un `extra` et la comparaison se resynchronise dessus. La séquence de reset n'est datée
que dans `reset_nop`. Les programmes à IRQ sont balayés sur huit phases (`+k` = la broche
monte k cycles plus tard), et rejoués avec `--ipl-fetch`. **L'instant de la broche se compte
depuis le premier accès après le reset**, jamais depuis le début de la trace : les deux cœurs
diffèrent de 2 cycles dans le reset, et la broche tomberait à une autre phase du programme.
`--ipl-sweep` balaie cet instant et affiche la frontière prise par chaque cœur.

**Référence.** Sans `tests/reference/fx68k_bench.json`, un écart fait échouer. Avec lui,
c'est un **changement** de verdict qui fait échouer, dans les deux sens : un écart qui se
referme se juge puis se re-pose (`--write-refs`), comme un étalon.

```sh
cmake --build build --target neost-moira-bare
python3 tools/run_fx68k_bench.py                 # verdicts contre la référence
python3 tools/run_fx68k_bench.py --only stop_pending --verbose
paste -d'|' tests/out/fx68k_bench/stop_pending+0.fx.txt tests/out/fx68k_bench/stop_pending+0.moira.txt
```

## Accords et écarts du cœur nu : état courant

38 variantes sur 48 concordent cycle à cycle (`tests/reference/fx68k_bench.json`) ; 26 sur 35 à la pose du 2026-11-03,
34 sur 48 le 2026-11-10 avec les fautes, 37 au port de Moira officiel le 2026-11-28. Les 10 écarts : `exceptions`,
`irq_nop` aux phases +0, +2, +3, +4, +6 et +7, `stop_irq` aux phases +2 et +6, `double_fault_addr`
(§ *Fautes de groupe 0 : état courant*). Instructions ordinaires, trace, écritures longues sur tous les modes
(`rmw_long`), reset, STOP avec IRQ pendante et bus errors sont alignés.

**Corrigé dans Moira le 2026-11-03**, avec fx68k @ `0602ee46` et un autre témoin à chaque fois,
Hatari @ `f0736b24` (`cpuemu_13.c`, généré) ou le microcode (`extern/datasheets/m68k_microcode_all.txt`).
Tous de grade D ; le microcode et fx68k ne sont pas indépendants. Étalons pixel inchangés.

| Correction | Autre témoin |
|---|---|
| STOP dure 4 cycles : ils avaient disparu avec le préfetch retiré le 2026-10-22 | [B] M68000UM § 8.11 ; microcode `stop1`/`aaa01` ; Hatari `op_4e72_13_ff` |
| Mot bas écrit d'abord : `MOVEM.L -(An)`, ADD/SUB/ADDI/SUBI/ADDQ/SUBQ.L en mémoire | Hatari `op_48e0_13_ff`, `op_5090_13_ff`, `op_0690_13_ff` |
| Mot bas lu d'abord : ADDX/SUBX.L `-(Ay),-(Ax)` | Hatari `op_d188_13_ff` |
| DBcc expiré : premier préfetch à l'adresse de branchement | Microcode `dbcc2` ; Hatari `op_51c8_13_ff` |
| MOVEM.L mémoire→registres : lecture en plus après le dernier mot | Hatari `op_4cd8_13_ff` |
| JSR : préfetch de la cible avant l'empilement | Microcode `jsra1` ; Hatari `op_4e90_13_ff` |
| Trame des erreurs de bus et d'adresse : ordre d'écriture | Hatari `Exception_ce000` |
| Reset : 2 cycles entre les deux premiers préfetchs | Microcode `trap8`/`trap9`/`b` ; [B] M68000UM § 8.12 pour le total |

**Restent ouverts**, sur le cœur nu. Dans NeoST, la chaîne MFP→IPL ajoute ses propres délais, calés sur
Hatari : le banc ne dit pas à lui seul ce que NeoST fait sur une IRQ réelle.

| Écart | Détail |
|---|---|
| Date limite de la broche IPL (`diverge` au verdict : `irq_nop` et `stop_irq` ; `irq_mulu` s'accorde aux huit phases, son écart ne se voit que sous `--ipl-sweep`) | Voir ci-dessous. `fx68k.sv:222-223` montre deux étages d'échantillonnage. Confrontée dans NeoST le 2026-11-04 par `tools/run_stcpu_bench.py`, où aucun retard n'a été nécessaire. Le « +3 » est celui de Moira **nu** dans sa propre convention de broche ; dans NeoST sur STE, la broche et `POLL_IPL` donnent 256/256 sur quatre boucles, à 4 cycles de résolution. → [`STCPU_BENCH.md`](STCPU_BENCH.md) |
| Erreur d'adresse : cycle amorcé | fx68k pose AS sans strobe à l'adresse fautive, pas Moira ni Hatari. Sans effet connu sur un ST. Un seul témoin. Seule cause du `diverge` d'`exceptions`. |

Mesure, résolution ±1 cycle (`--ipl-sweep`). Date la plus tardive de la broche pour qu'une frontière
donnée prenne encore l'IRQ, relativement à fx68k :

| Programme | Moira | `NEOST_IPLFETCH` | `--ipl-lag 2` |
|---|---|---|---|
| `irq_nop` | +3 | −1 | +1 |
| `irq_mulu` | +3 | une instruction de retard (−65) | +1 |
| `stop_irq` | +1 | −3 | −1 |

**Pourquoi rien n'est porté dans NeoST.** Un retard de 2 cycles ramène le cœur nu à ±1 de fx68k, mais aucun étalon ne
discrimine la question : `NEOST_IPLLAG=40`, variable d'essai du 2026-11-04 retirée depuis de NeoST (le cœur nu garde `--ipl-lag`), laissait tous les étalons et oracles verts, car
`neostUpdateIpl(commit)` pose la broche et l'échantillon ensemble. Un vert n'y prouverait rien. Et les témoins se
contredisent sur les instructions longues : sur MULU, fx68k échantillonne près de la fin, le modèle de WinUAE que porte
`NEOST_IPLFETCH` une instruction plus tôt. Pour trancher : une sonde sur machine réelle, IRQ datée autour d'un MULU.

`iack_skew` vaut 0 partout : la place du cycle IACK dans le bloc de Moira correspond à fx68k.

## Autovecteur par VPA et E-clock

Relevé du 2026-11-04 sur fx68k seul, `Vfx68k_bench --vpa --irq T:5` sur `irq_nop`, RAM sans créneaux : c'est ainsi que HBL et VBL passent sur
ST. De l'écriture du PC bas à celle du SR, AS à AS, selon la phase du compteur d'E-clock :

| Date du PC bas, modulo 10 | 1 | 3 | 5 | 7 | 9 |
|---|---|---|---|---|---|
| Intervalle, cycles | 23 | 21 | 19 | 17 | 25 |

Une attente de 0 à 8 cycles par pas de 2, période 10. NeoST modélise `4 + attente + 14` (`iackSyncBefore`, `iackSyncAfter`), soit 18 à 26. Le cycle
d'écart est une parité : le compteur de fx68k démarre ici en phase impaire avec le bus, ce qu'aucune source ne fixe sur une machine réelle. Avec les
créneaux de 4 cycles d'un ST, les deux séries donnent les mêmes dates (20, 20, 24, 24, 28), par calcul : **ce banc ne les a pas exécutées avec créneaux**.

Ce relevé reste hors du verdict : il n'est pas comparé accès par accès. Volontairement : la synchronisation E-clock vit dans l'enveloppe NeoST
(`iackSyncBefore/After`), pas dans Moira, et le chemin complet (VPA, E-clock, IACK, prise de HBL et de VBL) est confronté dans la machine par le
banc CPU + GSTMCU, 256 sur 256 et 32 sur 32 ([`STCPU_BENCH.md`](STCPU_BENCH.md)).

## Fautes de groupe 0 : état courant

Programmes posés le 2026-11-10. Arbitrages relevés le 28 novembre 2026 sur le port initial de Moira
officiel `bf98107f`, avec le même banc fx68k `0602ee46`, puis le 2026-12-28. Quatre programmes sur cinq
s'accordent ; `double_fault_addr` diverge.

Les deux pilotes répondent par **BERR au lieu de DTACK** à tout accès hors IACK dans
`$E00000-$EFFFFF`, dès AS : pas de chien de garde, c'est le cœur qu'on mesure. Côté Moira,
`moira::BusError(addr)` ne porte que l'adresse fautive (`tools/moira_bare_bench.cpp`) : Moira
termine la trame avec le contexte de l'instruction, comme pour les accès mémoire du cœur dans NeoST.
La voie hors accès mémoire du cœur conserve une trame complète, avec le PC interne. L'API
officielle expose avec `getPC()` le PC interne moins deux octets. La double faute est celle de
Moira (`processException` → `halt`). Les autres programmes n'accèdent pas à la fenêtre.

| Programme | Ce qu'il fait |
|---|---|
| `berr` | Bus error sur lecture et écriture octet, mot, long ; CLR, TAS, ADDI en mémoire ; `(a2)+`, `-(a2)`, `add.w d0,(a2)`, `move.l -(a2),-(a2)` (A2 relevé après la faute) ; MOVEM dans les deux sens ; préfetch après JMP. |
| `double_fault` | Pile dans la fenêtre, puis une lecture fautive : la trame faute à son tour. |
| `double_fault_trap` | Pile dans la fenêtre, puis TRAP : l'empilement faute (bus error), puis la trame de la bus error. |
| `double_fault_addr` | Pile impaire, puis TRAP. |
| `double_fault_vec` | Vecteur 2 pointé dans la fenêtre : la trame passe, le préfetch du gestionnaire faute. |

Les écarts de l'ancien cœur sur ces programmes (An inchangé, PC empilé, trame arrondie, entrée de
l'exception plus courte de 2 cycles) sont au dossier de la
[migration](MIGRATION_MOIRA_070.md#fautes-de-groupe-0--écarts-de-lancien-cœur-au-banc-fx68k-2026-11-10),
avec leurs témoins Hatari @ `f0736b24` et [B] M68000UM § 6.3.9.

Arbitrage, variante par variante :

| Variante | Arbitrage |
|---|---|
| `exceptions` | L'amont déplaçait deux cycles du départ vers le vecteur au début de l'empilement. NeoST les reportait après la trame ; ils sont revenus avant le 2026-12-28, un STE réel ([A] Dio) comptant quatre cycles de moins. Un seul intervalle diffère encore : le début de lecture sans strobe du RTL. |
| `berr` | L'entrée de trame de l'amont prend 14 cycles depuis l'accès fautif, puis quatre du dernier mot empilé au vecteur. Le microcode transcrit `state_bus_error` enchaîne la dernière écriture `trap5` et la lecture `trap6`. Les trames contextuelles corrigent notamment les PC de `MOVEM` dans les deux sens. |
| `double_fault` et `double_fault_vec` | L'arrêt, les mots écrits et les intervalles d'accès concordent avec fx68k. Le manuel Motorola Rev. 8 § 5.4.4 et § 6.3.9.1 impose l'arrêt à la seconde faute, y compris au premier préfetch du gestionnaire. Les dates de la broche HALT restent à mesurer. |
| `double_fault_trap` | Après une faute sur la première écriture du TRAP, l'amont remet SP à sa valeur initiale. Le deuxième empilement recommence à la même adresse, comme dans fx68k. Hatari garde le SP décrémenté. Aucun relevé sur machine réelle ne distingue ici ces deux chemins. |
| `double_fault_addr` | L'amont arrête le processeur sur SP impair sans écrire la trame arrondie de l'ancien cœur. Le manuel Motorola Rev. 8 § 6.3.10 confirme l'arrêt sur la seconde faute. Hatari arrive à la même issue. fx68k présente deux cycles amorcés sans strobe, absents de Moira. L'amont court-circuite également le premier empilement, donc la date de HALT et la notification de la première faute restent à vérifier. |

Pour `TAS` absolu long, [B] M68000UM Rev 8 (`M68000UM_Rev8_1993.pdf`, sha256 e41cbe7e) § 5.1.3 p. 5-7 à 5-9 distingue
les phases lecture et écriture du RMW (R/W ne tombe qu'à S14), et § 6.3.9.1 p. 6-16
empile le sens de l'accès et la copie du SR : la faute de lecture préserve donc le bit R/W de la
lecture et le SR antérieur. [D] La transcription de `4af9` par Kervella
(`extern/datasheets/m68k_microcode_all.txt:41775-41815`, sha256 f678abb9) place le
transfert de l'incrément du PC (`tasm1`, `pc = au`) après `abll3`, la lecture de l'opérande. Le réglage
NeoST conserve le PC vu par fx68k, avec une avance d'un cycle sur l'entrée de
trame. Hatari `cpuemu_13.c:44116-44121` et `newcpu.c:9077-9083` @ `36a8acf0`
empile un PC avancé. Le banc actuel ne date pas un `TAS` fautif sur le silicium.

[A] Dio l'a fait sur un STE ([tables](ATARI_FORUM_MESURES.md#résultats-de-neost-sur-les-tables-de-dio), 2026-12-28).
Le PC empilé est celui de fx68k dans tous les modes, et NeoST le suit. `TAS -(An)` y durait un cycle de
plus que dans NeoST, comme sur fx68k : corrigé le 2026-12-28, la variante `berr` s'accorde en entier.

### Démarrage TOS : prédécrément et PC sur BERR

La sonde des 4 Mo du TOS écrit `MOVE.W D2,-(A1)` à `$41FFFE` et prend le vecteur 2, à la même date
sur les deux cœurs. L'ancien cœur laissait A1 à `$420000` et empilait opcode + 2 (`$FC0172` sous TOS 1.04,
Mega ST 4 Mo) ; Moira 6 garde `$41FFFE` et empile opcode + 4 (`$FC0174`). Scénarios, adresses par TOS et
trame relevée : [dossier de la migration](MIGRATION_MOIRA_070.md#démarrage-tos--prédécrément-et-pc-sur-berr).

[B] M68000UM Rev. 8 § 6.3.9.1 situe le PC empilé
de 2 à 10 octets après l'opcode et décrit le contenu de la trame. [D] Le cas
`berr` avec l'opcode `$3500` (`MOVE.W D0,-(A2)`) donne exactement sur fx68k
et Moira 6 un PC à opcode + 4 et un A2 décrémenté. Hatari @ `36a8acf0`
(`cpuemu_13.c:115698-115738`, `op_3100_14_ff`) fait de même sur 68000. Le
microcode transcrit `3100` (`rmmw1`, `mmmw2`) situe la mise à jour d'An au
cycle d'écriture. Le cas précis reste à mesurer sur le 68000 réel lors d'un BERR
externe.

### Démonstrations STE démarrées sur ST : PC empilé sur BERR

Sur ST/TOS 1.04, Just Musix 2 (disque 1) faute sur `MOVE.W #2,$FF8A20` à `$1C16` (blitter) et E605 sur
`MOVEP.L D0,1(A0)` à `$4482`, adresse fautive `$FF8901` (son DMA) : le PC empilé sur ce MOVEP passe de
`$4486` sur l'ancien cœur à `$4484` sur Moira 6. Les deux finissent dans une suite de trames de groupe 0
sur `MOVEM.L D0/A3-A5,$68(A6)` à `$FC92FC`, en écriture vers la ROM `$FC0B72` : le mot bas du PC empilé
passe de `$9302` à `$9304`. Traces trame par trame :
[dossier de la migration](MIGRATION_MOIRA_070.md#démonstrations-ste-démarrées-sur-st--pc-empilé-sur-berr).

[B] M68000UM Rev. 8 § 6.3.9.1 donne la plage du PC empilé en cas de BERR.
[D] Deux sondes nues dans la fenêtre BERR `$E00000`–`$EFFFFF` exécutent les
opcodes exacts `$48EE` et `$01C8` à `$101C`. fx68k @ `0602ee46`
empile respectivement `$1024` (MOVEM) et `$101E` (MOVEP), comme Moira 6.
L'ancien cœur empilait `$1022` et `$1020`. Hatari @ `36a8acf0`
(`cpuemu_13.c:128663-128727`, `op_48e8_14_ff` et `cpuemu_13.c:91477-91531`,
`op_01c8_14_ff`) donne les mêmes PC que Moira 6. Aucun relevé sur un
vrai ST ne fixe ces deux valeurs ou les sous-intervalles des écritures.

### Epic, disque 2 seul : retour sur une adresse impaire

Le disque 2 d'Epic lancé seul prend un BERR à `$520761` sur `MOVE.B -(A3),(A2)+` à `$392`. Son
gestionnaire à `$140` fait un RTE direct, qui prend l'adresse fautive impaire pour PC : chaque tour
de la boucle d'erreurs d'adresse dure 72 cycles sur l'ancien cœur et 76 sur Moira 6. Récit, avec
Blood Money et James Pond II : [Retours d'exception dans la collection](MIGRATION_MOIRA_070.md#retours-dexception-dans-la-collection).

[B] M68000UM Rev. 8 § 6.3.9.1 demande au gestionnaire de nettoyer la pile et
§ 6.3.10 décrit l'erreur d'adresse sur un fetch impair. Une sonde nue place
SR `$2415` et PC `$00520761` sur la pile, puis exécute RTE. [D] Entre la
lecture du dernier mot de pile et celle du vecteur 3, fx68k @ `0602ee46`
compte 44 cycles, l'ancien Moira 42 et Moira 6 44. La date de la première
écriture de trame reste distincte (respectivement 16, 12 et 14 cycles après
la lecture du dernier mot de pile). fx68k présente aussi un cycle de lecture
amorcé sans strobe sur la cible impaire. Le gain de timing global du cœur nu
laisse les sous-intervalles et la date sur une machine réelle à vérifier.

## Bus prêté à un DMA, BR/BG

`Vfx68k_bench --br T:N` : un maître pose BR au cycle T (origine des `--irq`), prend le bus en trois fils
dès BG accordé, AS et DTACK retombés ([B] M68000UM Rev 8 § 5.2.3), le garde N cycles sous BGACK, puis le
rend ; les dates sortent sur stderr (`ARB …`). Relevé du 2026-11-11 sur `irq_mulu` (prologue riche en accès, puis
boucle de MULU), N = 32 comme une rafale de 16 octets du DMA disque, T de 0 à 120 par pas de 4 :

| BR tombe pendant | BR → BG | Retard du CPU sur l'accès qui suit la remise |
|---|---|---|
| le prologue (accès bus serrés) | 2 cycles | 32 ou 33, 29 à deux phases |
| un MULU (calcul interne) | 2 cycles | **0** : le calcul continue, le prêt est masqué |

Le 68000 ne s'arrête pas : il rend le bus et ne bloque qu'au prochain accès dont il a besoin. NeoST
facture au CPU 32 cycles à chaque vidage de FIFO du DMA disque, sans condition (`Fdc::billDmaCycles`
→ `Bus::stealBusCycles`, port d'`M68000_AddCycles_CE` d'Hatari : [D] `src/fdc.c:1362` et `src/fdc.c:1418` @ `36a8acf0`,
4 cycles par mot et CPU arrêté pendant le transfert). Le blitter, lui, partage déjà le bus
de cette façon (crédit de recouvrement dans l'enveloppe `NeostMoira::sync`). Grade D (RTL) sur un
point que la fiche ne dit pas. Rien n'est porté : l'arbitrage vit dans l'enveloppe du cœur, et le RTL
seul ne tranche pas (`TODO.md` § 9).

```sh
python3 -c "import sys; sys.path.insert(0,'tools'); import make_fx68k_programs as m; open('/tmp/mulu.bin','wb').write(m.build('irq_mulu'))"
(cd build-rtl/fx68k && ./Vfx68k_bench /tmp/mulu.bin /tmp/base.txt --limit 3000 \
   && ./Vfx68k_bench /tmp/mulu.bin /tmp/br.txt --limit 3000 --br 96:32)
```

## Ce qui manque au banc

- **Relance par HALT** après une bus error (non implémentée dans fx68k).
- **Autovecteur par VPA** : relevé à part, hors verdict. → [Autovecteur par VPA et E-clock](#autovecteur-par-vpa-et-e-clock)
- Le GSTMCU (`run_gstmcu_bench.py`) n'exécute pas de code. `stBlitter.sv` a son propre banc,
  [`STBLITTER_BENCH.md`](STBLITTER_BENCH.md).
