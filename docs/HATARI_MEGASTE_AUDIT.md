# Blitter et IRQ MegaSTE : contrôle des domaines d'horloge

Ce document décrit le banc `run_megaste_blitter_checks.py` : douze configurations blitter/IRQ du Mega STE, et l'audit
d'Hatari qui l'accompagne. L'ouvrir avant de toucher au blitter, à GPU_DONE ou à l'IACK du Mega STE à 16 MHz. Les accès
CPU et cache à 16 MHz sont ailleurs : [CPU et cache MegaSTE à 16 MHz](HATARI_AUTOMATION.md#cpu-et-cache-megaste-à-16-mhz).

- **Gardé aujourd'hui** : les données, les IRQ, la répétabilité et une borne inférieure de durée. Le banc ne remplace pas
  les comparaisons temporelles strictes STE ou CPU/cache MegaSTE et ne produit pas de référence temporelle à partir des
  échecs d'Hatari.
- **Ouvert** : la latence de l'IACK du MFP, item « Latence IACK MFP » du [TODO](../TODO.md) § 9.
- **Clos** : les expériences du 2026-10-19 sur des copies temporaires d'Hatari et de Moira. Leur résultat est résumé ici,
  leur détail est dans [l'archive](archive/HATARI_MEGASTE_AUDIT_2026-10.md).

État du 2026-10-19, avec des ajouts datés du 2026-12-26 au 2026-12-28.

## Reproduire

```sh
python3 tools/run_megaste_blitter_checks.py
python3 tools/run_megaste_blitter_checks.py --oracle-audit
```

Le premier mode contrôle NeoST et appartient au palier `full`. Le second rejoue
aussi Hatari et **retourne un échec** si celui-ci viole le protocole ou la borne.
Les résultats restent dans `tests/out/megaste_blitter/` : programmes, deux
captures par cible, journaux et `checks.json` / `oracle_audit.json`.

Hatari : mesuré à `f0736b24b32b0439300b52107ba6ab434469ec3c`, « le pin » dans la suite. Les `fichier:ligne` et la
colonne Hatari des résultats ne valent que pour cette révision. `--oracle-audit` rejoue l'Hatari présent dans
`extern/hatari`, c'est-à-dire l'épingle courante de `tools/setup_hatari.sh` :
[Se procurer l'oracle](HATARI_AUTOMATION.md#installer-et-épingler-loracle--toolssetup_hatarish). Binaire canonique,
configuration et HOME isolés, graine 1, `--cpu-exact on --compatible on`,
EmuTOS 256 Ko FR libre. Les empreintes du programme, des sources et de
`clocks_timings.c` sont conservées dans le rapport. Aucun changement de
l'émulation Hatari n'a servi aux mesures de la table ci-dessous.

## Protocole

Douze configurations : HOG/partagé × code ROM/RAM ST × CPU 8 MHz, 16 MHz
sans cache ou 16 MHz avec cache. Le programme tourne avant TOS, sous 128 Ko,
programme le SCU et copie 16×8 mots par HOP=2/LOP=3, masques pleins.
Chaque exécution effectue 72 copies, dont huit échauffements et 64 mesures.

Pour chaque copie, le programme remet la destination à zéro, lance le blitter,
puis autorise IPL5. Il attend BUSY=0 **et** le passage réel dans le handler.
Le handler vérifie d'abord BUSY : une IRQ reçue pendant une copie active
rejoint `irq_while_busy` et fait échouer le banc immédiatement, y compris
pendant l'échauffement. Cette règle vient du manuel Atari, section
[Bus accesses / Busy](https://github-wiki-see.page/m/tattlemuss/atari_st_wiki/wiki/blitter_user_manual) :
la ligne d'interruption reflète l'état BUSY ([B] Atari, manuel du BLiTTER, 17 juin 1987, § 4.6 « Bus Accesses »,
p. PDF 16 (impr. 14), `Atari_BLiTTER_Manual_1990-01-25.pdf`, sha256 5ad42f0b : « The interrupt line is a duplicate of
this bit »). Le handler incrémente ensuite
D6 et remet le SR empilé à IPL7 avant RTE. La copie suivante
ouvre explicitement sa nouvelle fenêtre d'IRQ après son lancement. D6 doit
valoir exactement un et les 128 mots doivent tous valoir `$5AA5` ; sinon le
programme rejoint `failure`. Le contrôleur hôte exige 72 armements, 72 IRQ et
72 fins, l'ordre armement < IRQ ≤ fin, une horloge monotone et le succès invité.
Aucune IRQ n'est retirée de la trace ou réaffectée par un filtre. Le rapport
identifie ce protocole par `megaste_blitter_irq_clocks_v3`. La sonde invitée
reste celle de v2 ; v3 contrôle aussi les 72 blocs IACK CPU dans chaque journal
NeoST, sans les confondre avec les horodatages en cycles bus.

Chaque cible est exécutée deux fois ; toutes les mesures et le travail CPU
doivent se reproduire. Le rapport conserve les 64 observations individuelles :
une anomalie tardive n'est pas masquée par les premières copies ou la période
dominante.

## Borne de durée

La table d'horloges du pin (`clocks_timings.c`, branche MegaSTE) donne BUS et
BLITTER à CLK8, CPU à CLK16. Les constantes de `blitter.c` donnent quatre
cycles par lecture/écriture et une arbitration MegaSTE de huit cycles à la
prise, quatre à la restitution ([D] Hatari `blitter.c:254-255` et `Blitter_BusArbitration`, `blitter.c:395-413`
@ f0736b24 ; son en-tête, `blitter.c:33-40`, présente la séquence comme déduite d'exemples, « seems to be »). Un hit CPU coûte quatre cycles CPU, comme les
accès FAST (`m68000.c`, fonctions `mem_access_delay_*_megaste_16`). NeoST ne suit plus Hatari sur ces
accès FAST depuis le 2026-12-26 : ROM, cartouche et E/S en coûtent huit ([A] rapporté,
[GEMBench 6](HARDWARE_SOURCES.md#gembench-6--les-machines-dorigine-dexxos)).

Pour N mots, s=1 en HOG, sinon s=ceil(2N/64), la borne en cycles bus est :

`8*N + 12*s + 64*(s-1)*(4 à 8 MHz, 2 à 16 MHz)`.

Le bug matériel des 63 accès, les misses, les attentes et les délais IRQ ne
peuvent qu'ajouter du temps à cette borne. Pour 128 mots : HOG ≥1036 cycles
bus, partagé ≥1840 à 8 MHz ou ≥1456 à 16 MHz, avec ou sans cache.

Les dates NeoST sont en cycles bus. Les intervalles Hatari à 16 MHz sont
divisés par deux ; aucune différence de date ne traverse la bascule de
fréquence. La borne s'applique à chacune des 64 durées armement→fin et
armement→entrée du handler, sans tolérance ni décalage de compensation.

## Résultats observés au pin

Les douze configurations NeoST satisfont le protocole et les bornes. L'audit
du pin Hatari ne constitue pas une référence temporelle globale valable pour
cette matrice. Exemples de minima mesurés, en cycles bus (colonne NeoST rejouée le 2026-12-28, ROM et E/S du Mega STE
à la vitesse du bus de 8 MHz) :

| Configuration | Borne | NeoST fin / IRQ | Hatari fin / IRQ, relevé à f0736b24 |
|---|---:|---:|---:|
| HOG, CPU 8 MHz, code ROM | 1036 | 1238 / 1120 | 1238 / 1122 |
| HOG, CPU 16 MHz, code ROM | 1036 | 1223 / 1112 | 645 / 573 |
| Partagé, CPU 8 MHz, code ROM | 1840 | 2406 / 2288 | IRQ pendant BUSY : échec |
| Partagé, CPU 16 MHz, code ROM | 1456 | 2347 / 2236 | IRQ pendant BUSY : échec |
| HOG, CPU 16 MHz + cache, code RAM | 1036 | 1224 / 1116 | 696 / 588 |

Les six cas partagés Hatari rejoignent directement le piège invité
`irq_while_busy`. Les quatre cas HOG à 16 MHz terminent trop tôt ; seuls les
deux HOG à 8 MHz passent. Les douze cas NeoST passent sans ce piège.
La garde ISR ajoute du travail CPU après l'entrée d'IRQ, donc les durées
armement→fin de v2 ne sont pas celles de la sonde initiale. Aucun ancien
chiffre n'est utilisé comme référence de v2.

## Deux défauts d'Hatari au pin f0736b24

Reproduits le 2026-10-19 dans une copie temporaire, avec la sonde v1 (avant la garde BUSY dans l'ISR). Les sources et le
binaire canoniques n'ont pas été modifiés.

- `blitter.c:340`, `Blitter_AddCycles` ajoute des cycles DMA 8 MHz au compteur
  CPU sans conversion. Remplacer `cycles + WaitStateCycles` par
  `(cycles << nCpuFreqShift) + WaitStateCycles` rétablit les bornes des huit
  configurations à 16 MHz.
- `m68000.c:752`, `M68000_Update_intlev` n'appelle pas `doint()` si
  `pendingInterrupts == 0`. `regs.ipl_pin` peut rester à 6. Dans le cas partagé
  ROM à 8 MHz, la première entrée prématurée (copie 13) acquitte au cycle
  140376 alors que `IRQ=0`, `IRQ_CPU=0` et `IPRB=0` ; GPU_DONE n'arrive qu'à
  142324. Les copies suivantes consomment alors l'IRQ de la copie précédente.
  Appeler aussi `doint()` quand aucun interrupt n'est pending supprime cette
  cascade : les 64 IRQ mesurées valent 2286 cycles en ROM et 2372 en RAM.

Ainsi, une IRQ par fenêtre et D6=1 ne prouvent pas à eux seuls l'association
IRQ↔copie : la sonde v2 vérifie BUSY directement dans l'ISR. L'anomalie n'est pas un front GPU_DONE prématuré.

Avec les deux corrections expérimentales, les douze configurations Hatari
respectent les bornes. Exemples à 16 MHz, en cycles bus : HOG ROM fin/IRQ
1145/1089, partagé ROM 1753/1697. Des écarts de l'ordre de 12 à 24 cycles
subsistaient face à NeoST : ces expériences ne constituent pas un
oracle temporel strict.

Un troisième mécanisme a été isolé le même jour : `mem_access_delay_wordi_read_megaste_16` appelle
`wait_cpu_cycle_read_megaste_16`, puis `MegaSTE_Cache_Update`. L'attente peut exécuter le DMA et vider le cache sur BGACK ;
le remplissage qui suit réintroduit le mot prélevé **avant** l'invalidation. NeoST remplit son cache avant cette attente
et le DMA invalide ensuite ce mot. Dans Hatari, le cas HOG RAM/cache alterne ainsi deux chemins de préfetch et une
reconnaissance d'IRQ décalée de quatre cycles.

Trois patchs diagnostiques restent dans `tools/`. Aucun n'est appliqué par le setup d'Hatari ni par les bancs, et les
contre-exemples canoniques continuent de faire échouer l'audit :

| Patch | Ce qu'il change |
|---|---|
| [`hatari_megaste_audit.patch`](../tools/hatari_megaste_audit.patch) | les deux corrections ci-dessus, et rien d'autre |
| [`hatari_megaste_cache_audit.patch`](../tools/hatari_megaste_cache_audit.patch) | une génération par flush ; refuse le remplissage d'une lecture (donnée ou instruction, octet ou mot) qui traverse une invalidation |
| [`hatari_megaste_iack_domain_audit.patch`](../tools/hatari_megaste_iack_domain_audit.patch) | `CPU_IACK_CYCLES_MFP_CE << nCpuFreqShift` au lieu de la constante CPU 12 : **hypothèse diagnostique** |

## PRE_START du blitter à 16 MHz

PRE_START vaut quatre cycles bus après la **fin** de l'écriture de contrôle.
Au callback médian Moira, il reste deux cycles CPU : deux cycles bus à 8 MHz,
un seul à 16 MHz. Le délai armé depuis ce callback vaut donc six ou cinq
cycles bus. L'ancienne soustraction `8 - moitié déjà écoulée` donnait sept
cycles à 16 MHz : deux cycles de retard.

Sources du délai. [D] Hatari `blitter.c:33-43` @ f0736b24 : quatre cycles de latence entre la pose de BUSY et la
demande du bus, séquence « based on several examples », sans machine nommée. [B] Atari, manuel du BLiTTER, 17 juin 1987,
§ 4.6, p. PDF 16 (impr. 14), `Atari_BLiTTER_Manual_1990-01-25.pdf`, sha256 5ad42f0b : l'arbitrage peut laisser le
processeur exécuter une ou plusieurs instructions, même en HOG ; aucune durée n'y est donnée. [F] Que ces quatre cycles
restent des cycles du bus de 8 MHz quand le CPU du Mega STE tourne à 16 MHz : déduit de l'horloge CLK8 du blitter
([D] Hatari `clocks_timings.c:74` @ f0736b24). Une capture de BR et BGACK après l'écriture de `$FF8A3C` sur un Mega STE
à 16 MHz le trancherait.

- **Code** : `src/core/Blitter.cpp`, `kPreStartCycles` et le délai armé à l'écriture de BUSY.
- **Test** : `tests/blitter_rmw_logic.cpp`, contrôle « PRE_START indépendant fréquence CPU ». Une vraie écriture CPU de
  `$FF8A3C`, puis la mesure de la prise du bus, en HOG/partagé, CPU 8/16 MHz, cache demandé ou non.

Ces gardes bornent des comportements vérifiés. Elles n'établissent ni une
égalité temporelle globale avec Hatari à 16 MHz, ni une validation sur matériel
réel.

## Cohérence BUSY / GPU_DONE dans NeoST

BUSY reste à 1 pendant les quatre cycles de restitution du bus, puis BUSY et GPU_DONE changent ensemble. Avant le
2026-10-19, un événement servi pendant la restitution pouvait lire BUSY=0 alors que GPU_DONE indiquait encore une copie
active. La date de l'IRQ et les coûts DMA n'ont pas changé.

- **Code** : `Blitter::runSlice` termine les données sans effacer BUSY ; `Blitter::finishTransfer` publie la fin après
  l'arbitrage.
- **Test** : `tests/blitter_rmw_logic.cpp`, contrôles « BUSY maintenu jusqu'à GPU_DONE » et « DMA et arbitration restent
  à 8 MHz », en CPU 8/16 MHz × HOG/partagé. L'événement témoin vérifie le dernier mot et l'état GPIP3 pendant
  l'arbitrage, puis la fin et les 20 cycles bus d'une copie d'un mot MegaSTE
  (prise 8 + lecture/écriture 8 + restitution 4), indépendamment du CPU.

## Horloge des cycles internes après IACK

Le [manuel Motorola MC68000](https://www.nxp.jp/docs/en/reference-manual/MC68000UM.pdf),
section 8 (notamment introduction et §8.12 ; [B] M68000UM rév. 8, 1993, p. 8-1 et 8-10, p. PDF 126 et 135,
`M68000UM_Rev8_1993.pdf`, sha256 e41cbe7e), exprime les opérations internes
et les temps d'exception en périodes CLK du processeur, auxquelles s'ajoutent
les attentes mémoire/périphérique. [F] Le manuel ne parle ni d'un bus plus lent que le processeur ni du Mega STE : la
répartition qui suit est une déduction, que trancherait la capture de l'item « Latence IACK MFP ». Seul le bloc périphérique se multiplie donc par le rapport CPU/bus ; les quatre cycles
internes qui suivent l'IACK restent des horloges du processeur.

**Domaines IACK MegaSTE, 2026-10-19** : `NeostMoira::iackSyncAfter` sépare le bloc périphérique (cycles bus) des quatre
cycles internes (cycles CPU), suivant cette distinction CLK / attentes du manuel Motorola. Les multiplier ensemble
doublait l'idle à 16 MHz. Vérifié sur les 72 IACK MFP par capture et sur les dix phases E-clock HBL/VBL à 8/16 MHz ;
aucune égalité globale avec Hatari modifié n'est déduite de cette correction.

- **MFP (niveau 6)** : `cpuTicks(cpuMul, g_iackMfp) + 4` cycles CPU, avec `g_iackMfp` = 12 cycles bus : 16 cycles CPU à
  8 MHz, 28 à 16 MHz. Ce document donnait « `16 * cpuMul + 4` », soit 20 et 36 : c'était le réglage du 2026-08-06 au
  2026-10-22. [Durée de l'IACK MFP : 12 cycles](HATARI_DIVERGENCES.md#cpu--écarts-voulus-ne-pas-réaligner). La séparation des
  unités ne constitue pas une mesure matérielle de la valeur du bloc.
- **Vidéo (niveaux 2 et 4)** : à 8 MHz, dix cycles bus après l'attente E-clock, puis quatre cycles CPU. Depuis le
  2026-12-27, l'attente et ce bloc comptent en horloges du processeur à 16 MHz : E sort du 68000,
  [B] M68000UM p. PDF 43 et schéma Mega STE rév. 2 f. 1 et 3. Le réglage diagnostique `NEOST_IACK_VIDEO=0` conserve un
  bloc nul.
- **Code** : `iackSyncBefore` et `iackSyncAfter`, `src/core/Cpu68k.cpp`.
- **Tests** : `tests/blitter_rmw_logic.cpp`, contrôle « IACK vidéo distingue horloges bus et CPU », sur les dix phases
  E-clock, les deux niveaux vidéo et les deux fréquences. Les écritures de pile y vont dans des octets vides, sans
  attente ni bus error, pour ne pas masquer l'IACK par le créneau RAM ; aucun RTE n'est exécuté. Le banc
  (`read_iack_cycles`) exige 72 blocs IACK MFP de `12 * (MHz / 8) + 4` cycles CPU par journal.

## Décomposition de l'écart global (2026-10-19)

Résultat d'un dossier clos. Les tableaux, les patchs essayés et le détail des six expériences sont dans
[l'archive](archive/HATARI_MEGASTE_AUDIT_2026-10.md). Les comparaisons utilisent le programme v3 et un Hatari temporaire
portant les deux corrections ; le pin canonique ne devient pas une référence.

**L'écart de 12–24 cycles n'est pas une dérive du transfert DMA.** Il désigne
la fin observée par la boucle CPU.

**Qualification CPU/cache du 2026-10-19**, préalable à cette décomposition. La comparaison globale contre Hatari reste
ouverte (priorité moyenne). Cinq points du modèle CPU/cache de NeoST sont qualifiés : alignement RAM au début du cycle,
attente supplémentaire passée par `sync`, décision hit/miss avant les cycles, valeur du hit conservée pendant un DMA,
cache invalidé avant les huit cycles d'arbitrage (≙ `blitter.c:395-421`). Onze sondes CPU/cache sans IRQ ni DMA donnent
une égalité exacte contre deux captures Hatari identiques, les intervalles à 16 MHz étant convertis en cycles bus 8 MHz ;
les mutants sont rejetés. Le banc global des douze configurations a ensuite révélé les
[deux défauts de l'épingle Hatari](#deux-défauts-dhatari-au-pin-f0736b24) : cycles DMA sans conversion à 16 MHz, IPL CPU
périmé sans interrupt pendant. Les deux corrections expérimentales rétablissent les bornes physiques, avec des écarts
résiduels d'environ 12 à 24 cycles. Aucune référence n'est issue des échecs. Le résidu attend la capture IACK
([Résidu IACK → handler](#résidu-iack--handler), [protocole de mesure](MFP_IACK_MEASUREMENT.md)). Ne pas le compenser par
les délais du blitter.

- **Transfert** : **1036 cycles bus en HOG** sur les deux cibles (128×8 + 8 + 4) et **1084** en partagé
  (128×8 + 5×(8+4)). Cinq tranches, car le comptage à 63 accès laisse une tranche résiduelle. Ces coûts coïncident dans
  toutes les configurations, aux deux fréquences.
- **Premier départ** : +2 cycles bus à 16 MHz (NeoST moins Hatari), ramenés à 0 dans les huit configurations quand les
  délais de demande du bus d'Hatari sont convertis (`4 + (4 << nCpuFreqShift)` au démarrage, `4 << nCpuFreqShift` à la
  reprise). Cette expérience isole une différence de domaine dans le modèle d'Hatari ; elle ne justifie aucun
  raccourcissement de PRE_START dans NeoST.
- **Fenêtres CPU du partagé** : +4 en ROM, +8 en RAM, +11 en RAM avec cache. La conversion ci-dessus les égalise, sauf en
  RAM avec cache : 162 contre 158 sur la **première** fenêtre, 156 des deux côtés sur les trois suivantes. La correction
  du préfetch ci-dessous supprime ces quatre cycles.
- **Préfetch après `MOVE` vers SR** : NeoST appelle `fullPrefetch<C68000, POLL>` après l'écriture du SR
  (`Moira::execMoveToSr`). La transcription du silicium d'Olivier Galibert tranche la séquence indépendamment d'Hatari :
  [all.txt](https://og.kervella.org/m68k/all.txt), entrées `46c0` et `46fc` ([D] copie locale
  `m68k_microcode_all.txt`, sha256 f678abb9, l. 38149-38184 et 38756-38805 ; transcription tierce, pas un document
  Motorola). `301 rstw1` recule AU de deux octets ;
  `321 stiw4` mène à `1e1 malw3`, qui relit le prochain opcode et charge IRC ; `363 b`/`34c mmrw3` lit ensuite le mot
  suivant et transfère le nouvel opcode vers IR/IRD. Provenance :
  [reconstruction du circuit à partir des couches du die](https://og.kervella.org/m68k/readme). Le
  [code microcodé MAME](https://github.com/mamedev/mame/blob/master/src/devices/cpu/m68000/m68000-sdf.cpp) rend la même
  séquence explicite : un recoupement. Une simple lecture fictive de `pc` serait incomplète : sa valeur doit remplacer
  l'ancien opcode. Test : `tests/blitter_rmw_logic.cpp`, « MOVE SR recharge l'opcode suivant » (le NOP préfetché est
  changé en MOVEQ avant `MOVE D0,SR`, aux deux fréquences).
- **Cache après invalidation DMA** : avec le patch de génération, les douze configurations concordent sur toutes les
  phases avant IACK, sans modification de NeoST.

### Résidu IACK → handler

Seul segment resté ouvert. **Mesuré avec un bloc MFP de 16 cycles bus, pas remesuré avec 12** : delta NeoST moins Hatari
de **+11 cycles bus en ROM, +12 en RAM** à 16 MHz, avec ou sans cache, en HOG comme en partagé ; +2 en ROM et +4 en RAM à
8 MHz. Avec l'IACK d'Hatari converti en cycles bus (patch `iack_domain`), il tombait à +3 et +4 à 16 MHz, inchangé à
8 MHz. Il ne faut pas attribuer ces cycles au DMA ni les retrancher du blitter.

Hatari exécute `CPU_IACK_CYCLES_MFP_CE=12` puis quatre cycles internes dans son domaine CPU 16 MHz, soit huit cycles bus.
NeoST compte aujourd'hui 12 cycles bus puis quatre cycles CPU, soit 14 cycles bus à 16 MHz (18 lors de la mesure). La
valeur 12 est explicitement **non mesurée sur STF réel** dans `m68000.h` d'Hatari : la concordance des deux émulateurs ne
choisit pas la latence du MegaSTE.

Deux mises en garde sur les fiches : le manuel NXP nommé `MC68901UM.pdf` décrit en réalité le **MC68HC901**, et ses
chronogrammes ne suffisent pas à fixer la latence du MK68901 et de la logique du MegaSTE ; les figures 23–24 du
[manuel SGS-Thomson MK68901 de décembre 1988](https://www.tvsat.com.pl/pdf/m/mk68901_stm.pdf) donnent IACK/IEI et DTACK
par rapport à CLK du MFP, pas la phase du MFP par rapport au CPU et aux attentes de la carte ([B] SGS-Thomson MK68901,
décembre 1988, fig. 23 et 24, p. 25/33, `MK68901.pdf`, sha256 8a032fa1).

**Expérience IACK en domaine bus (2026-10-19).** La [sonde IACK matérielle](MFP_IACK_MEASUREMENT.md) produit désormais
un PRG relogeable et une disquette AUTO. Son protocole passe sous NeoST ; aucune mesure sur Atari réel n'est revendiquée.
L'expérience de conversion du bloc MFP d'Hatari en cycles bus laisse +3/+4 cycles à 16 MHz : la constante reste à
trancher sur la carte, indépendamment des corrections du blitter.

Reste à faire : item « Latence IACK MFP » du [TODO](../TODO.md) § 9, avec le
[protocole de mesure](MFP_IACK_MEASUREMENT.md) et la sonde [`make_mfp_iack_probe.py`](../tools/make_mfp_iack_probe.py).
Aucune capture sur un Atari réel n'est disponible.

### Rejouer la décomposition par phases

```sh
python3 tools/analyze_megaste_blitter_gap.py \
  --hatari /chemin/hatari-instrumente \
  --hatari-source /chemin/sources-instrumentees \
  --out tests/out/megaste_gap/experience
```

Le binaire Hatari diagnostique doit émettre dans son journal `[BLSTART] N`, `[BLEND] N`, `[BLDONE] N`,
`[BLIRQ] entry level=6 clock=N` et `AUDIACK t=N` ; NeoST émet les siens depuis `src/core/Blitter.cpp` et
`src/core/Cpu68k.cpp` (`[BLIRQ] iack level=6 clock=N` pour l'IACK). Le script écrit
dans le dossier de sortie `hatari-source.patch`, le diff entre les sources fournies et `extern/hatari`. `--neost` et `--neost-moira-source` permettent de
comparer un binaire temporaire en conservant ses empreintes. Aucune sortie
n'est écrite dans `tests/reference/`. Le parseur refuse un
marqueur manquant ou un cycle artificiellement déplacé dans une tranche.

Les marqueurs `BLSTART`, `BLEND`, `BLDONE`, entrée d'exception et IACK séparent :
armement → première prise → DMA/arbitrages et fenêtres CPU → GPU_DONE →
exception → IACK → première instruction du handler → fin observée en polling.
Chaque cible est capturée deux fois ; les 64 décompositions doivent se
reproduire et leur somme doit restituer exactement le total. Le régime mesuré exclut les huit
échauffements, notamment le changement d'origine de compteur du premier IACK.

Les rapports du 2026-10-19 (`tests/out/megaste_gap/…`, `/tmp/neost-global-gap-*`) ne sont pas conservés : `tests/out/`
est ignoré par Git. L'instrumentation d'Hatari qui émettait ces marqueurs n'existait que dans leurs `hatari-source.patch` :
aucun patch de `tools/` ne la contient. Rejouer la commande ci-dessus demande donc de la réécrire dans une copie d'Hatari,
avec les patchs diagnostiques voulus.
