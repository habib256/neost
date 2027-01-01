# NeoST 0.7.0 — migration du cœur 68000

Bilan clos du port de la 0.7.0 sur le Moira officiel (plan du 28 novembre 2026, relevés du même jour). À ouvrir pour
l'origine d'un écart d'empreinte entre l'ancien cœur et Moira 6 : scénarios, PC empilés, cycles, débit. La dernière
section garde les écarts de l'ancien cœur au banc fx68k du 2026-11-10 sur les fautes de groupe 0. Tout chiffre
y est daté de sa campagne. L'état courant est dans [NEOST_VENDOR.md](../extern/moira/NEOST_VENDOR.md) (épingle,
patches) et [CPU_SWAP_GATE.md](CPU_SWAP_GATE.md) (porte, contrat). La 0.6.5, repli du port, a été publiée le
13 novembre 2026 (tag `0.6.5`, `b3ced823`) ; le port a gardé ST, Mega ST, STE et Mega STE en mode 68000.

## Source et périmètre

Vendoriser le répertoire `Moira/` et la licence du master officiel de Dirk W.
Hoffmann au commit `c6fbb4eaaaf831ce1f4b11a7b13442e67fa42d00` (6.0b1).
Cette révision comprend les PR de habib256 #42 à #52, notamment le
remplissage après MOVE vers SR et les corrections de trames FPU. Elle contient
le 68030, le 68040, leurs MMU et la FPU. Le JIT de POM68K et les cartes mères
TT/Falcon étaient alors des chantiers distincts (TT030 et Falcon030 sont livrés depuis). Le FPU périphérique du Mega STE garde
son interface de bus actuelle. [Source officielle au pin](https://github.com/dirkwhoffmann/Moira/tree/c6fbb4eaaaf831ce1f4b11a7b13442e67fa42d00/Moira) · [Fusion #52](https://github.com/dirkwhoffmann/Moira/pull/52)

## Plan, contrats et recette d'acceptation

Le plan du 28 novembre 2026 (ordre de livraison, contrats et témoins, recette) est exécuté et archivé :
[plan de migration](archive/MIGRATION_MOIRA_070_PLAN_2026-11.md). La recette qui sert à chaque import, les contrats
détaillés et la hiérarchie des témoins sont dans [CPU_SWAP_GATE.md](CPU_SWAP_GATE.md),
[FX68K_BENCH.md](FX68K_BENCH.md) et [REFERENCE_LADDER.md](REFERENCE_LADDER.md).

## Corrections amont des PR #50 à #52

Le passage de `bf98107f` à `c6fbb4ea`, le 28 novembre 2026, intègre trois corrections amont. Épingle courante et
mises à jour suivantes : [NEOST_VENDOR.md](../extern/moira/NEOST_VENDOR.md#import-pour-la-070).

- Une faute de bus sur un descripteur est consignée dans l’ATC. À la reprise,
  la faute porte sur l’adresse logique de l’accès. Vérifier les tests MMU
  68030/68040 de `Unit` et rejouer `RetryMoira030`/`RetryMoira040`.
  La recherche de table lancée par PTEST ou PLOAD relève d’un autre chemin.
  [PR #50](https://github.com/dirkwhoffmann/Moira/pull/50)
- La trame longue de faute de bus du 68020 conserve le tampon de sortie.
  Rejouer les tests de trame de `Unit` et `ExceptionUAE020`.
  [PR #51](https://github.com/dirkwhoffmann/Moira/pull/51)
- Le mot écarté d’un DBcc expiré est lu via le cache d’instructions sur le
  cœur 68020. Le montant de 13 cycles sur 68030 avec défaut de cache reste à
  modéliser en amont. Vérifier les suites `SequenceUAE020`/`SequenceUAE030`
  et le scénario `flow` de fx68k, qui couvre le chemin 68000 de NeoST.
  [PR #52](https://github.com/dirkwhoffmann/Moira/pull/52)

## Relevés du port sur le commit de code `ea55549d`

Campagnes du 28 novembre 2026 sur le pin initial `bf98107f`.
Les **26 tests CTest officiels** ont passé sur la copie NeoST à ce pin,
dont RandomMusashi, RandomUAE, RandomMAME, DasmMot et DasmMit.

Le binaire Release annonce NeoST 0.7.0. ST, Mega ST, STE et Mega STE
sélectionnent `M68000`. Les tests des modèles 68030 et 68040 s'exécutent
dans les bancs CPU de Moira.

| Contrôle | Résultat observé |
|---|---|
| Compatibilité 68000, profil MAME | 261 894 cas standard et 55 606 erreurs d'adresse conformes sur les registres, les cycles et le bus. |
| Reprise sur faute des 68030 et 68040 | 9 783 cas sur 68030 et 9 784 sur 68040 réussissent, selon le banc officiel `RetryMoira`. |
| Bus physique du 68000 | Au 2026-11-28, 37/48 variantes en accord cycle à cycle avec le RTL fx68k ; 34/48 sur la base. Les trois gains concernent les doubles fautes. Les 11 écarts de cette date sont les dix que [le banc fx68k](FX68K_BENCH.md#accords-et-écarts-du-cœur-nu--état-courant) liste encore, avec le décompte courant, plus `berr`, accordée le 2026-12-28 (`tests/reference/fx68k_bench.json`). |
| États et déterminisme | 16 empreintes reproductibles, puis 8 identiques après reprise à la trame 400. Le binaire parent relit son état v68 et le candidat le refuse. Un blit HOG suspend l'instruction pendant 5 trames et les deux exécutions se rejoignent ensuite. |
| Libretro | 35/35 contrôles réussis. Un second client rejoint l'hôte à la trame 500, charge son état et reproduit les 400 trames suivantes. |
| Web | Chrome 158 et Emscripten 6.0.8 passent les 99 contrôles, dont les huit démos, les sauvegardes, la reprise après exception et le repli sans JSPI. |
| CI | Les sept jobs applicables de [Tests](https://github.com/habib256/neost/actions/runs/46104418324) passent. La [matrice des artefacts](https://github.com/habib256/neost/actions/runs/46104937659) passe après relance isolée du job Windows : les huit ports Winsock du test NAT étaient indisponibles sur le premier runner. |

La base de comparaison `4bccff0f` contient 433 scénarios et 162 354
empreintes machine/CPU. Les 68 étalons fournissent 15 606 empreintes, les
29 parcours 27 644, les 294 démarrages de la collection 117 596 et les
42 sondes Mega STE 1 508. Aucun média absent. SHA-256 du JSON de référence
privé : `5bd25113b9116b0392e5686f700ef5cf3f207dba12e60c5b3ce5af10704b8df1`.

Le tag publié `0.6.5` (`b3ced823`) a été construit et mesuré séparément :
422 scénarios, 155 581 empreintes, aucun saut. Il contient 57 étalons, 29 parcours,
294 démarrages et 42 sondes Mega STE. Les onze étalons ajoutés sur `main` expliquent
les 433 scénarios utilisés pour l'import. SHA-256 du JSON historique privé :
`5a472b36c034c28bb69b2e4323e68a4fe3352ef89a6d6ea756f8127722632eff`.

### Verdict du comparatif avec le parent

Les paliers natifs `fast` et `full` passent, avec les 68 étalons pixel.
Le palier de jeux passe ses 28 parcours de compatibilité. Le diagnostic
facultatif du retour à gauche de Magic Pockets reproduit son écart historique
de 29,63 % à la trame 9 000.

| Suite | Scénarios de l'ancien cœur | Accord strict sur toutes les trames |
|---|---:|---:|
| Étalons | 68 | 52 |
| Parcours rejoués | 29 | 20 |
| Collection, trois machines | 294 | 239 |
| Sondes Mega STE | 42 | 42 |
| **Total** | **433** | **353** |

La porte stricte termine avec le code 1 sur 80 scénarios. Elle hache aussi
des données de débogage présentes dans l'état sérialisé. Dans 65 de ces
scénarios, la première divergence touche uniquement le hachage machine.
Un second passage a isolé le champ `Shifter::ColorWrite::pc` : ce PC indique
pour les journaux quelle instruction a écrit la palette. Sur `mfp_poll`,
l'écriture de la trame 240 a le même cycle (50 746), le même index (0)
et la même couleur. Le nouveau cœur indique le `CLR.W` auteur en `$1042` ;
l'ancien indiquait déjà l'instruction suivante en `$1046`.

Dans deux binaires diagnostiques construits séparément, seul ce champ de
provenance est mis à zéro dans le tampon temporaire de hachage. Les cycles,
index et couleurs demeurent dans la comparaison ; la production et les fichiers
d'état gardent leur représentation complète. Le témoin `mfp_poll` à la trame
241 produit le même fichier d'état à l'octet que son binaire de production
respectif. Les **36 207 points** des 65 scénarios ont été rejoués avec ce contrôle.
**48 scénarios concordent alors intégralement** et 1 041 points restent en écart
sur 17 scénarios. La référence stricte du parent est conservée.

Les 32 scénarios qui présentent une différence au-delà de ce PC de provenance
se répartissent ainsi ; le nombre compte les configurations et exemplaires de
disque, y compris les deux copies de Stardust.

| Nombre | Première différence expliquée |
|---:|---|
| 5 | Sonde RAM du TOS, décrément de registre et PC empilé lors d'une erreur de bus. |
| 12 | The Union Demo STX sur trois machines et trois disques Fuzion sur ces trois machines. Les sondes reproduisent les opcodes et leur phase de faute. |
| 3 | BERR en mode ST de DHS Just Musix et E605 ; lecture fautive de `MOVE.B -(A3),d8(A4,D3.W)` dans Lemmings sur Mega STE. |
| 7 | Durée et trames de faute au retour sur RTS/RTE dans Epic (trois machines), Blood Money (trois machines) et James Pond II (Mega STE). |
| 5 | PC et, selon la faute, file de prélecture au HALT, détaillés ci-dessous. |

Les sondes de groupe 0 de The Union Demo (`48D0 00FF`) et de Fuzion
(`22B8 0030`) confirment le PC empilé du candidat contre fx68k.
[E] Sondes ponctuelles sur fx68k @ `0602ee46`, traces absentes du dépôt (ni `tools/`, ni `tests/`, ni le banc fx68k) : les rejouer
en ajoutant ces deux opcodes à `prog_berr` (`tools/make_fx68k_programs.py`) donnerait un [D].
[A] Dio, STE réel, 18 mars 2013, Atari-Forum p228068 et p228069
(`extern/datasheets/atari-forum/33-Dio/p228068.txt:342-346` et `:302-306`,
`p228069.txt:302-306`) : sur erreur de bus, le PC empilé vaut début + 6 pour `48D0`
(masque `000F`) ; pour `22B8`, début + 4 quand la lecture de la source faute et
début + 6 quand l'écriture en `(A1)` faute. `tests/dio_ste_cases.inc` rejoue ces cases.
Du BERR à l'écriture du PC, on mesure 14 cycles sur les deux modèles et
10 sur l'ancien cœur nu. Jusqu'à la lecture du vecteur 2, les durées sont
de 42, 42 et 40 cycles. [E] Mêmes sondes, traces absentes du dépôt.
[F] Sur le silicium, ces sous-intervalles restent à mesurer : les tables de Dio ne
donnent qu'une durée totale, à un décalage constant près ; une capture d'AS, de BERR
et des strobes à l'analyseur logique sur un 68000 réel les trancherait. Pour Lemmings, le cycle fautif est **une lecture
d'octet** en FC5 sur la source prédécrémentée ; dans la sonde, l'adresse
est déplacée vers la fenêtre BERR du banc. Le PC empilé est `$1CEC` chez
fx68k et Moira 6, `$1CEA` chez le parent. [E] Sonde ponctuelle, trace absente du dépôt (`$1CEC` n'apparaît pas dans le banc fx68k).
[F] Aucune ligne `move.b` dans les tables de Dio : le même opcode fauté sur un 68000
réel trancherait. Les traces et la hiérarchie des
témoins figurent dans [le banc fx68k](FX68K_BENCH.md).

Le témoin du parcours `pacemaker_ste` à la trame 12 000 diffère du tag 0.6.5 de sept pixels sur la ligne 268 : évolution
vidéo antérieure au port, la base et Moira 6 rendant la même image. Empreintes, colonnes et
comparaison avec Hatari : [les cas tranchés](CASE_STUDIES.md#pacemaker-sur-ste--sept-pixels-de-la-ligne-268-entre-la-065-et-la-base-du-port-moira-6-2026-11-28).
Aucune mesure de cette scène sur STE réel.

#### Démarrage TOS : prédécrément et PC sur BERR

Dans la comparaison `4bccff0f` → Moira 6, la première différence des cinq scénarios
ci-dessous arrive dans la sonde des 4 Mo. Le TOS écrit `MOVE.W D2,-(A1)` à
`$41FFFE` et prend le vecteur 2. La trace (`NEOST_TRACE_CYC=1`, `--trace`,
`--regs --irq`) donne la même date d'entrée du gestionnaire avec les deux cœurs.
L'ancien A1 reste à `$420000`. Moira 6 conserve `$41FFFE`.

| Scénario | PC de l'écriture | Entrée du gestionnaire | Cycle bus |
|---|---|---|---:|
| `boot_tos205fr` | `$E0019A` | `$E001B6` | 145484 |
| `boot_tos206uk` | `$E0019C` | `$E001B8` | 398852 |
| `boot_tos104uk_megast`, `whatifgame` | `$FC0170` | `$FC018C` | 399708 |
| `replay/rainbow_islands_4mb` | `$FC0182` | `$FC019E` | 399732 |

À `$FC018C`, un arrêt `--break FC018C` sur Mega ST 4 Mo donne la trame de groupe
0 à `$7FF2`. Ses sept mots concordent sauf le PC, `$FC0172` sur le parent et
`$FC0174` sur le candidat.
Sonde nue, témoins et grades : [banc fx68k](FX68K_BENCH.md#démarrage-tos--prédécrément-et-pc-sur-berr).

#### Démonstrations STE démarrées sur ST : PC empilé sur BERR

Le corpus collection lance les deux disquettes sur ST/TOS 1.04. Just Musix 2
(disque 1) tente `MOVE.W #2,$FF8A20` à `$1C16` (blitter). E605 tente
`MOVEP.L D0,1(A0)` à `$4482` avec `A0=$FFFF8900` et faute à `$FF8901`
(son DMA). Ces registres ne répondent pas sur le ST émulé. Les deux démonstrations
finissent dans une suite de trames de groupe 0 provoquées par
`MOVEM.L D0/A3-A5,$68(A6)` à `$FC92FC`, en écriture vers la ROM `$FC0B72`.
Les traces horodatées des instructions et des registres autour du premier
écart concordent à l'octet.

- **Just Musix 2**, trame 140. Douze PC de trame en RAM ont le mot bas
  `$9302` sur le parent et `$9304` sur le candidat. Deux copies du
  même mot subsistent dans l'historique du bus vidéo. La pile descend jusque
  dans la table des vecteurs. À la trame 148 (échantillon 150 dans la porte),
  `TRAP #1` à `$02FC0B50` lit le vecteur GEMDOS à `$84`, écrasé par le mot
  bas du PC de la faute puis par le début de la trame suivante. Les deux cœurs
  reprennent au même cycle 23550504, respectivement à `$930209FC` et
  `$930409FC`. Les états à la trame 151 confirment le vecteur corrompu. À ce
  point, le parent est en double faute et le candidat exécute encore des
  `ORI.B #0,D0`. À 180 les deux sont arrêtés, le parent avec
  `PC=$92830, SSP=$FFFFFFFA` et le candidat avec
  `PC=$9282C, SSP=$FFFFFFF8`. L'écart durable d'empreinte CPU suit donc
  l'usage par l'invité du PC empilé sur la faute MOVEM.
- **E605**, premier écart à la trame 1118, relevé à 1120. La RAM conserve
  52 mots bas de PC de trame `$9302` → `$9304` et le PC du premier
  BERR sur MOVEP à `$5F2` (`$4486` → `$4484`). L'historique du bus vidéo
  conserve le mot `$9302` → `$9304` et les sept écritures d'une trame à
  +4 cycles chacune. Cette datation correspond au début de trame BERR
  de Moira 6 observé au banc.

Sondes nues, témoins et grades : [banc fx68k](FX68K_BENCH.md#démonstrations-ste-démarrées-sur-st--pc-empilé-sur-berr).

### Débit sur le poste macOS arm64

Comparaison entre `4bccff0f` et `143b2774` en Release, avec le même compilateur,
sans libretro, sur les mêmes médias vérifiés par SHA-256. Pour chaque charge de
`run_perfbench.py`, cinq paires de 600 trames ont alterné l'ordre des binaires.
Le temps CPU est la somme utilisateur + système du processus headless.

| Charge | Variation médiane du temps CPU | Plage sur cinq paires | Variation médiane du temps écoulé |
|---|---:|---:|---:|
| Boot EmuTOS | +1,3 % | −0,8 à +2,8 % | +1,1 % |
| Blitter STE | +0,7 % | −2,4 à +9,6 % | +1,8 % |
| Lecture du MFP | +5,1 % | +0,6 à +7,9 % | +2,4 % |

Dans la passe séparée `--budget --json`, la charge la plus lente du candidat
atteint 360,9 trames/s à 50 Hz (7,22 fois le temps réel). Le parent atteint
422,9 trames/s sur cette charge. Le poste exécutait d'autres travaux. Sur le
boot, le ratio de temps écoulé candidat/parent varie de 0,96 à 1,47 selon la
paire. Ces débits muraux décrivent ce poste pendant la mesure.

### Retours d'exception dans la collection

- **Blood Money, ST, STE et Mega STE**. Le premier écart temporel apparaît
  après `RTS` à `$002D80`, sur le retour à une adresse impaire.
  L'entrée dans le gestionnaire du vecteur 3 (`$0051D8`) passe de 68 à
  72 cycles bus dans les trois machines. Sur STE, la première différence
  de registre survient plus tard à la lecture du statut ACIA en `$FFFC00`.
  Une sonde nue (`MOVE.L #$1235,-(A7)`, `RTS`, vecteur 3 en `$1100`)
  mesure du dernier mot lu sur la pile à la première lecture du vecteur
  44 cycles sur fx68k, 42 sur l'ancien Moira et 44 sur Moira 6.
  Du dernier mot lu au premier mot de trame écrit, les durées sont
  respectivement 16, 12 et 14 cycles. [F] La date du premier strobe reste
  une question ouverte sur le matériel : une capture d'AS, UDS et LDS à
  l'analyseur logique sur un 68000 réel la trancherait.
- **James Pond II, Mega STE**. Le premier écart suit le `RTE` du TOS en
  `$E036BE`. Les trois lectures de pile ont lieu aux mêmes cycles. Entre
  la dernière (`$2E01EC`) et le premier mot du vecteur 3, il s'écoule 44
  cycles bus sur le parent et 48 sur le candidat. Après l'interruption HBL
  de niveau 2, le premier opcode de son gestionnaire (`$E00BF0`) accuse
  12 cycles d'écart. Le témoin RTE sur cœur nu est détaillé dans
  [le banc fx68k](FX68K_BENCH.md) ; les relevés d'Epic suivent.
- **Epic, disque 2 seul**. Dans la collection automatisée, le disque 2 d'Epic lancé seul prend un BERR
  à `$520761` en exécutant `MOVE.B -(A3),(A2)+` à `$392`. Le gestionnaire à
  `$140` exécute un RTE direct. Ce RTE lit les six premiers octets de la trame
  de groupe 0 comme SR et PC, et prend donc l'adresse fautive impaire pour PC.
  Le vecteur 3 revient lui aussi à `$140`. Les valeurs des registres concordent à
  l'entrée de chaque boucle, mais celle-ci prend 72 cycles sur le parent et
  76 sur le candidat. La première empreinte différente arrive à la trame 768
  en ST et à 701 en Mega STE.
  Sonde nue RTE, témoins et grades : [banc fx68k](FX68K_BENCH.md#epic-disque-2-seul--retour-sur-une-adresse-impaire).

### Doubles fautes déjà présentes dans les deux cœurs

Le démarrage des deux copies de Stardust sur ST, de Pacemaker sur ST et
de Faster Atari STE et de Nitro sur Mega STE aboutit au même HALT dans les deux
versions. Les traces concordent sur chaque instruction exécutée et sur
ses registres jusqu'au `MOVE.L A3,-(A7)` fautif. Le décodage des états v68
et v69 à HALT reproduit leurs empreintes CPU respectives.

| Scénario | PC au HALT, parent → candidat | IRC / IRD, parent → candidat | Horloge bus commune |
|---|---|---|---:|
| Stardust sur ST, deux copies | `FC9376 → FC9374` | `4CED / 3F00` dans les deux | 293 136 040 |
| Pacemaker sur ST | `FC9376 → FC9374` | `4CED / 3F00 → 3F00 / 2F0B` | 224 279 464 |
| Faster Atari STE sur Mega STE | `E0FBBC → E0FBBA` | `4CED / 3F00 → 3F00 / 2F0B` | 482 291 624 |
| Nitro sur Mega STE (trame 1 042) | `E0FBBC → E0FBBA` | `4CED / 3F00 → 3F00 / 2F0B` | 166 907 816 |

Tous les autres champs de l'empreinte CPU concordent, y compris le registre
d'état et les pointeurs de pile. Moira 6 conserve l'adresse de l'instruction
fautive. Pour Pacemaker, Faster Atari STE et Nitro, l'erreur de bus sur le premier mot
interrompt l'écriture avant le transfert dans IRD. [F] Les valeurs internes de
la file à HALT n'ont pas été relevées sur un 68000 physique : IRC et IRD ne sortent
sur aucune broche ; à défaut de mesure, un second RTL indépendant de fx68k resterait un témoin [D].

## Fautes de groupe 0 : écarts de l'ancien cœur au banc fx68k (2026-11-10)

État de l'ancien cœur (0.6, avant Moira officiel) au banc fx68k du 2026-11-10 : cinq programmes de faute (`berr`, `double_fault`, `double_fault_trap`, `double_fault_addr`, `double_fault_vec`), aucun en accord. `moira::BusError` portait alors la trame que construisait NeoST (`Cpu68k.cpp`, `raiseBusError`). Dans le tableau, « Moira » désigne cet ancien cœur. État courant et arbitrages : [banc fx68k](FX68K_BENCH.md#fautes-de-groupe-0--état-courant).

Les cinq finissent sur `halt` des deux côtés, sauf `double_fault_addr` chez Moira (ci-dessous).
Écarts, du plus au moins témoigné. Hatari @ `f0736b24` (`cpuemu_13.c` généré, `newcpu.c`) est
indépendant de fx68k : deux témoins de grade D qui s'accordent contre Moira pèsent plus qu'un.

| Écart | fx68k | Moira | Autres témoins |
|---|---|---|---|
| Pile impaire à l'empilement d'un TRAP | erreur d'adresse, puis double faute : `halt` | trame écrite à l'adresse arrondie (`writeStackFrame0000` : `& ~1`), gestionnaire exécuté ; `halt` plus tard, sur le RTE | Hatari `newcpu.c:3088` et `exception3_notinstruction` : erreur d'adresse, puis `halt`. [B] M68000UM § 6.3.9 : une erreur d'adresse pendant le traitement d'une erreur de bus ou d'adresse arrête le processeur. |
| An après une faute sur `(An)+` ou `-(An)` | incrément ou décrément faits ($E00102, $E000FE) | An inchangé ($E00100) | Hatari `op_3018_13_ff` : `m68k_areg += 2` avant `exception2_read`. |
| PC empilé, faute sur `(An)+`, `add.w Dn,(An)`, `move.l -(An),-(An)` | instruction + 2 de plus que Moira | — | Hatari `op_3018_13_ff` : `m68k_incpci(2)` avant la faute. Les modes absolus concordent. |
| PC empilé, faute au préfetch après JMP | près du JMP (`$114C`) | la cible (`$E00200`) | Hatari `op_4ef9_13_ff` : `pcoffset = (oldpc − srca) + 2`, près du JMP. |
| Entrée de l'exception | 14 cycles de l'AS fautif à la première écriture de trame, puis 4 avant le vecteur | 10, puis 6 : 2 cycles de moins au total | Non confronté. Moira abandonne le `SYNC(2)` de fin du cycle fautif (`MoiraDataflow_cpp.h`). Dans NeoST sur STE, le chien de garde du GSTMCU (60 cycles) précède de toute façon la faute. TAS : 15 contre 10. |
| SP de la trame de bus error quand l'empilement d'un TRAP faute | SP d'avant le TRAP (première écriture à `$E000FE`) | SP déjà décrémenté de 6 (`$E000F8`) | Hatari comme Moira (`m68k_areg(7) -= 3*2` avant les écritures). Sans effet visible : la machine s'arrête. |

Conclusion du 2026-11-10, antérieure au port ; depuis, quatre des cinq programmes s'accordent et seul
`double_fault_addr` diverge encore ([banc fx68k](FX68K_BENCH.md#fautes-de-groupe-0--état-courant)).
**Rien n'est porté** : un écart soutenu par le seul RTL ne suffit pas à patcher le cœur
(`TODO.md` § 9). Aucun titre connu ne dépend de ces cas ; ce sont des **questions ouvertes
sur le cœur de la 0.7.0**, que le banc rejoue telles quelles. Un titre qui récupère d'une bus error en relisant An ou le PC empilé (protection,
sondage de mémoire) serait le premier à les révéler.
