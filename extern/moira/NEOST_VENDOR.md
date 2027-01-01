# Moira — copie vendorisée (fork NeoST)

Ce dossier n'est **plus un sous-module Git**. C'est une copie versionnée
directement dans le dépôt NeoST (« vendorisée ») du cœur 68000 cycle-exact
[Moira](https://github.com/dirkwhoffmann/Moira) de Dirk W. Hoffmann (licence MIT,
cf. `LICENSE`).

**Ce que contient ce fichier.** Épingle courante : `990e3d57` (2026-12-11), celle de
`tools/run_moira_runner.sh`. D'abord le journal des mises à jour amont, de la plus récente à
la plus ancienne : méthode de fusion, conflits, état sérialisé et contrôles de chacune.
Ensuite les patches et adaptations de NeoST, une section par sujet (68030, 68000, STOP, IACK,
watchpoints, opcodes GEMDOS, caches), avec la source gradée et la garde de chacun, et
l'histoire de la vendorisation (pin d'origine, banc `Runner`). Deux analyses sorties du
`TODO.md` § 9 y sont rangées : les crochets amont (sous la mise à jour `57a7035f`) et la
sérialisation amont (sous « Sauvegarde des caches du 68030 »). La liste courte des patches à
reconfronter à chaque import est dans
[la porte du cœur](../../docs/CPU_SWAP_GATE.md#patches-de-neost-à-vérifier-à-chaque-import).

## Import pour la 0.7.0

L'arbre de départ de cet import est le [Moira 6.0b1 officiel de Dirk W.
Hoffmann](https://github.com/dirkwhoffmann/Moira/tree/c6fbb4eaaaf831ce1f4b11a7b13442e67fa42d00/Moira),
commit `c6fbb4eaaaf831ce1f4b11a7b13442e67fa42d00`. Le dépôt contient le cœur
et sa licence MIT. Les bancs tiers de l'amont se construisent séparément.

### Mise à jour amont du 2026-12-11 — `990e3d57`

Épingle courante : [`990e3d574a12bfed5d8c8a7868ca9afb371a2824`](https://github.com/dirkwhoffmann/Moira/commit/990e3d574a12bfed5d8c8a7868ca9afb371a2824).
Les cinq correctifs 68030 portés par NeoST sont intégrés dans Moira : comparaisons
(#63), appels et retours (#64), inhibition du cache par TT0/TT1 lorsque la pagination
est coupée (#65), allocation sur écriture partielle (#66) et cycles de MOVEP (#67).
Les adaptations NeoST du bus et de la prélecture à la cible des appels sont conservées.
Les cinq tests amont passent sur le cœur intégré (260 assertions). Dans la suite `Unit`,
199 cas sur 200 passent. Le sous-cas « 68030 pipe stages » reproduit les deux écarts
décrits dans la mise à jour du 6 décembre.

Contrôle du 2026-12-11 (épingle `990e3d57`, PR #63 à #67) : les empreintes CPU, machine
et état complet concordent avec le binaire précédent toutes les 20 trames pendant
200 trames sur ST (TOS 1.04 FR), TT (3.06 UK) et Falcon (4.04).

### Mise à jour amont du 2026-12-09 : `6fe85982` → `8668f3d8`

Épingle du 9 décembre : master amont `8668f3d831be3c7c23f50ccbc20e929adcc9eadd` (fusion de la
PR #62). Quatre commits : les PR #61 (« 68040: a faulted write does not restart the
instruction ») et #62 (« MMU: a misaligned operand that crosses a page is translated page by
page »), versions amont des deux patches locaux du 2026-12-09. Dix fichiers de `Moira/`,
fusion à trois voies par `git merge-file` (base = amont à `6fe85982`, ours = copie NeoST
d'avant les deux patches, `2d238cee^`), sans conflit. **Les deux patches locaux sont retirés**,
ainsi que le correctif `ci` ajouté le matin même (`e5e1c463`) : le code amont pose `ci` par le
`translate` du premier morceau, qui l'initialise avant toute faute.

Ce que l'amont fait autrement que la copie locale :

- écritures gardées du 68040 (`WriteBacks`, `holdWriteBack`, `takePendingWriteBacks`) : le
  défaut est pris à la frontière d'instruction suivante par `checkForIrq`, et non à la fin du
  gestionnaire ; une trace en attente passe dans le bit CT du SSW et reprend au RTE
  ([B] MC68040UM § 8.4.6.2) ; une faute pendant l'empilement de la trame est une double faute ;
- accès à cheval (`crossesPage`, `translateAcrossPages`, `readAcrossPages`,
  `writeAcrossPages`) : la frontière est celle de la **page réelle** (`mmu.pageMask()`), et non
  tout bloc de 256 octets ; l'accès est découpé en cycles mot et octet alignés
  ([B] MC68040UM § 7.3) au lieu de cycles octet.

**Adaptation NeoST.** Les quatre appels `watchpointMatches` des chemins à cheval reçoivent le
type d'accès des watchpoints typés (section « Watchpoints de plage typés ») :
`watchAccessRead()` en lecture, `WatchAccess::WRITE` en écriture. [F] Ces chemins ne font pas
avancer l'horloge (pas de `SYNC` après `read8`/`read16`, contrairement aux autres accès du
fichier) : laissé tel quel pour suivre l'amont, à proposer à Dirk s'il compte.

**État interne nouveau, sérialisé.** `writeBacks` (nombre, puis adresse, SSW et donnée de
chaque tampon) vit entre la fin d'une instruction et l'itération suivante d'`execute()` :
une sauvegarde peut le contenir. `serialize040` (`src/core/Cpu68k.cpp`) le reprend, avec les
champs de `Moira::serialize` ; format d'état **v90**.

Vérifications du 2026-12-09 : A/B `--arch-hash-every 50 --state-hash-every 50` contre le
binaire d'avant les patches locaux (`2d238cee^`, épingle `6fe85982`) sur ST, STE, Mega STE
(EmuTOS, démos étalons), ST sous TOS 1.04, TT (EmuTOS 512 Ko, TOS 3.06) et Falcon (EmuTOS
512 Ko, TOS 4.04) : empreintes d'architecture identiques partout, empreintes d'état identiques
à l'octet une fois le numéro de format neutralisé. Contre `main` à `e5e1c463`, le TT et le
Falcon divergeaient dès la trame 50 : la copie locale prenait le chemin octet par octet pour
tout accès franchissant un bloc de 256 octets, même dans une grande page. `run_falcon040.py`
passe ; `run_linux.py all --check` et `all --net --check` (SSH) passent sur le Falcon030, le
Falcon à 68040 et le TT030. `tools/run_moira_runner.sh` était épinglé à `8668f3d8`.
La porte CPU, enregistrée avec le binaire d'avant la mise à jour (`e5e1c463`), est en accord
sur 436 scénarios (70 étalons, 30 parcours, 294 scénarios de collection, 42 sondes Mega STE) ;
le palier `full` est vert, médias privés compris.

### Mise à jour amont du 2026-12-08 : `b0c0c0f7` → `6fe85982`

Épingle de cette mise à jour : master amont `6fe859828f40fcc7d307d731ef4028fa2eb94edb`
(« Improved 68040 MMU performance »). Cinq commits, trois fichiers de `Moira/` :

- `MMU/MMU040.cpp` et `MMU/MMU040.h` (`6fe8598`) : les ATC du 68040 deviennent des caches
  à 16 ensembles de 4 voies ([B] MC68040UM § 3.3), le succès d'ATC est traité en ligne, le
  reste par `translateSlow`. Les deux fichiers étaient identiques à l'amont : repris tels
  quels.
- `MoiraExec_cpp.h` (`9518a44`, « Fixed CHK instruction timing ») : le 68010 prend aussi la
  branche de dépassement de CHK. Fusion à trois voies par `git merge-file`, sans conflit.
  Le 68000 et le 68030 de NeoST gardent leur chemin : la condition ne change que pour un
  68010, que NeoST n'instancie pas.

**État interne nouveau, sérialisé.** Chaque ATC reçoit un compteur de remplacement de
2 bits (`icounter`, `dcounter`) et ses entrées perdent le bit `history`. `serialize040`
(`src/core/Cpu68k.cpp`) suit : les deux compteurs entrent dans l'état, bornés à 3 au
chargement, et le bit d'historique en sort. Le format d'état passe à **v89** ; un état v88
se reprend avec le binaire qui l'a créé. Seuls les états d'un Falcon à 68040 changent de
contenu, mais la version est commune à toutes les machines.

Aucun patch local ajouté ni retiré.

Vérifications du 2026-12-08. La porte CPU compare à `7b31c5fd`, médias privés compris,
et retrouve les mêmes empreintes pour les 436 scénarios : 70 étalons, 30 parcours de jeu,
294 scénarios de collection et 42 sondes Mega STE. `run_falcon040.py` passe, reprise
d'état MMU actif comprise ; le palier `full` est vert (93 étapes) et le palier `fast`
refuse un état v88. Le banc Moira réussit six suites sur sept, comme à l'épingle
précédente : dans `Unit` (191 cas sur 192), seul le sous-cas « 68030 pipe stages » échoue,
sur les deux mêmes assertions. `tools/run_moira_runner.sh` suit la restructuration amont
(`Musashi/` → `Adapters/Musashi`, `Tests/Facade` → `Tests/Adapters`).

### Mise à jour amont du 2026-12-06 : `5011f37f` → `b0c0c0f7`

Épingle de cette mise à jour : master amont `b0c0c0f78a0e17f547f177ab706cda1ea4b06110`.
La [PR #59](https://github.com/dirkwhoffmann/Moira/pull/59) correspond au code MMU
déjà embarqué. La [PR #60](https://github.com/dirkwhoffmann/Moira/pull/60) termine
l'instruction reprise dans `execRte` avant la prochaine frontière d'interruption,
de trace ou du débogueur. Le format v88 reste inchangé. Le chemin lent de NeoST
traite encore une complétion déjà en attente entre RTE et l'instruction reprise
dans un état v88 créé avant cet import.

La porte CPU compare à `6e92dd9d` et retrouve les mêmes empreintes pour les 70
étalons et les 42 sondes Mega STE. Un état v88 enregistré avec l'ancien binaire
entre RTE et la reprise donne la même donnée et une seule exception de trace
après rechargement. Le banc Moira réussit six suites sur sept. Dans `Unit`, le
sous-cas « 68030 pipe stages » de `MmuExecTests.cpp` échoue sur le mot d'étage B
et le MMUSR (`$4E71` et `$0400` au lieu de `$0000` et `$8400`). Le même
test relinké avec les objets Moira du parent donne les deux mêmes écarts.
L'amont utilise `mmu.translate()` en construisant la trame. Ce nouvel accès
au descripteur de la page de code `$2000` déclenche la faute injectée et l'inscrit
dans l'ATC. Avec `mmu.peek()`, la lecture de désassemblage de ce test retourne
le descripteur et le mot `$4E71` sans cette faute ni entrée d'ATC. Un essai
isolé remplaçant seulement `peek` par `translate` rétablit les sept assertions
du sous-cas. La chronologie du véritable 68030 reste à mesurer.

### Mise à jour amont du 2026-12-03 : `57a7035f` → `5011f37f`

Épingle de cette mise à jour : master amont
`5011f37ff0208e9d067494648c702f2d50cda5f1` (« Merge pull request #58 »). Deux
commits, cinq fichiers de `Moira/` : **[PR #58](https://github.com/dirkwhoffmann/Moira/pull/58)**
(`22ab31b`). Le MMU du 68030 compte les deux cycles d'une lecture-modification-écriture
(CAS, CAS2, TAS) comme une écriture, pour la protection et pour le bit M ([B] MC68030UM
§ 9.5.1.1) ; un registre TT sans RWM ne les rend pas transparents ([B] § 9.3) ; la
lecture d'un cycle RMC manque toujours le cache de données ([B] § 7.3.3).

Fusion à trois voies par `git merge-file`, aucun conflit. `MMU.h`, `MMU030.h` et
`MoiraExecMMU_cpp.h` restent identiques à l'amont. Aucun état interne nouveau :
`rmwCycle` (PR #56) sert de paramètre à `MMU030::translate` et reste transitoire.

**Régression de la PR #58, corrigée localement** (`Moira::translate`, `MoiraExecMMU_cpp.h`,
[PR amont #59](https://github.com/dirkwhoffmann/Moira/pull/59)). La marque RMC couvre toute l'instruction : les lectures
d'instruction de CAS, CAS2 et TAS étaient traduites comme des écritures (erreur de bus sur une
page de code protégée, bit M de la page de code, registre TT sans RWM ignoré). Sur Falcon,
`TAS (A5)` en $E12BCC (TOS 4.04) posait le bit M du descripteur de la page de ROM ($7F8).
[B] MC68030UM § 7.3.3 p. 7-43 : RMC couvre la séquence lecture-modification-écriture de
l'opérande. La marque ne va au MMU que hors de l'espace programme ; la RAM du Falcon
redevient celle d'avant la #58 (TOS 4.02 et 4.04, 400 trames).

### Mise à jour amont du 2026-11-30 (2) : `67e7a468` → `57a7035f`

Épingle de cette mise à jour : master amont
`57a7035fe345e4d4397d7650d0569900fd513efc` (« Merge pull request #56 »). Quatorze
commits, 22 fichiers de `Moira/` dont deux nouveaux :

- sérialiseurs du FPU, de la PMMU et des caches (`1713d64`) ; interface d'états
  amont (`1805397`) : `Moira::serialize(A&)`, `copyState`, `checksum`, `clearState`,
  nouveaux `MoiraSerialization.h` (archives `ByteWriter`, `ByteReader`,
  `Checksummer`) et `MoiraSerialize_cpp.h`, inclus en fin de `Moira.h` ;
  `Cache::copyContents`/`serializeContents` remplacés par `clear`/`serialize` ;
- délégués par défaut `acceptsTasWrite` (`df622d4`), `handleIllegal`, `handleTrap`
  (`633eb51`), `ciin` (entrée CIIN du 68030, consultée sur un défaut de cache ; surchargé
  par NeoST pour le TT le 2026-12-04, sans patch du cœur), et
  `didChangePC` sous l'option `MOIRA_NOTIFY_PC` (`a29c093`, faux par défaut) ;
- 68EC030 : instructions PMMU décodées sans traduction, comme UAE ;
- **[PR #55](https://github.com/dirkwhoffmann/Moira/pull/55)** (`92abcb4`, fusion
  `b4ef10c`) : adresse de faute LOGIQUE du 68030 ;
- **[PR #56](https://github.com/dirkwhoffmann/Moira/pull/56)** (`bd510e0`, fusion
  `57a7035`) : trame de bus error autoportante du 68030 et bit RM ;
- façade Musashi (`Musashi/`, `Tests/Facade/`, hors de `Moira/`, non vendorisée),
  documentation, cible Xcode, nettoyage (`39a1d61` : un commentaire de
  `MoiraInterface.h` dans `Moira/`).

Méthode, celle de la mise à jour précédente : fusion à trois voies fichier par
fichier par `git merge-file` (base = amont à `67e7a468`, leur = amont à `57a7035f`,
nôtre = cette copie) ; les deux fichiers nouveaux sont ajoutés tels quels. Quatorze
fichiers sans conflit, six avec conflit (neuf blocs) :

| Fichier | Conflit | Résolution |
|---|---|---|
| `MoiraTypes.h`, `Moira.h`, `MoiraExceptions_cpp.h`, `MoiraExec_cpp.h` (RTE, deux blocs) | commentaires `NEOST :` du patch de la trame autoportante contre le texte de la PR #56 | texte amont |
| `MoiraDataflow_cpp.h`, `completeBusError` | patch NeoST de l'adresse logique contre le texte de la PR #55 (même calcul) | texte amont |
| `Moira.cpp`, `reset<C>()` | reset gardé (`try` → `halt()`, `SYNC(C == Core::C68000 ? 4 : 2)`) contre l'appel `didChangePC` ajouté avant le remplissage de la file | forme NeoST, l'appel amont ajouté dans le `try` |
| `MoiraExec_cpp.h`, `execIllegal` | `illegalOpcodeHook` (GEMDOS hôte) contre `handleIllegal` au même endroit | les deux, NeoST d'abord : `illegalOpcodeHook` consomme l'opcode comme un NOP, puis le délégué amont (défaut `false`, non surchargé) |
| `MoiraExec_cpp.h`, `execTasEa` (68000) | verrou TAS (`setBusLock` et `try`/`catch`) contre `acceptsTasWrite` | les deux : l'écriture filtrée par `acceptsTasWrite` (défaut `true`, non surchargé) reste sous le verrou |

**Patches locaux disparus, intégrés par l'amont** (PR #55 et #56 fusionnées le
2026-11-30) : l'adresse de faute logique du 68030 et la trame de bus error
autoportante avec le bit RM (`DataCycle` réduit, `rmwCycle`/`RmwGuard`, mot interne
SP+$14 en deux mots, `writeStackFrame1010/1011(…, internal)`, `rmwCycle = false` au
reset et dans `clearState()`). `MoiraExceptions.h`, `MoiraExecMMU_cpp.h` et
`MoiraTypes.h` redeviennent identiques à l'amont ; les commentaires `NEOST :` de ces
deux patches sont partis avec eux.

Fidélité. `diff -ru` amont `57a7035f` → cette copie : 13 fichiers, +573/−86
(contre 16 fichiers, +672/−114 pour l'ancienne copie face à `67e7a468`). Comparé
ligne à ligne, le second diff ne perd que les lignes des PR #55 et #56 ; il ne gagne
que deux déplacements, l'appel `didChangePC` entré dans le `try` du reset gardé et
le test `acceptsTasWrite` entré sous le verrou TAS. Tous les autres hunks, donc tous
les patches documentés plus bas, sont repris à l'identique. Le staging CMake
(`build/generated/moira`, `GLOB_RECURSE`) recopie les deux nouveaux en-têtes
(`diff -r` : ne diffèrent que les fichiers non `.h`/`.cpp`).

Nouvel état interne de l'amont. Seul champ ajouté : `rmwCycle` (PR #56), transitoire
(faux entre deux instructions, garde RAII), hors état NeoST comme avant. Le
sérialiseur amont, pris pour témoin, transfère : horloge, registres, file (EDB, IRC,
IRD), budget, IPL, NMI, FC, tampons, drapeaux hors débogueur, `restart`, `dataCycle`,
caches, PMMU 030 et 040, 68882. Le format NeoST v71 couvre tout cela sauf trois
champs, antérieurs à `67e7a468` et inertes sur les modèles de NeoST : `loopModeDelay`
(mode boucle du 68010), `fpu.unimp` (trame FPSP du 68040) et la PMMU du 68040. Le
format reste v71. Garde : `Cpu68k::coreChecksum()` (= `Moira::checksum`) et le test
« Moira amont — checksum témoin » de `neost-selftest` : une machine qui a divergé
puis rechargé l'état d'une autre rend le même checksum (ST ; TT à l'entrée du
gestionnaire de bus error et avec une complétion en attente, caches, PMMU et 68882
actifs). NeoST garde sa propre sérialisation (`TODO.md` § 9).

Contrôle, binaire de `e0182bbb` contre binaire fusionné, mêmes options :
`--arch-hash-every 10` identique (`machine` et `cpu`) sur 600 trames (EmuTOS 192 et
256 Ko, TOS 1.04 FR, TOS 2.06 Mega STE) et 3 000 trames (TT, TOS 3.06 UK et DE) ;
sondes `--probe-every 10 --hash-ram 0:400000` identiques sur Falcon (TOS 4.04,
`--mem 4m`, 3 000 trames) ; `--state-hash-every` identique sur TT (TOS 3.06 UK,
3 000 trames) et ST (TOS 1.04, 600 trames) ; `--save-state-test` et `--rewind-test`
verts sur TT et ST. `tools/run_moira_runner.sh` à la nouvelle épingle, sans
adaptation : Unit (184 cas, dont `BusErrorTests` et `MmuExecTests` des PR #55 et
#56, `HookTests`, `SerializationTests`), UnitFast, Smoke, SequenceUAE020/030,
RetryMoira030/040 verts.

#### Crochets amont à la place de patches locaux — analyse à l'épingle `57a7035f`

Analyse sortie du `TODO.md` § 9 (item *Crochets amont à la place de patches locaux*,
P3 ⭘, cœur, toujours ouvert là-bas). Elle date de l'épingle `57a7035f` et reste à relire
contre l'épingle courante `990e3d57`.

L'épingle `57a7035f` ajoute des délégués que NeoST ne surchargeait pas encore (mise à
jour sans refonte de l'adaptateur).

- **Remplaçable** : `illegalOpcodeHook` (patch `MoiraInterface.h` + `execIllegal`) par une
  surcharge de `handleIllegal(opcode, pc)`, appelé au même point, qui fait le même
  `prefetch<C, POLL>()` quand `pc` ne change pas. L'amont l'appelle aussi pour BKPT sur
  68010 et suivants : $4848-$484F n'est pas un opcode GEMDOS, la surcharge y rendrait
  `false`.
- **Observateur de TRAP** (`willExecute(TRAP)`, délégué amont, pas un patch) :
  `handleTrap` rendant `false` le servirait 4 cycles plus tôt, sans gain.
- **Non remplaçables** : le verrou TAS (`setBusLock`, arbitrage du blitter) —
  `acceptsTasWrite` supprime l'écriture (Mega Drive), il ne tient pas le bus ;
  `MOIRA_NOTIFY_PC`/`didChangePC` ne recoupe aucun patch (ni `pcRelData`, ni la carte de
  chaleur).
- **Nouveau, sans patch à retirer** (texte du 2026-11-30) : `ciin` (entrée CIIN du 68030)
  pour les E/S du TT et du Falcon, aujourd'hui cachables sauf TT0/TT1 ou page PMMU à CI ;
  brochage à prendre dans les schémas TT/Falcon (`tools/setup_silicon_refs.sh`), [F] tant
  qu'il n'est pas lu. **Phrase périmée** : `ciin` est surchargé depuis le 2026-12-04
  (`src/core/Cpu68k.cpp`).

Chaque bascule passe par la porte (`TODO.md` § 2, [porte du cœur](../../docs/CPU_SWAP_GATE.md))
et `tools/run_moira_runner.sh`.

### Mise à jour amont du 2026-11-30 : `c6fbb4ea` → `67e7a468`

Épingle d'alors : master amont
`67e7a468b2b63ab66fcd85a89672f00b8766021e`. Sept commits, dix fichiers de
`Moira/` : adresse de faute logique du 68040 (PR #53), fusion depuis vAmiga,
cycle de donnée fautif complété par le gestionnaire sur 68030
(`DataCycle`, `completesDataCycle`, MC68030UM § 8.2.1), nettoyages.

Méthode : fusion à trois voies fichier par fichier (base = amont au pin,
leur = amont à `67e7a468`, nôtre = cette copie). Neuf fichiers sans conflit.
Un conflit, dans `execMovemEaRg` (`MoiraExec_cpp.h`) : l'amont nomme désormais
`readAhead` la lecture anticipée du MOVEM long et supprime, quand elle a lieu,
la lecture excédentaire de fin. NeoST garde sur 68000 la lecture excédentaire
APRÈS les transferts ([D] fx68k @ 0602ee46) : `readAhead` exclut `Core::C68000`,
ce qui laisse le 68000 identique à l'import 0.7.0 et applique la forme amont
aux autres cœurs.

Contrôle : `--state-hash-every` (état complet, internes du 68030 compris)
identique avant/après sur TT (TOS 3.06 UK et DE, 5 000 trames), ST (EmuTOS 192,
TOS 1.04), STE (EmuTOS 256) et Mega STE (TOS 2.06), sondes RAM identiques sur
Falcon (TOS 4.04) ; porte `tools/cpu_swap_gate.py` rejouée. `--arch-hash-every`
ne suffit pas sur 68030 : il ne contient ni caches, ni PMMU, ni `restart`, ni
`dataCycle`.

Suites de la mise à jour (chasse du 2026-11-30) :

- **`dataCycle` sauvegardé (format v70).** Le nouvel état amont `DataCycle`
  n'entrait pas dans l'état : une sauvegarde prise entre la bus error et le RTE
  du gestionnaire se rechargeait avec une bus error de plus. `serialize030`
  (`src/core/Cpu68k.cpp`) le sérialise ; un état v69 est refusé comme toute autre
  version. Garde : `neost-selftest`, « 68030 — cycle de donnée fautif complété »
  (lecture et écriture, rechargé après reset, dans la machine vivante, dans une
  machine neuve).
- **Adresse de faute logique sur 68030** (`MoiraDataflow_cpp.h`,
  `completeBusError`, branche 030) — patch NeoST, **signalé à l'amont** le
  2026-11-30 ([issue #54](https://github.com/dirkwhoffmann/Moira/issues/54)),
  **intégré par l'amont** le même jour (PR #55, épingle `57a7035f` : le patch
  local a disparu). La
  branche 030 laissait dans la trame l'adresse que l'hôte passe à `BusError(addr)`,
  physique ; `completesDataCycle` compare l'adresse logique de l'accès : sous
  traduction PMMU, la complétion par DF effacé n'avait jamais lieu (17 bus errors
  au lieu d'une) et la trame empilait $01000800 pour un accès à $11000800. La
  trame porte désormais l'adresse logique, décalage du cycle fautif compris (les
  bits bas, qu'une page de 256 octets au moins ne traduit pas). [B] Motorola,
  MC68030 User's Manual, 3e éd. (1990), § 8.2.2 p. 8-30 (`extern/datasheets`,
  sha256 `ec2a2e6c…f08d185d`) : le gestionnaire écrit la donnée « to the location
  indicated by the data fault address in the address space defined by the SSW ».
  Effet mesuré sans PMMU : seul l'octet de poids fort d'une adresse de faute
  empilée change quand le TOS sonde une E/S par son adresse haute ($FFFFFA40 au
  lieu de $00FFFA40 sur TT, $FFFF8E09 au lieu de $00FF8E09 sur Falcon) ; aucun
  gestionnaire ne la relit (registres, écran et état identiques ensuite). Garde :
  `neost-selftest`, cas PMMU du même test. L'amont à `67e7a468` fixait l'ancien
  contrat dans un cas de ses tests unitaires (`Tests/Unit/MmuExecTests.cpp`) ;
  `tools/run_moira_runner.sh` l'adaptait à la volée jusqu'à l'épingle `57a7035f`,
  dont les tests attendent l'adresse logique.
- **Fautes de donnée imbriquées, trames recopiées, CAS/CAS2/TAS** — correction
  NeoST (format v71), intégrée par l'amont (PR #56, épingle `57a7035f`) : section
  *MC68030 : trame de bus error autoportante et bit RM* ci-dessous.

| Domaine | Traitement pour NeoST |
|---|---|
| Modèles, caches, FPU et MMU | Sources amont compilées. L'adaptateur des ST sélectionne M68000, bus physique 16 bits, syntaxe de trace Musashi. |
| Horloge et arbitrage | Délégués avant/après chaque cycle physique du 68000, verrou TAS, position des accès longs, broches et acquittement d'interruption datés. |
| STOP, exceptions et débogage | Échantillon IPL différé en option, délai après STOP, observation des fautes, halt au reset, délégué des opcodes GEMDOS, watchpoints sur adresse de bus. |
| Prélecture et accès | Examiner les verdicts du banc fx68k et les tests SR/CCR pour le mot réellement chargé en IRD. La file amont comporte désormais EDB ; la valeur architecturale du PC passe par les accesseurs amont. |
| État machine | Format v71 : registres et file du 68000 par champ (v69), cycle de donnée fautif du 68030 (`dataCycle`, v70), réduit à la complétion en attente (5 champs, v71 : trame autoportante). Les options de processus se réappliquent au chargement. Un état d'une autre version est refusé à l'en-tête (message « unsupported format ») : il exige le binaire qui l'a écrit. |

Les sections datées qui suivent décrivent la provenance des adaptations et le
pin de départ de la **première** vendorisation. Le plan de vérification du
présent import est dans [MIGRATION_MOIRA_070.md](../../docs/MIGRATION_MOIRA_070.md).

## MC68030 : trame de bus error autoportante et bit RM (2026-11-30)

Défaut de l'amont `67e7a468`, constaté par exécution (TT, gestionnaires qui
effacent DF dans la trame puis font RTE). `DataCycle` retenait UNE trame, par son
emplacement (`stacked`, `frameSp`), et le RTE ne la complétait qu'à cet endroit :

- **Faute imbriquée.** Le gestionnaire d'une faute de donnée sonde lui-même une
  adresse fautive : la faute interne écrasait la case, son RTE la consommait, et
  le RTE externe rejouait le cycle. 17 fautes externes et 16 internes (plafond du
  test) au lieu de 1 et 1 ; 2 externes au lieu d'une quand l'interne est rejouée
  (DF laissé à 1, page PMMU validée).
- **Trame recopiée** sur une autre pile avant le RTE (plus bas ou plus haut) :
  `frameBase == frameSp` échouait, le cycle était rejoué (2 fautes au lieu d'une).
- **CAS, CAS2, TAS.** Moira ne posait pas le bit RM et ne connaissait que la
  complétion du seul cycle : le CAS égal et le TAS redémarrés écrivaient pour de
  bon à l'adresse fautive, nouvelle faute d'écriture, dont la complétion ne
  valait que pour l'écriture : la lecture refautait, **boucle sans fin**.
- `restart` n'est pas en cause sur 68030 : les registres y sont restaurés à la
  faute et la trame porte le PC de l'instruction ; une faute imbriquée rejouée
  deux fois (DF à 1 partout, postincrément compris) donne le bon résultat. Sur
  68020 (mode UAE, hors NeoST), la même faiblesse existe : constatée sur l'amont,
  `MOVE.L (A0)+,(A1)+` à écriture fautive avec une sonde fautive dans le
  gestionnaire laisse A0 incrémenté deux fois ($3108 au lieu de $3104). Non corrigé.

[B] Motorola, MC68030 User's Manual, 3e éd. (1990), `extern/datasheets/MC68030_UM_3ed_1990.pdf`
(sha256 `ec2a2e6c…f08d185d`) : § 8.1.13 p. 8-26, au RTE « the processor reads the
entire frame into the proper internal registers » ; § 8.2.1 p. 8-29, DF effacé, le
processeur « assumes that the data input buffer value on the stack is valid for a
read or that the data has been correctly written to memory for a write (or that no
data fault occurred) » ; § 8.2.2 p. 8-30, avec RM, le RTE tient l'instruction ENTIÈRE
pour faite, « even if the fault occurred on the first read cycle », et le
gestionnaire ne modifie de la trame que le DIB, la copie du SR et, dans le SSW, DF,
RB et RC. [D] WinUAE 6.1.0, `cpummu30.cpp:2892-2990` (`m68k_do_rte_mmu030`, copie de
l'amont Moira @ 67e7a468 dans `Tests/ThirdParty/UAE/src`) : le RTE relit SSW,
adresse de faute, DIB et le mot interne SP+$14 dans la trame, rien d'ailleurs.

Correction, conception de la branche amont `68030-data-fault-completion`, proposée
à l'amont avec l'adresse de faute logique ([issue
#54](https://github.com/dirkwhoffmann/Moira/issues/54)), puis en [PR
#56](https://github.com/dirkwhoffmann/Moira/pull/56), **fusionnée le 2026-11-30**
(`57a7035f`). Depuis la mise à jour (2) ci-dessus, la copie vendorisée porte le
texte amont : ce n'est plus un patch local. La description reste ici pour ses
mesures et ses grades :

- **Trame autoportante.** `DataCycle` ne garde que la complétion en attente pour
  l'instruction redémarrée (`completed`, `pc`, `addr`, `ssw`, `data`) ; plus de
  `stacked` ni de `frameSp`. Au RTE (`readRteFrame68020`), une trame de bus error
  (format $A/$B, décalage de vecteur 2*4) sur 68030 dont le SSW n'a ni DF, ni FB,
  ni FC appartient à un cycle de donnée sans reprise : SSW, adresse de faute
  (SP+$10) et DIB (SP+$2C, format long) sont relus dans la trame. Les fautes
  s'imbriquent, et une trame recopiée ailleurs se complète de même.
- **RM.** `rmwCycle` (garde `RmwGuard` dans `execCas`, `execCas2`, `execTasEa` du
  cœur 68020+), suspendu pendant la lecture du pointeur d'une indirection mémoire
  (`computeEAfull`) : une faute de donnée du 68030 y pose RM (`completeBusError`,
  branche 030, et faute PMMU). `completeBusError` range alors dans la trame le PC
  du moment (`reg.pc` : tous les mots d'extension consommés, l'instruction
  suivante) ; `execBusError` l'écrit dans le mot interne SP+$14 (nouveau dernier
  argument `internal` de `writeStackFrame1010/1011`). DF effacé + RM : le RTE
  reprend à cette adresse avec le SR de la trame (le gestionnaire a émulé
  l'instruction), sans complétion ni redémarrage. DF à 1 : instruction rejouée
  entière, comme avant.
- `execBusError` ne fait plus que `dataCycle.completed = false` : une complétion
  en attente appartient à l'instruction qui vient de fauter.
- **Piège.** Le mot interne SP+$14 s'écrit en DEUX mots de 16 bits, comme les deux
  `push<C, Word>(0)` d'avant : une écriture longue à la place de deux mots retire
  un mot de l'historique du bus de données que NeoST sérialise
  (`Bus::videoBusClock/videoBusWord`), et l'empreinte `machine` du TT divergeait
  dès la première bus error du boot (sonde de taille RAM de TOS 3.06, $E00170).

`rmwCycle` est transitoire : faux entre deux instructions (garde RAII, déroulée
aussi par l'abandon d'une instruction garée), remis à faux au reset, hors état ; un
état ne se prend ni ne se charge pendant une instruction garée
(`Machine::parkedInInstruction`).

Grades restants. [F] RM posé sur le cycle de l'opérande seul, pas sur la lecture du
pointeur d'une indirection mémoire ; registres vus par le gestionnaire = ceux
d'avant l'instruction (restaurés par Moira) — ce que le silicium montre d'un
(An)+ au moment de la faute n'est pas tranché. Tranché par : un CAS (An)+ fautif
sur un vrai 68030. Le MMU du 68030 traite tout cycle RMC comme une écriture
pour la protection (§ 8.2.3 p. 8-31) : modélisé depuis l'épingle `5011f37f` (PR #58). [F] Le RTE relit le SSW de
toute trame de bus error du 68030, y compris d'une faute du flux d'instructions
(un accès de plus qu'avant) ; le vrai processeur relit la trame entière.

Effet mesuré contre main (`32f61a93`), à options égales : `--arch-hash-every 10`
identique, empreintes `machine` ET `cpu`, sur 600 trames (EmuTOS 192 et 256 Ko,
TOS 1.04 FR, TOS 2.06 Mega STE) et sur 3 000 trames (TT, TOS 3.06 UK et DE) ;
sondes RAM du Falcon (TOS 4.04, `--mem 4m`, 3 000 trames) et captures finales
identiques. États `--save-state` du TT à 3 000 trames identiques à l'octet hors de
l'en-tête (version, CRC) et du bloc `dataCycle` (20 → 15 octets). Gardes :
`neost-selftest`, « 68030 — fautes de donnée imbriquées, abandonnées, recopiées, RM »
(imbriquées dans les quatre combinaisons de DF, abandon puis faute, accès légitime
et nouvelle faute, trame recopiée plus bas et plus haut, CAS.L abs, CAS.W d16, CAS2,
TAS (An), TAS d16, CAS ([A2]), TAS sur page PMMU, TAS à écriture fautive en trame
courte avec RM et adresse de reprise, état pris dans le gestionnaire interne puis
rechargé) ; `tools/run_moira_runner.sh` vert sans adaptation nouvelle.

## MC68030 : interruption en attente au RTE d'un cycle complété (2026-12-03)

Défaut de l'amont `5011f37f` (PR #56), constaté par exécution (TT) : faute de donnée,
gestionnaire à SR = $2700 qui efface DF, VBL devenue pendante, RTE vers SR = $2000.
Moira redémarre l'instruction au lieu de la reprendre en son milieu ; l'interruption
était prise à cette frontière, et la première lecture de son gestionnaire effaçait la
complétion (`completesDataCycle`, autre PC) : le cycle refautait, l'accès émulé par le
gestionnaire était fait deux fois (2 fautes au lieu d'une).

[B] MC68030UM 3e éd. (`extern/datasheets/MC68030_UM_3ed_1990.pdf`, sha256
`ec2a2e6c…f08d185d`) : § 8.2.1 p. 8-29, le RTE reprend l'instruction suspendue ;
§ 8.1.9 p. 8-17, l'interruption est prise « at an upcoming instruction boundary »,
et il n'y en a pas au milieu de l'instruction reprise ; même règle pour la trace,
§ 8.1.7 p. 8-13 (« deferred until after the execution of the suspended instruction
is resumed and the instruction execution completes normally »).

Le correctif local initial passait par `Moira::execute`, chemin lent. Tant qu'une complétion attend l'instruction courante
(`dataCycle.completed` et `dataCycle.pc == reg.pc0`), l'interruption n'est pas examinée ;
l'instruction finie, la complétion est close, servie ou non. Une complétion sans objet
(gestionnaire qui change le PC ou l'adresse) ne retient donc l'interruption qu'une
instruction. Aucun champ nouveau, `serialize030` et le témoin `coreChecksum` inchangés.
La trace d'un RTE tracé attend de même (§ 12.7.1 p. 12-37 : « both trace and interrupt
exceptions are processed only at instruction boundaries ») ; prise avant, l'instruction
refautait après chaque trace, sans fin. Proposé à l'amont :
[PR #60](https://github.com/dirkwhoffmann/Moira/pull/60). [F] Le niveau 7 attend de même ; DF
laissé à 1, l'interruption passe encore avant l'instruction redémarrée. Tranché par : un vrai 68030.

Depuis `b0c0c0f7`, le RTE exécute la reprise directement. La garde de
`neost-selftest` (« 68030 — fautes de donnée imbriquées… », cas 7) couvre écriture,
lecture, reprise détournée et absence de point d'arrêt avant la reprise.

## MC68030 : délégué `cback`, rafale de remplissage acquittée par le système (2026-12-04)

Avant : `ICache::burstEnabled` et `DCache::burstEnabled` (`Cache/Cache.cpp`) lançaient une
rafale dès que IBE/DBE était posé et que le port faisait 32 bits. Toute mémoire 32 bits
remplissait donc la ligne entière, même celle qui termine ses cycles par DSACKx.

[B] MC68030UM 3e éd. (`extern/datasheets/MC68030_UM_3ed_1990.pdf`, sha256
`ec2a2e6c…f08d185d`), § 6.1.3.2 p. 6-15 et 6-16 : la rafale exige un cycle synchrone de
32 bits (STERM) et l'acquittement CBACK du système ; « the MC68030 ignores the assertion
of CBACK during cycles terminated with DSACKx ». Sans CBACK, § 6.1.3.1 p. 6-10 : une seule
entrée (un mot long) est chargée.

Patch : nouveau délégué `MOIRA_DEFAULT(bool cback(u32 addr) const, return true;)`
(`MoiraInterface.h`, après `ciin`), consulté par les deux `burstEnabled` après la largeur
de port. Le défaut rend le comportement d'avant ; aucun état, `serialize030` inchangé.
Documenté dans `Cache/Cache.h` (section « Misses and burst fills »).

Surcharge NeoST (`Cpu68k.cpp`, `NeostMoira::cback`) : TT seul, vrai pour la TT-RAM, faux
pour la ST-RAM et la ROM. [B] Schéma TT030/32 C301762-001 rév. G, feuilles 1 et 11 : XCBREQ
va du 68030 au connecteur J801B de la carte « TT FAST RAM », XCBACK n'a pas d'autre source.
[B] *TT030 Hardware Reference Manual* (juin 1990), § II.4 p. 7 du PDF : la RAM simple est en
mode quartet pour la rafale. [D] Hatari `cpu/memory.c:1640,1762,1787 @ a03cd7c3` :
`CACHE_ENABLE_BOTH` (sans rafale) pour la ST-RAM et la ROM, `CACHE_ENABLE_ALL` pour la
TT-RAM. Le Falcon (port de 16 bits) ne consulte jamais le délégué.

Effet observé : sous TOS 3.06 (CACR `$3919`), MetaDOS 2.60 (`CDARGEN.BOS`) et `FALCON.BOS`
lisaient sur le CD-ROM SCSI un mot long du secteur précédent : la rafale avait chargé la
ligne du tampon en ST-RAM, que le DMA SCSI réécrit sans que le 68030 le voie. Avec une
seule entrée par défaut, le témoin est lu exact (`docs/CASE_STUDIES.md`).

Garde : `neost-selftest`, `testTtCback` (`tests/tt_ciin_logic.cpp`) : défaut en ST-RAM
rechargé après réécriture par l'hôte, ligne de TT-RAM servie par la rafale. À proposer à
l'amont (délégué générique, défaut inchangé) ; rien n'est posté.

## MC68030 : BRA et remise du cache de données sur le calcul d'adresse (2026-12-04)

Le cœur `C68020` compte le 68030 avec la colonne « 20 » des tables, celle du 68020, puis
`syncCyclePenalty`. Deux écarts à la table du 68030 faussaient la boucle de calibrage
d'Entracte (EXA, 1996), qui exige 16 641 à 16 896 tours de `tst.w $468.w / bne.w / addq.w
/ bra.b` par trame de 50 Hz sur un vrai Falcon, caches actifs (`docs/CASE_STUDIES.md`).

[B] MC68030UM 3e éd. (`extern/datasheets/MC68030_UM_3ed_1990.pdf`, sha256
`ec2a2e6c…f08d185d`) :

- § 11.6.15 p. 11-48 : un Bcc pris dure 6 horloges dans le cas cache (tête 6, queue 0) ;
  BRA n'a pas d'entrée propre. `execBra` comptait 10, la valeur du 68000. Patch : 6 pour
  les modèles `M68030` et `M68EC030`, la colonne 68020 reste à 10 (non vérifiée).
- § 11.4 p. 11-16, règles 1b et 1c : un opérande lu dans le cache de données retire au
  calcul d'adresse (tableau § 11.6.1) une horloge quand sa queue vaut 1 ou 2, rien quand
  elle vaut 0. Patch : `DCache::read` note `lastHit`, `readDataCache` pose
  `Moira::dataCacheHit` (lecture non à cheval), `readOp` retire une horloge de
  `budget.penalty` pour tout mode mémoire sauf `(xxx).L` et, depuis le 2026-12-05, sauf
  les modes indexés au format complet (bit 8 de l'extension, lu avant le calcul d'adresse :
  queue 0 pour toutes ses formes au tableau § 11.6.1 p. 11-27, doublement indirectes
  comprises, règle 2 du § 11.4). Garde : `testFalconFullFormatCache`
  (`tests/bus030_logic.cpp`). Fea et fiea séparés depuis le 2026-12-05 (section suivante) ;
  `(An)+` a la tête 0 et la queue 1 au tableau fea (p. 11-26, colonnes Head/Tail) : sa remise
  est juste (la relecture du 2026-12-05 avait lu la tête comme la queue).

Calcul du § 11.3 pour la boucle d'Entracte : 3 (fea `(xxx).W` remisée) + 2 (TST) + 6 (Bcc.W
non pris) + 2 (ADDQ) + 6 (BRA) = 19 horloges, contre 24 avant le patch. Aucun champ
sérialisé : les deux drapeaux sont transitoires, remis à faux avant chaque lecture.

Mesure : Entracte compte 16 792 tours (13 314 avant), dans sa fenêtre ; recette dans
`docs/FALCON_BRINGUP.md` § Cycles de bus du 68030 (démo du corpus privé, jamais versionnée).
Les machines 68000 n'utilisent pas ce chemin.

## MC68030 : remise du cache de données selon la forme fiea (2026-12-05, lot fin)

[B] MC68030UM 3e éd. (sha256 `ec2a2e6c…`), § 11.6.2 p. 11-28 et 11-29, tableau « Fetch
Immediate Effective Address » (colonnes Head et Tail) : quand un immédiat ou le second mot
de l'instruction précède le calcul d'adresse, la queue vaut 0 pour `#.W,(d16,An)`,
`#.L,(d16,An)`, `#.L,(An)`, `#.L,-(An)` (et `(xxx).L`, le format complet, comme au tableau
fea), 1 pour `#.W,(An)` et `(An)+`, 2 pour `#.W,-(An)`, `(xxx).W` et le format bref. Les
instructions qui prennent ce temps : § 11.6.9 (ADDI, SUBI, ANDI, ORI, EORI, CMPI `#,Mem`,
renvoi « ** »), § 11.6.13 (BTST, BCHG, BCLR, BSET `#,Mem`, renvoi « # »), § 11.6.8 (CMP2,
MULS.L, MULU.L, DIVS.L, DIVU.L, renvoi « ** »).

Patch : `u8 Moira::fieaImm` (`Moira.h`, transitoire, hors état), posé par `execAddiEa`,
`execAndiEa`, `execCmpiEa` (1 pour un immédiat .B/.W, 2 pour .L), `execBitImEa`,
`execMull`, `execDivLong` et `execChkCmp2` (1 : second mot) juste avant `readOp`, consommé
et remis à 0 à l'entrée de `readOp` ; la remise (règles 1a-1c du § 11.4) est refusée pour
les formes fiea à queue 0. `(d16,PC)` suit `(d16,An)` : [F] le tableau fiea au format bref
ne nomme que `(d16,An)`, ses lignes du format complet réunissent les deux. Les machines
68000 n'y passent pas.

Garde : `neost-selftest`, `testFalconFieaCache` (`tests/bus030_logic.cpp`) : dans le cas
cache, deux CMPI.L `#,(A0)` coûtent 2 horloges de plus que deux CMPI.W `#,(A0)` (la table
68020 de Moira les compte pareil), deux CMPI.W `#,(4,A0)` 14 horloges (12 avant), deux
TST.W `(4,A0)` (fea) toujours 12. Mutation (forme fiea ignorée) : 2 échecs. Entracte
inchangé (16 792 tours, boucle de fea `(xxx).W`).

## MC68030 : images des étages lues sans effet de bord (2026-12-05, lot fin)

`execBusError` (68030) lisait les images des étages C et B par `mmu.translate` : sur une
page absente de l'ATC, le parcours des tables posait l'entrée d'ATC et le bit U du
descripteur et comptait ses cycles de bus. [B] MC68030UM § 8.2 p. 8-27 : la trame porte les
IMAGES des étages, qui sont déjà dans le processeur ; les relire n'est pas un accès du
programme. Patch : `mmu.peek` (parcours sans effet de bord, celui du désassembleur), puis
`peekInstr` comme avant. Aucun état. Garde : `neost-selftest`, « 68030 sous PMMU »
(`tests/tt_mmu030_logic.cpp`), cas 10 : défaut de donnée dont l'étage B est sur une page
valide jamais parcourue ; l'image est lue, le bit U de son descripteur reste à 0 (posé
avant le patch, mutation vérifiée).

## MC68030 : numéro du transfert d'opérande pour l'hôte (2026-12-05)

Avant : l'adaptateur de NeoST (`NeostMoira::bus030Cycle`, `src/core/Cpu68k.cpp`) devinait
la suite d'un opérande (second mot d'un mot long sur un port de 16 bits) à l'adresse
suivante, dans la même instruction, le même sens et la même horloge. Deux opérandes
consécutifs en mémoire (CMPM `(An)+,(An)+`, MOVEM) passaient pour un seul : 2 horloges de
trop par opérande après le premier.

[B] MC68030UM 3e éd. (sha256 `ec2a2e6c…`), § 7.2.3 tableau 7-6 : le nombre de cycles d'un
transfert dépend de la taille de l'opérande et du port ; § 11.6 : la table compte deux
horloges par lecture ou écriture d'opérande.

Patch : `u32 Moira::operandSeq` (`Moira.h`), incrémenté à l'entrée de `read` et `write`
(`MoiraDataflow_cpp.h`, cœur `C68020` seul, après la complétion d'un cycle par le
gestionnaire de bus error, avant le cache de données et la découpe selon le port). Les cycles
physiques qui portent le même numéro sont la suite d'un seul opérande ; l'hôte compare le
numéro. Transitoire, hors état (`serialize030` et le témoin `coreChecksum` inchangés) ; le
cœur n'en tire aucun cycle. Les machines 68000 n'y passent pas.

Garde : `neost-selftest`, `testFalconOperands` (`tests/bus030_logic.cpp`) : deux CMPM.W
`(A0)+,(A0)+` coûtent autant que deux CMPM.W `(A1)+,(A0)+` ; un registre de plus coûte 10
horloges à MOVEM.L et 6 à MOVEM.W sur la ST-RAM du Falcon.

## MC68030 : défaut à la cible de JSR, BSR, RTD et du gestionnaire d'exception ; étage B (2026-12-05)

Suite de la section du 2026-12-04 (défaut de prefetch, adresse de l'étage B). Trois
restes relevés à sa relecture :

- JSR, BSR et RTD (cœur `C68020`) passent par `fullPrefetchAt` : un défaut sur les deux
  premiers mots de la cible est pris après l'instruction (PC = cible, adresse de retour
  empilée, `BusError::atTarget`), comme RTE, RTS, JMP, BRA, Bcc, DBcc. `jumpToVector`
  (modèles 68030 seuls ; le `try` est dans la branche des cœurs autres que 68000) pose `atTarget` quand le premier ou le second mot du
  gestionnaire faute : la trame de l'exception reste sur la pile, le SR est celui du
  superviseur, le PC empilé celui du gestionnaire. Avant : registres d'avant l'instruction
  (JSR, BSR, RTD, TRAP refaits après le RTE) ou, pour une interruption, PC de l'instruction
  interrompue avec le SR du superviseur (le gestionnaire d'interruption était sauté).
- Adresse de l'étage B en SP + $24 : [B] § 8.2 p. 8-27, « the long word at SP + $24 contains
  the address of the stage B word; the address of the stage C word is the address of the
  stage B word minus two ». `execBusError` (68030) la pose toujours : PC + 4 sans défaut
  d'instruction (défaut de donnée : 0 avant), l'adresse fautive pour un défaut d'étage B, et
  l'adresse fautive + 2 avec FC + RC à la place de FB + RB quand le mot fautif est en PC + 2
  (la branche FC était morte). Les images des étages C et B sont lues à ces deux adresses.
  [C] NetBSD `sys/arch/atari/atari/locore.s` (netbsd-11), `Lbe4`, et Linux
  `arch/m68k/kernel/traps.c:626-630` (`bus_error030`, master lu le 2026-12-05) : adresse de
  la faute = étage B, moins 2 si FC (format $A : PC + 4, moins 2 si FC).
  [F] Moira lève le défaut à la lecture du mot, pas à son usage : l'étage dit où le mot a été
  lu, relativement au PC de la trame. Tranché par : la trame relevée sur un vrai 68030 (JMP
  sur le dernier mot d'une page suivie d'une page invalide).

Aucun état. Garde : `neost-selftest`, « 68030 sous PMMU » (`tests/tt_mmu030_logic.cpp`),
cas 4 à 9 : JSR, BSR.L, RTD, TRAP vers une page absente, mot de l'étage C absent, défaut de
donnée (étage B = PC + 4, image de l'étage C).

## En-têtes standard explicites (2026-11-09)

`Moira.cpp` inclut `<cstdlib>` pour les appels `std::getenv` du diagnostic
`NEOST_EXC_DIAG`, y compris ceux des en-têtes d'implémentation inclus dans
cette unité. Emscripten 7.0.0 ne fournissait pas cette déclaration par ses
inclusions indirectes. Aucun changement de logique ou de cycles.

## Pourquoi vendorisé

NeoST **modifie** des fichiers internes de Moira (cf. patch ci-dessous). Avec un
sous-module, ces edits ne sont pas dans le dépôt parent et sont **écrasés au
premier `git submodule update`** — ce qui s'est déjà produit une fois (fork local
perdu, commits `e4da365`/`a1e52ec` introuvables). La vendorisation fige le code et
le patch dans l'historique NeoST, à l'épreuve du clobber.

## Ordre des accès, d'après le banc fx68k (2026-11-03)

`tools/run_fx68k_bench.py` compare ce cœur à fx68k cycle bus par cycle bus ; tableau et témoins dans
`docs/FX68K_BENCH.md`. Sur 68000 seulement : STOP compte ses 4 cycles (`execStop`) ; mot bas écrit d'abord pour
MOVEM.L -(An) (`execMovemRgEa`), ADD/SUB/ADDI/SUBI/ADDQ/SUBQ.L en mémoire (`execAddRgEa`, `execAddiEa`, `execAddqEa`) ;
mot bas lu d'abord pour ADDX/SUBX.L (`execAddxEa`, drapeau `REVERSE` ajouté à `read`) ; préfetch à l'adresse de
branchement du DBcc expiré (`execDbcc`) ; lecture en plus de MOVEM après le dernier mot, en .L comme en .W
(`execMovemEaRg`) ; préfetch de la cible avant l'empilement de JSR (`execJsr`) ; ordre de la trame de groupe 0
(`writeStackFrameAEBE`) ; 2 cycles de plus au reset. Une évolution de l'amont sur ces sites se compare au banc.

## Donnée relative au PC distinguée du flux d'instructions (2026-11-29)

- `Moira.h` : membre `bool pcRelData`, faux par défaut. `MoiraDataflow_cpp.h`,
  `readM` : la branche des modes `DIPC`/`IXPC` le met à vrai le temps de la lecture ;
  un garde local le remet à faux à la sortie, faute comprise.
- Usage : la carte de chaleur de NeoST (`src/core/HeatMap.hpp`) sépare les
  lectures de données du flux d'instructions par le code de fonction (`getFC()`).
  Les données relatives au PC portent pourtant le FC programme, comme les
  prélectures. Le drapeau seul les distingue. Un drapeau posé dans `readInstr` ne
  suffisait pas : la première prélecture d'un gestionnaire (`jumpToVector`), la
  cible d'un `JSR`, la lecture de cible d'un `DBcc` expiré et `readStatusRefill`
  passent par `read<PROG>` sans `readInstr`.
- Le mot lu en trop par `MOVEM` du 68000 en mode relatif au PC (`execMovemEaRg`,
  `read<PROG>` direct) pose aussi `pcRelData` depuis le 2026-11-30 (chasse) : il est une
  donnée comme en `(An)`, pour la carte de chaleur et pour une plage en lecture. Même
  garde ; ni l'espace, ni l'ordre, ni la date de l'accès ne changent. Garde :
  `tests/heatmap_logic.cpp` (C6) et `tests/watchrange_logic.cpp`.
- Aucun cycle, aucun accès ni état sérialisé ne change : le membre est transitoire
  (faux entre deux instructions) et hors des sauvegardes. Garde : `neost-selftest`
  (`tests/heatmap_logic.cpp`, table lue en `d16(PC)`, état sauvegardé identique avec
  et sans carte) et l'égalité des empreintes `--arch-hash-every`/`--state-hash-every`
  avec et sans `--heatmap`.

## Watchpoints de plage typés (2026-11-30)

- `MoiraDebugger.h/.cpp` : classe `WatchRanges` (liste de `WatchRange {lo, hi,
  access}`, bornes incluses, bits `WatchAccess::READ/WRITE/FETCH`) et membre
  `Debugger::watchRanges`. `Debugger::watchpointMatches(addr, S, access)` prend le
  type de l'accès : les gardes d'un octet (`watchpoints`) l'ignorent et observent
  tout accès comme avant ; les plages ne déclenchent que pour leur type, dès que les
  octets touchés `[addr, addr + S − 1]` chevauchent `[lo, hi]` (un mot ou un long à
  cheval sur une borne déclenche). `watchRanges.hit` désigne la plage du déclenchement
  en cours (vidé à chaque évaluation, donc vide quand c'est une garde), `hitAccess`
  le type de l'accès.
- Drapeau partagé : `Watchpoints::setNeedsCheck` arme `CHECK_WP` tant que l'une des
  deux listes a un élément (vider l'une ne désarme plus l'autre ; `Debugger::reset`
  passe par là). Sans garde ni plage, aucun test : le chemin de données ne paie que
  le test de drapeau qui existait déjà.
- `MoiraDataflow_cpp.h` : les cinq sites passent le type — `readBus` :
  `watchAccessRead()` (`Moira.h` : `FETCH` pour le seul flux d'instructions,
  `instrStreamRead()`, sinon `READ` — cf. la section du 2026-11-30 ci-dessus) ; `readInstr` (deux sites) : `FETCH` ; `writeBus` : `WRITE` ;
  `readDataCache` : `READ`.
- Coût d'un accès quand une plage est posée : une comparaison d'intervalle par plage,
  quelle que soit sa taille (contre une garde par octet auparavant).
- Aucun cycle, accès ni état sérialisé ne change ; `CHECK_WP` reste un drapeau hôte
  écrit à 0 dans les sauvegardes. Garde : `neost-selftest` (`tests/watchrange_logic.cpp` :
  types, bornes, accès à cheval, donnée relative au PC contre prélectures, 13,75 Mo au
  coût de 2 octets, coexistence avec les gardes, reset, sauvegarde identique) et
  l'égalité des empreintes `--arch-hash-every` sans watchpoint avant et après le patch.

## Watchpoints sur adresses normalisées, flux d'instructions strict (2026-11-30, chasse)

- `MoiraInterface.h` : délégué `watchAddress(addr)` (défaut : l'adresse), et
  `MoiraDebugger.cpp`, `Debugger::watchpointMatches` : l'adresse d'un accès y passe
  avant la comparaison aux gardes et aux plages. NeoST rend `Bus::normalizeAddress` :
  sur TT et Falcon, $FFFF8240 et $00FF8240 désignent le même registre (le watchpoint
  n'en voyait qu'un), sur TT l'image ST en $FF000000 la même RAM. `didReachWatchpoint`
  reçoit toujours l'adresse émise par le CPU. Appelé seulement si `CHECK_WP` est armé :
  aucun coût sans watchpoint.
- `Moira.h` : `instrStreamRead()` — flux d'instructions = FC programme **tiré du SR**
  (`fcSource == 0`) hors `pcRelData`. `watchAccessRead()` s'en sert : une lecture MOVES
  en espace programme (SFC = 2 ou 6, `fcSource == 1`) est un `READ`, plus un `FETCH`
  qu'aucune plage ne voyait. La carte de chaleur (`NeostMoira::heatFetching`) prend la
  même règle.
- `MoiraDebugger.h` : la doc de `WatchAccess` disait que `FETCH` couvrait la lecture
  du vecteur d'exception ; `jumpToVector` la fait par `read<DATA>`, un `READ`. Texte
  corrigé, aucun code changé.
- Aucun cycle, accès ni état sérialisé ne change. Garde : `tests/watchrange_logic.cpp`
  (TT et Falcon dans les deux écritures, image ST du TT, MOVES, plage refusée).

## MC68030 : cycles physiques du parcours PMMU (2026-11-28)

- `MMU/MMU030.cpp`, `Moira.h`, `Moira.cpp` : `getFC()` expose temporairement
  le code superviseur données pour les lectures de descripteurs et les écritures
  U/M. La source précédente est restaurée à la sortie du parcours, y compris sur
  exception. Le parcours conserve le FC logique pour choisir la racine,
  contrôler les droits et qualifier le cycle d'origine.
- [B] Motorola, MC68030 User’s Manual, 3e éd., §9.5.2 : le parcours lit et met
  à jour les descripteurs via des adresses physiques. [D] Hatari
  `cpummu030.c:1234,1592 @ 36a8acf0` : ces accès sont superviseur pour la carte mémoire.
  [C] TOS 3.06 UK place les descripteurs racine à `$700` et revient en mode
  utilisateur vers `$E013AE` depuis le RTE en `$E13656`. La première prélecture
  demande un descripteur en page système, protégée contre les cycles utilisateur.
- La sonde TT dans `tests/selftest_logic.cpp` exécute le code utilisateur après RTE,
  observe U et M dans le descripteur et vérifie qu'une lecture directe de `$700`
  reste fautive avec FC1 et le SSW `$0141`.

## MC68030 : écriture partielle et write allocation (2026-11-28)

- `Cache/Cache.cpp`, `DCache::write` : avec WA actif, une écriture partielle
  qui rate le tag invalide l'entrée du mot long touché en conservant le tag.
  [B] Motorola, MC68030 User’s Manual, 3e éd., §6.1.2.1, décrit notamment
  la cohérence d'une même adresse physique entre utilisateur et superviseur.
- [C] TOS 3.06 UK écrit l'appel GEMDOS `$20` sur sa pile utilisateur
  en `$E19766`. L'entrée superviseur périmée faisait lire `$E80E` au `TRAP #1`,
  puis exécuter une adresse issue d'un index hors table.
- La sonde TT dans `tests/selftest_logic.cpp` met en cache `$AABBCCDD` en
  superviseur, écrit le mot bas `$0020` en utilisateur, puis vérifie que le
  gestionnaire du `TRAP #1` lit `$AABB0020`.

## ANDI/ORI/EORI #,SR/#,CCR et MOVE to CCR : double rechargement (2026-10-20)

- `MoiraExec_cpp.h`, `execAndisr` (ANDI/ORI/EORI #,SR), `execAndiccr`
  (ANDI/ORI/EORI #,CCR) et `execMoveToCcr`, branche `C68000` : même correctif que
  `execMoveToSr` le 2026-10-19 — `fullPrefetch<POLL>` remplace la lecture fictive de
  `pc+2` suivie de `prefetch`. La [transcription du
  microcode](https://og.kervella.org/m68k/all.txt) donne pour `003c`/`023c`/`0a3c`,
  `007c`/`027c`/`0a7c` la queue `1cc stiw1` (recul de deux octets) → `321 stiw4` →
  `1e1 malw3` (lecture, IRC) → `363 b` → `34c mmrw3` (IRD ← IR ← IRC), et pour
  `44c0`..`44fc` `301 rstw1`/`159 mstw1` puis la même queue. Accès : pc0+4, **pc0+4**,
  pc0+6 (au lieu de pc0+4, pc0+6, pc0+6) ; IRD reçoit le mot relu APRÈS l'écriture de
  SR/CCR, en espace PROGRAMME (l'ancienne lecture fictive des #,SR/#,CCR était en
  DATA). Hatari CE fait de même (`op_027c_13_ff` : `get_word_ce000_prefetch(0)` après
  `MakeFromSR`). Nombre de cycles inchangé ; les autres modèles CPU sont conservés.
- Conséquence observable : `ANDI #$DFFF,SR` (retour en utilisateur) refait pc0+4 en
  FC utilisateur. Placé en `$7FE`, ce mot est protégé par le GLUE → bus error, comme
  sur le vrai 68000 ; l'ancien code exécutait le mot préfetché en superviseur.
- Tests (`tests/blitter_rmw_logic.cpp`, 8 et 16 MHz) : MOVE D0,CCR exécute l'opcode
  modifié après le reset ; ANDI #,SR et EORI #,SR vers l'utilisateur en `$7FA`
  fautent sur `$7FE` ; ORI #,CCR garde sa durée (20/10 cycles).

## DIVU/DIVS : cycles internes avant le préfetch (2026-10-20)

- `MoiraExec_cpp.h`, `execDivsMoira` / `execDivuMoira` : sur 68000, `SYNC(cycles)`
  précède désormais `writeD` et le préfetch. Port de l'amont
  [`f90fc50`](https://github.com/dirkwhoffmann/Moira/commit/f90fc501f8aa1025072ce96def343eaf14f1a185)
  (« Fixed DIVU/DIVS prefetch timing », 2026-09-23), restreint au 68000 comme chez
  lui. Hatari CE fait de même (`op_80c0_13_ff` : `do_cycles_ce000_internal` puis
  `get_word_ce000_prefetch`).
- **Ce correctif avait déjà existé** : commit de fork `e4da365` (2026-06-17, « DIV idle
  avant prefetch », cf. `docs/MOIRA_WINUAE_CONVERGENCE.md`). Il n'était **pas** dans le
  code vendorisé le 2026-06-25 — perdu avec le fork écrasé — et l'audit du 2026-08-13
  ne l'a pas vu, faute d'exhibiteur : le cycle-bench tourne en cartouche (FAST), où
  l'ordre n'a aucun effet.
- Exhibiteur : sonde `cpu_div_ram` de `tools/run_timing_oracle.py` (définie dans
  `tools/timing_extended.py`) (24 couples
  DIVU puis DIVS exécutés en RAM, durée de chaque itération comparée à Hatari au
  cycle près). Avant : 14 itérations DIVU et 9 DIVS courtes de 4 cycles ; après : 0.

## Bornes bus et trace d'instruction (2026-10-19)

- `Moira.h` / `Moira.cpp` : hook protégé `willProcessFault(StackFrame)`
  appelé pour les erreurs de bus et d'adresse, initiales ou imbriquées.
  NeoST y relève la dernière adresse, le sens et le PC afin qu'un halt sur
  adresse impaire ne conserve pas le diagnostic d'une ancienne sonde MMIO.
  Le hook reste virtuel même hors `MOIRA_VIRTUAL_API`, comme les callbacks
  de faute employés par le wrapper ; aucune modification du flux CPU.

- `MoiraExec_cpp.h`, `execMoveToSr<C68000>` : recharger les deux mots de
  préfetch après écriture de SR, via `fullPrefetch<POLL>`. La transcription
  du [microcode du silicium](https://og.kervella.org/m68k/all.txt), entrées
  `46c0` et `46fc`, décrit `301 rstw1` (recul de deux octets), `321 stiw4`,
  `1e1 malw3` (lecture et mise à jour IRC), puis `363 b`/`34c mmrw3`
  (lecture suivante et transfert IR/IRD). L'ancien code lisait deux fois
  `pc+2` et gardait l'ancien opcode. Les autres modèles CPU sont conservés.
  Un test modifie l'opcode déjà préfetché entre reset et MOVE D0,SR : le
  nouvel opcode doit s'exécuter, à 8 comme à 16 MHz. Les deux cas échouent
  aussi avec la variante expérimentale « lecture pc, résultat ignoré ».

- `Moira.h` / `MoiraDataflow_cpp.h` : hooks `willAccessBus(u32 addr, bool write, unsigned size)` et `didAccessBus`
  avant/après chaque cycle bus (deux pour un long). Le SYNC(4) entre les mots
  est séparé en 2+2 sans ajouter de cycles. Les implémentations par défaut sont
  vides ; NeoST s'en sert pour PRE_START et les 64 accès CPU non-hog d'Hatari.
  Direction et largeur décrivent chaque cycle (long = deux mots, ordre inversé
  conservé) : décision hit/miss MegaSTE et préalignement RAM avant SYNC(2).
  Le hit est latché avant les cycles, afin qu'une DMA ne change pas la donnée
  que le CPU avait déjà obtenue du cache.
- `Moira.h` / `MoiraExec_cpp.h` : `setBusLock` protège le read-modify-write TAS
  mémoire ; libération avant préfetch et sur exception. Le blitter peut ainsi
  reprendre sous-instruction sans casser l'atomicité de TAS.
- La copie de `MoiraConfig.h` générée par CMake active `MOIRA_WILL_EXECUTE` pour
  le traçage. Le hook existant trace avant l'instruction réelle, une seule fois
  par execute (garde NeoST), sans fausses instructions lors des IRQ/STOP.
- Le crédit de recouvrement CPU/blitter est détenu et sérialisé par `Cpu68k`
  (save-state v49), pas dans les structures du cœur Moira.

Validation : dix-sept sondes temporelles strictes contre Hatari, dont dix blitter
(tailles, ROM/RAM, HOG/partagé, MULU et TAS), tests TAS mémoire/D0 et reprise du
crédit après snapshot dans les deux modes. Le hook avant accès reçoit l'adresse
masquée de chaque mot (ordre inversé compris pour les écritures longues) :
l'alignement RAM est calculé au début du cycle avant SYNC(2), comme Hatari,
pas au callback médian après une éventuelle tranche blitter. BL5 pixel clos :
les 100 valeurs TADR de `blitter_timer` concordent avec Hatari, zéro pixel.
Le helper PRE_START ne sert que BLITTER ; la DMA conserve le dispatch BL4 par accès.

## Pin d'origine — retrouvé le 2026-08-28 (chantier A35)

Ce fichier décrivait les six patches locaux mais **n'enregistrait ni commit ni tag
upstream** : le fork n'était donc ni rebasable, ni comparable à l'amont. Le pin a été
retrouvé dans l'historique NeoST lui-même — la trace du sous-module y est encore, et
elle est reproductible :

```sh
# Le gitlink du sous-module, commit par commit, jusqu'à sa vendorisation :
for c in $(git log --format=%H -- extern/moira); do
    git ls-tree "$c" extern/moira | awk -v c="$c" '{print c, $2, $3}'
done
```

| Date | Commit NeoST | Gitlink Moira | Ce que c'est |
|------|--------------|---------------|--------------|
| 2026-06-01 | `6e7ab7a` (1ʳᵉ intégration) | **`1efd69467ca13b27b2fb40febd5cb31dbecdea5f`** | **LE PIN DE DÉPART** — avant tout patch local |
| 2026-06-16 | `a3b5d2c` | `10f77f6b…` | 1ᵉʳ commit du fork local |
| 2026-06-17 | `c19ba10` | `e4da3650…` | fork local (cité comme « introuvable » ci-dessus) |
| 2026-06-18 | `54f8faf` | `a1e52eca…` | **tip du fork local** au moment de la vendorisation |
| 2026-06-25 | `0b96cab` | — | vendorisation : l'arbre remplace le sous-module |

Donc : l'amont d'origine est **`1efd6946`** de `github.com/dirkwhoffmann/Moira`, et le
code vendorisé correspond au contenu du fork local à `a1e52ec` (dépôt disparu, d'où
l'impossibilité de rejouer son historique — mais son CONTENU est ici, dans
l'historique NeoST).

✅ **Vérifié le 2026-10-20** : `1efd6946` existe toujours chez l'amont et il est atteignable
depuis `master` (« Added .nojekyll », 2025-09-11). L'amont compte 11 commits de plus à
cette date, dont `f90fc50` (DIVU/DIVS, porté ci-dessus) ; les autres concernent
68020/68030, vAmiga et l'empreinte mémoire.

**Rebaser, désormais** : cloner l'amont au pin, appliquer le diff `Moira/` du fork
vendorisé, puis rejouer un par un les patches documentés dans ce fichier (chacun porte
son étalon de validation).

## Re-valider les patches HORS étalons ST — la question du `Cputester`

L'arbre upstream contient un `Cputester/` que la vendorisation a élagué (**~713 Mo de
corpus ADF** : c'est la raison de l'élagage, et elle tient toujours — ce corpus n'a rien
à faire dans l'historique d'un dépôt public de 100 Mo).

Aujourd'hui, les patches locaux ne sont validés QUE par les étalons ST du projet : un
patch qui casserait une instruction jamais exécutée par EmuTOS ni par nos démos
passerait inaperçu. La bonne réponse n'est pas de commettre 713 Mo — c'est la même que
pour l'oracle Hatari : **cloner hors de l'arbre, gitignoré**, et documenter la recette.

```sh
# Hors du dépôt NeoST, ou dans un chemin gitignoré :
git clone https://github.com/dirkwhoffmann/Moira /tmp/moira-upstream
git -C /tmp/moira-upstream checkout 1efd69467ca13b27b2fb40febd5cb31dbecdea5f
# Diff des sources compilées par NeoST — c'est l'inventaire EXACT des patches locaux :
diff -ru /tmp/moira-upstream/Moira extern/moira/Moira
```

Ce `diff` est le premier livrable utile : il transforme « des patches décrits en prose »
en une liste de hunks vérifiable.

**Évalué le 2026-10-20.** Le `Cputester/` amont est le cputester de Toni Wilen sur
disquettes Amiga (ADF/HDF), à exécuter dans vAmiga : inutilisable sur un ST, écarté.
L'outil retenu est `Runner/` : Moira contre Musashi sur opcodes et données aléatoires
(désassemblage, total de cycles hors TAS, SR, registres, écritures mémoire), tous
modèles CPU. `tools/run_moira_runner.sh` le bâtit contre la copie vendorisée
(clone sans extraction dans `extern/moira-upstream/`, gitignoré) ; `--upstream` ajoute
le témoin au pin. Résultat : tous les modèles PASSED, patches NeoST compris. Une
mutation de l'ALU (`EOR`) est rejetée (« DATA REGISTER MISMATCH »). Limite : les
cycles comparés sont des totaux de table, pas la position des cycles bus — ce banc
n'aurait pas vu la perte du correctif DIV ci-dessus.

## Contenu conservé

Seul `Moira/` (les sources compilées par NeoST), plus `LICENSE`, `README.md` et
`CMakeLists.txt` upstream (référence). L'arbre upstream complet — `Cputester/`
(~713 Mo de corpus ADF), `Documentation/`, `docs/`, `Runner/`, `Moira.xcodeproj/`
— a été **élagué** (inutile au build NeoST, qui ne compile que `Moira/*`).

## Patch local : `NEOST_IPLFETCH` (reconnaissance IPL différée)

Port fidèle de WinUAE `ipl_fetch_next` (mécanisme B). **OFF par défaut**
(`iplDelay4 == 0` ⇒ `pollIpl()` ≡ `reg.ipl = ipl`, byte-identique à l'upstream).
Activé via l'env `NEOST_IPLFETCH=1` côté NeoST. Détails et mesures :
`docs/MOIRA_WINUAE_CONVERGENCE.md` (mécanisme B).

Fichiers touchés vs upstream :
- `Moira/MoiraMacros.h` — `POLL_IPL` → `pollIpl()`
- `Moira/Moira.h` — membres `iplPrev`/`iplChangeClock`/`iplDelay4`/`iplDelay2`,
  méthodes `setIplDelay()` + `pollIpl()`
- `Moira/Moira.cpp` — historisation de la broche dans `setIPL`, règle 3-cas dans
  `pollIpl()`
- `Moira/Moira.cpp` — **gardes d'exception** (2026-07-03) : les chemins TRACE,
  PRIVILEGE-depuis-STOP et LOOPING de `execute()` passent par `processException`
  (un vecteur impair y jette `AddressError` → address error 68000, pas un abort) ;
  `processException` corrige le `throw df` (pointeur jamais rattrapé) et traite
  AddressError/BusError imbriquées comme **double faute → HALT**. Étalon :
  `trace_odd` (`tools/make_trace_odd_test.py`).

## Patch local : STOP niveau-sensible (2026-07-03)

Le 68000 compare IPL/masque **en continu** pendant un STOP (broches niveau-
sensibles). L'upstream ne re-teste `checkForIrq()` que sur `CHECK_IRQ`, posé au
CHANGEMENT de broche — une IRQ levée AVANT le `stop` (masquée par le SR d'alors,
démasquée par l'opérande du stop) n'était jamais re-testée : le CPU dormait
jusqu'au prochain changement de broche. Fix : dans la branche STOPPED
d'`execute()` (Moira.cpp), après `POLL_IPL`, re-armer `CHECK_IRQ` si
`reg.ipl > reg.sr.ipl || reg.ipl == 7` (NMI non masquable). Pendant : garde `!irqDeliverable()` sur le saut
d'attente STOP de `Cpu68k::run` (NeoST) — sans elle l'horloge était téléportée
au prochain événement et l'IRQ déjà prenable partait ~350 cyc trop tard. Cas
mesuré : raster « Timer B + stop #$2100 + HBL » de Super Hang-On (bande blanche
à l'horizon, 3 écritures palette par activation au lieu de 2, dérive +1 ligne
par segment). Étalons 19/19 + EL + Cuddly re-validés après fix.

## Patch local : STOP+8 — retenue d'IRQ de 4 cycles après STOP (2026-10-22)

Quand une IRQ est déjà pendante et que l'opérande du `stop` la démasque, le 68000
ne la prend pas à la fin du `stop` (+4) mais à l'itération suivante (+8) : le
microcode teste l'interruption AVANT d'écrire le nouveau masque (fx68k.sv :
`rInterrupt <= intPend` verrouillé au même T3 que `pswI`, nanomots 0x3A2/0x327,
et STOP se ré-exécute toutes les 4 cycles car `Ir2Ird` bloque IR←IRC ; Hatari
gencpu.c : `checkint()` avant `regs.sr = sr`, puis `do_cycles_stop(4)`). L'upstream
fait `setSR` puis `checkForIrq` immédiat → exception à STOP+4.
- `Moira.h` : membre `i64 stopGraceUntil {-1}` ; `MoiraExec_cpp.h`, `execStop<C68000>` :
  `stopGraceUntil = clock + 4` après `CYCLES_IP` ; `Moira.cpp`, `execute()` : `checkForIrq`
  retenu tant que `STOPPED && clock < stopGraceUntil`. Sérialisé par `Cpu68k` (v55).
- Mesuré sur la chaîne de Super Hang-On (Timer B → handler → `stop #$2100` → HBL
  pendante, sonde cartouche, 3 997 chaînes) : segment stop→exception 4 → 8, chaîne
  136 → 140 = Hatari. C'est ce +4 que la constante `g_iackMfp = 16` (au lieu de 12)
  compensait depuis le 2026-08-06.
- Complété le même jour : (a) réveil quantifié — une IRQ arrivant APRÈS l'entrée en
  STOP n'est prise qu'à la fin de l'itération de 4 cycles en cours (`(clock −
  stopGraceUntil) & 3 == 0`), comme fx68k et la ré-exécution de l'opcode chez Hatari ;
  la broche reste scrutée à chaque cycle. (b) Plus de cycle bus pendant STOP : l'opérande
  est pris dans IRC sans préfetch (`reg.pc += 2`), STOP = 4(0/0) ; les sorties de STOP
  (exception puis RTE) rechargent la file. Non porté : la synchronisation IPL à deux
  étages de fx68k (~2 cycles), du ressort de l'option `NEOST_IPLFETCH`.

## Patch local : reset gardé (2026-07-08)

Une bus/address error pendant le fetch des vecteurs de reset (SSP/PC à $0-$7,
ex. image ROM tronquée — `roms/tos106us.img` fait 192 Ko au lieu de 256) fuyait
hors de l'émulateur (`terminate called after throwing moira::BusError`), le
`processException` ne couvrant que les chemins d'`execute()`. Fidèle 68000 :
double faute au reset = **HALT** (cpu_halt(CPU_HALT_DOUBLE_FAULT) chez
WinUAE/Hatari). Fix : `Moira::reset<C>()` (Moira.cpp) enveloppe les
`read16OnReset` + prefetch dans un try → `halt()`. Étalons 19/19 re-validés.

## Patch local : watchpoints masqués au bus 24 bits (2026-07-11)

Le débogueur NeoST pose des watchpoints mémoire via `debugger.watchpoints`. Moira
teste l'accès dans `Moira::read<>`/`write<>` (`MoiraDataflow_cpp.h` — nommés
`peekM`/`pokeM` dans d'anciennes versions) avec l'adresse EA **non
masquée**, alors que l'accès réel juste en dessous utilise `addr & addrMask<C>()`
(24 bits). Un accès I/O en adressage court absolu (`$8001.w` → EA `$FFFF8001`) ne
matchait donc jamais un watchpoint posé sur `$FF8001`. Fix : masquer l'`addr` par
`addrMask<C>()` **avant** `watchpointMatches`/`didReachWatchpoint` (les 2 sites, lecture
et écriture). Court-circuité hors watchpoints (`flags & CHECK_WP &&`) → zéro impact en
marche normale. Vérifié : `--watch FF8001` (via `$8001.w`) et `--watch 10` (RAM directe)
se déclenchent ; self-tests + glue-selftest 31/31 intacts.

Toute modif future d'un fichier `Moira/` se commit **normalement** dans NeoST.

## Patch local : hooks d'IACK (`iackSyncBefore` / `iackSyncAfter`)

Le cycle d'interruption 68000 d'`execInterrupt<C68000>` avait ses temps d'attente codés en
dur (`SYNC(4)` avant l'IACK, `SYNC(4)` après). NeoST doit y placer la synchro **E-Clock**
d'Hatari (`M68000_WaitEClock`) au POINT D'IACK RÉEL — c'est ce qui fait émerger le motif
mod-20 des positions d'IRQ mesuré côté Hatari. Ajouter le délai en amont (ancien
`willInterrupt`) sur-comptait de +8 cycles (cf. `docs/MOIRA_WINUAE_CONVERGENCE.md`).

Fichiers touchés vs upstream :
- `Moira/Moira.h` — deux virtuelles `iackSyncBefore(u8)` / `iackSyncAfter(u8)`, valeur de
  repli 4/4 (≡ upstream si non surchargées).
- `Moira/MoiraExceptions_cpp.h` — `SYNC(4)` → `SYNC(iackSyncBefore(level))` et
  `SYNC(iackSyncAfter(level))` autour du cycle d'IACK.

NeoST les surcharge dans `NeostMoira` (`src/core/Cpu68k.cpp`), sous `NEOST_IACK_AT`
(défaut ON). ⚠ **Patch STRUCTURANT** : le retirer déverrouille le beam-sync (Enchanted
Land, Cuddly Demos, Lethal Xcess).

## Patch local : instruction illégale délégable (`illegalOpcodeHook`) (2026-10-01)

Le disque hôte GEMDOS (`--gemdos`) repose sur des opcodes « illégaux » magiques
($0008 GEMDOS, $0009 PEXEC, $000A SYSINIT) placés dans la cartouche système. NeoST les
interceptait dans `Cpu68k::run`, **avant** `execute()`, et remplaçait l'IRD par un NOP. Or
`execute()` arbitre les interruptions avant d'exécuter l'IRD : si une IRQ était prenable à
cette frontière, l'appel hôte était déjà servi, l'IRQ prise, et le PC empilé désignait encore
l'opcode magique, rejoué au `rte`. Résultat : un Fread servi deux fois et un bloc sauté en
silence (TOSFC, Verify sur C:). Hatari traite ces opcodes **dans** leur gestionnaire
d'instruction (`OpCode_GemDos`), donc une seule fois par exécution réelle. Le patch fait
de même.

Fichiers touchés vs upstream :
- `Moira/Moira.h` — virtuelle `illegalOpcodeHook(u16)`, valeur de repli `false` (≡ upstream).
- `Moira/MoiraExec_cpp.h` — `execIllegal` l'appelle avant `execException(ILLEGAL)` ;
  `true` → l'opcode est consommé comme un NOP (`prefetch<C, POLL>`, 4 cycles).

NeoST la surcharge dans `NeostMoira` (`src/core/Cpu68k.cpp`). Garde : auto-test série
`gemdos_irq` (`tools/make_gemdos_irq_test.py`), dont le verdict `gdforced` rend l'IRQ
prenable pile à la frontière de $0008.

Depuis l'épingle `57a7035f`, l'amont appelle au même endroit son délégué
`handleIllegal(opcode, pc)` ; un `true` avec `pc` inchangé y fait le même
`prefetch<C, POLL>()`. Les deux coexistent (`illegalOpcodeHook` d'abord, délégué amont
non surchargé) ; le remplacement du patch par une surcharge de `handleIllegal` est
ouvert au `TODO.md` § 9 (*Crochets amont à la place de patches locaux*).

## Patch local : diagnostic d'exception (`NEOST_EXC_DIAG`)

Instrumentation OFF par défaut (`std::getenv`, `static const` → évaluée une fois) qui date
au cycle les trois instants de la séquence d'exception : changement de la broche IPL
(`Moira.cpp`), entrée du cycle d'IACK (`MoiraExceptions_cpp.h`) et fin de `jumpToVector`
(`MoiraDataflow_cpp.h`, ligne `[JTV] nr=… clk=…`). Sert au diff cycle-à-cycle contre
l'oracle Hatari instrumenté (`[HPIN]`/`[HFETCH]`/`[HEXC]`). Aucun coût en marche normale.

## DIVS : valeurs absolues sans comportement indéfini (2026-10-20)

`cyclesDiv<C68000|C68010, DIVS>` et `setUndefinedDIVS` calculaient `abs(dividend)` sur un
`i32` : pour `0x80000000`, `abs(INT32_MIN)` est indéfini. clang et GCC prenaient des branches
différentes pour `0x80000000 / 0x8000` (banc `cpu_div_ram` : vert sous macOS, Δ = +136 cycles
sous Linux). Les valeurs absolues sont désormais calculées en non signé ; |−2³¹| >> 16 =
`0x8000` ≥ `0x8000` → débordement, comme `getDivs68kCycles` d'Hatari.


## Sauvegarde des caches du 68030

`Moira/Cache/Cache.h` expose les mots, les étiquettes, les bits de validité
et le dernier mot lu par le cache d’instructions. La restauration recalcule
les indicateurs d’activation et de gel depuis CACR. Le TT garde
ainsi le contenu vu par le processeur, même quand il diffère de la RAM.

`serializeStorage` (patch NeoST, `Cache.h`) transfère les mêmes champs que
`Cache::serialize`/`ICache::serialize` de l'amont depuis `57a7035f` (archive à
`operator<<`), dans un autre ordre (tableau par tableau, l'amont entrée par entrée) ; il reste tant que `StateArchive` ne parle pas ce protocole
(`TODO.md` § 9, *Sérialisation amont du cœur*).

### Sérialisation amont du cœur — analyse du 2026-11-30

Analyse sortie du `TODO.md` § 9 (item *Sérialisation amont du cœur*, P3 ⭘, cœur, toujours
ouvert là-bas). Les numéros « v71 » et « v72 » datent du 2026-11-30 : le format d'état a
changé depuis.

`Moira::serialize(A&)` (épingle `57a7035f`) transfère tout l'état du cœur ; NeoST garde son
format par champ (`serializeState`/`serialize030`, v71) et le patch
`Cache::serializeStorage`. L'amont n'est aujourd'hui qu'un témoin : `Cpu68k::coreChecksum()`
et le test « Moira amont — checksum témoin » (`neost-selftest`) vérifient qu'un rechargement
rend le même checksum. **Limite** : le témoin ne voit pas un champ resté à sa valeur de
départ des deux côtés (`loopModeDelay`, `fpu.unimp`, PMMU 040 : inertes sur M68000/M68030).
Depuis le Falcon à 68040 (format v88), `serialize040` (`src/core/Cpu68k.cpp`) sauve la PMMU
du 68040 et `fpu.unimp` ; seul `loopModeDelay` (68010, non instancié) reste hors état.

À décider : faire parler à `StateArchive` le protocole `operator<<` de l'amont (retire
`serializeStorage`, suit l'amont sans relecture champ par champ), en gardant les contrôles
de domaine de NeoST (`ar.check`) et le refus d'une autre version (nouveau format, v72).
L'amont rejette aussi un état d'une autre version de Moira (`SnapshotError`).

## MC68030 : défaut de prefetch, adresse de l'étage B et cible d'un changement de flot (2026-12-04)

Avant : la trame $B d'un défaut sur le flot d'instructions (SSW FB + RB) portait 0 à
SP + $24. Et un défaut au rechargement de la cible d'un RTE, RTS, JMP… remettait les
registres d'avant l'instruction : la trame portait le SR et le PC de l'instruction de saut.

[B] MC68030UM 3e éd. (sha256 `ec2a2e6c…`), § 8.2 p. 8-27 : « A bus error occurring during an
instruction stream access is not processed until the processor attempts to use the
information » ; « For the long format, the long word at SP + $24 contains the address of
the stage B word ». [D] Hatari `cpu/cpummu030.c:1879 @ 36a8acf0` : `mm030_stageb_address`
reçoit l'adresse de la faute, écrite par `newcpu_common.c:1578-1580`.
Le même paragraphe ajoute : « Bus errors reported by the on-chip MMU are also processed
immediately » ; aucune phrase du manuel ne fixe le SR et le PC empilés quand la faute frappe
la cible d'un RTE. Ce choix-là (SR chargé, PC = cible) est donc [C] : contrat du gestionnaire
de NetBSD (`sys/arch/atari/atari/locore.s` @ netbsd-11, `Lbe0`-`Lbe10`), qui choisit
l'espace d'après le SR empilé et tourne sur de vrais TT. Ce qui le trancherait : la trame
relevée sur un vrai 68030 (RTE vers une page invalide).

Patch : `writeStackFrame1011` reçoit `stageBAddr` ; `execBusError` (68030) y met l'adresse
logique du prefetch fautif quand FB ou FC est posé, 0 sinon. `fullPrefetchAt` (68030 seul)
marque `BusError::atTarget` et la cible ; `processException` ne restaure alors pas les
registres : PC et PC0 = cible, SR celui que l'instruction a chargé, trame $B ordinaire,
et le RTE du gestionnaire reprend à la cible. Aucun état, `serialize030` inchangé.

Effet observé : NetBSD 11.1/atari (noyau ATARITT, `loadbsd.ttp`) paniquait « MMU fault » au
premier `init` : `vm_fault(kernel_map, 0)`, PC $25AE (RTE de `rei`). Son gestionnaire
(`atari/locore.s`, `Lbe4`) prend l'adresse de l'étage B comme adresse de la faute et le SR
empilé pour choisir l'espace. Après le patch, `init` et l'installeur démarrent.
[F] Avec la MMU active, un défaut de bus de l'hôte sur un prefetch porte l'adresse physique ;
seule la MMU fournit ici l'adresse logique. [F] Le second mot à la cible (cible + 2) faute
aussi avec PC = cible, sans attendre son usage.
Portée (relecture du 2026-12-04) : seuls les appelants de `fullPrefetchAt` étaient
concernés (RTE, RTR, RTS, JMP, BRA, Bcc, DBcc) et la branche « FC » de `stageBAddr` était
morte. Étendu le 2026-12-05 à JSR, BSR, RTD et au saut vers un gestionnaire d'exception,
étage C compris (section « défaut à la cible de JSR, BSR, RTD… » plus haut).

Garde : `neost-selftest`, « 68030 sous PMMU » (`tests/tt_mmu030_logic.cpp`), cas 3 : RTE vers
une page utilisateur absente, trame relevée par le gestionnaire (SR utilisateur, PC = cible,
FB + RB, étage B = cible), page validée, code utilisateur exécuté.

## MC68030 : MOVE et MOVEA au tableau du 68030 (2026-12-10)

Le cœur `C68020` comptait MOVE et MOVEA du 68030 avec la colonne « 20 » des tables, celle du
68020. [B] MC68030UM 3e éd. (`extern/datasheets/MC68030_UM_3ed_1990.pdf`, sha256
`ec2a2e6c…f08d185d`), § 11.6.1 p. 11-26 (fea, cas cache) et § 11.6.6 p. 11-37 (MOVE) : la
durée d'un MOVE vaut le fea de la source plus le coût de la destination (vers Dn/An 2 ;
registre vers (An)/(An)+ 3, EA 4 ; vers -(An) 4 ; EA vers (d16,An) et (xxx).W 4 ; vers
(xxx).L et (d8,An,Xn) 6). Relevé automatique du 2026-12-10 : la colonne 68020 dépasse ce
tableau dans 225 cases des 9 gestionnaires (une horloge par accès mémoire, source lue ou
destination écrite ; justes : (xxx).W/.L vers Dn et registre vers (xxx).W/.L).

Patch : `Moira::feaCache030<M,S>()`, `moveCache030<M,S>(registre, EA)` et `is030()`
(`Moira.h`) ; dans les 9 gestionnaires, la table est remplacée par
`CYCLES_68020(moveCache030<M, S>(…))` quand `C == C68020` et que le modèle est M68030 ou
M68EC030 (comme le patch de BRA). La remise du cache de données (`readOp`) s'applique
ensuite comme avant. [F] Format complet de l'extension : compté comme le format bref, comme
la colonne 68020. Recouvrement tête/queue toujours absent.

Mesure : `tools/run_bus030_bench.py`, cas `dc_rw4` : 5,03 → 4,02 horloges par
`move.w (a0),d2` servi par le cache ([A] NemBench sur un Falcon de série : ~3,9) ; Entracte
inchangé (16 793 tours, dans sa fenêtre). CoreMark Falcon 16 MHz ST haute 5,995 → 6,178
(fer 6,49). Le port hôte du DSP passe à deux attentes par octet (`kDspHostBusCycle`,
`Cpu68k.cpp`) : avec une seule, la rafale de `run_falcon_dsp.py` (cas 5) écrase un mot ;
Warum, Autowaschen Verboten, Sonolumineszenz et Lockup : aucun écrasement. Garde :
`neost-selftest`, `testFalconMoveCache` (`tests/bus030_logic.cpp`).

## MC68030, recouvrement interne de MOVE.W (2026-12-10)

Pour une source et une destination (An) ou (An)+, avec le cache d’instructions actif,
`readMoveSourceForIndirectDst` compte le recouvrement entre la fin de la lecture et le début
de l’écriture selon MC68030 UM § 11.3.4 (équation 11-2), § 11.5 et § 11.6.
La tête de deux horloges recouvre une horloge de lecture, ou deux avec attente. `MOVE.L` suit depuis le 2026-12-28, avec une
horloge : [A] NemBench sur le Falcon de Xerus, copie 32 bits à 3,336 Mo/s, comme NeoST (3,159 avant, 3,515 avec deux). Sur un port
de 32 bits (TT), la copie de NemBench ne change pas.
Une lecture servie par le cache de données bénéficie déjà de sa remise. La reprise
d’un cycle de donnée terminé suit le chemin habituel. Le test `testFalconDspWordRead`
vérifie deux transferts par mot entre port DSP et RAM. La copie longue est jugée par
`tools/run_nembench.py`.

## ~~MC68040 : écriture fautive terminée, pas relancée~~ et ~~MMU : accès à cheval sur deux pages~~ (2026-12-09)

Deux patches locaux du 2026-12-09 (`2d238cee`), intégrés par l'amont le même jour sous une
forme réécrite (PR #61 et #62, épingle `8668f3d8`) : ce ne sont plus des patches NeoST. Voir
« Mise à jour amont du 2026-12-09 » en tête de fichier pour ce qui a changé entre la copie
locale et la version fusionnée. Le récit de la panne de `ld.so` qui les a motivés (relogement
appliqué deux fois, `nonzero padding in e_ident`) reste dans
[`docs/archive/CHANGELOG_0.7.md`](../../docs/archive/CHANGELOG_0.7.md#2026-12-09--linuxm68k-sur-falcon030-falcon-à-68040-et-tt030),
entrée « 2026-12-09 — Linux/m68k sur Falcon030, Falcon à 68040 et TT030 » (le bourrage `e_ident` y est décrit sans
le message littéral).

## MC68030, registres de traduction transparente avec TC.E à zéro

[B] MC68030UM § 9.7.3. `Moira::translate` laisse le 68030 évaluer TT0 et TT1
lorsque la traduction de pages est coupée. `MMU030::translate` renvoie alors
l’adresse directement en cas d’absence de correspondance. DSPBench 3.0b sur
Falcon termine avec TC à zéro et TT1.CI couvrant le port hôte du DSP.
Correctif du 2026-12-10 : TT0/TT1.CI pris en compte avec TC.E à zéro avant tout
accès aux tables ; contrôle par le compteur MFP du Falcon et DSPBench 3.0b.
Le test de régression est dans `tests/tt_ciin_logic.cpp`.

## MC68030, immédiats vers registre de données (2026-12-11)

`execAddiRg`, `execAndiRg` et `execCmpiRg` incluent la lecture immédiate
pour ADDI, SUBI, ANDI, ORI, EORI et CMPI. [B] MC68030 UM, 3e éd.,
§ 11.6.9 et § 11.6.2 : les deux horloges d’opération s’ajoutent aux deux
ou quatre du champ immédiat, dont la queue est nulle. Le test
`testTtImmediateRegister` chronomètre la séquence en cache.

## MC68030, transferts MOVEP (2026-12-11)

`execMovepDxEa` et `execMovepEaDx` appliquent les durées du MC68030 UM,
3e éd., § 11.6.7, soit 10 horloges pour MOVEP.W et 14 pour MOVEP.L,
déplacement compris. `testTtMovepStRam` vérifie les deux sens en ST-RAM.

## MC68030, comparaisons et appels de sous-programmes (2026-12-11)

Dans la recherche d’un élément de CoreMark, `CMP.W (2,A1),D0` utilise le
calcul d’adresse de 4 horloges et l’opération de 2 horloges du MC68030 UM
(3e éd., § 11.6.1 et 11.6.8). Le cache D retire une horloge en cas de hit
(§ 11.4). CMPA utilise la même adresse avec une opération de 4 horloges.
La correction couvre les modes indirects par registre, avec déplacement et
avec index bref dont la table 68020 diffère.

Pour les appels en cache, le § 11.6.16 donne 6 horloges pour BSR et 9 pour
RTS. JSR ajoute au temps d’opération de 4 horloges le calcul de cible du
§ 11.6.5 (2 pour (An) et les modes absolus, 4 avec déplacement, 6 avec
index bref). Le format indexé complet reste à vérifier. Les tests
`testTtCompareDisplacement` et `testTtSubroutineStack` chronomètrent
les comparaisons et les allers-retours sur une pile alignée en TT-RAM.

## MC68030, autres familles au tableau du manuel (2026-12-27)

Même défaut que MOVE le 2026-12-10 : la colonne 68020 compte une horloge de plus par accès mémoire.
[B] MC68030 UM, 3e éd. (sha256 `ec2a2e6c…`), cas cache, tableaux relus en image. Quand le modèle est M68030 ou
M68EC030, le gestionnaire remplace sa table par `CYCLES_68020(adresse + opération)` ; les autres modèles gardent la leur.

| Adresse (`Moira.h`) | Tableau | Gestionnaires |
| --- | --- | --- |
| `feaCache030` | § 11.6.1 | ADD, SUB, AND, OR, EOR, CMP, ADDA, SUBA, CMPA, ADDQ, SUBQ, NEG, NEGX, NOT, TST, bits `Dn,<ea>`, décalages en mémoire, MOVE vers CCR et SR |
| `fieaCache030` | § 11.6.2 | ADDI, SUBI, ANDI, ORI, EORI, CMPI, bits `#,<ea>` |
| `ceaCache030` | § 11.6.3 | CLR, Scc, TAS, LEA, PEA, MOVE depuis CCR et SR |
| `cieaWord030` | § 11.6.4 | MOVEM |
| `jeaCache030` | § 11.6.5 | JMP |
| durée fixe | § 11.6.7, 11.6.10, 11.6.16 | ABCD, SBCD, ADDX, SUBX et CMPM en mémoire, EXG, LINK, UNLK, RTR, MOVE USP |

Trois écarts étaient d'une autre nature :

- **Décalages de registre** (§ 11.6.12, p. 11-45) : Moira ajoutait le nombre de bits à la durée. Le manuel dit qu'elle n'en
  dépend pas, sauf LSd et ASR quand le compte dépasse la taille de la donnée. `LSL.L D0,D1` vaut 6 horloges pour tout compte
  jusqu'à 32. Avec un compte immédiat : LSd et ASR 4, ASL et ROd 6, ROXd 12.
- **Adressages doublement indirects** (§ 11.6.1, p. 11-27) : `penaltyCycles` comptait une horloge de trop par indirection.
  `eaFull` retient le format complet pour les tableaux cea et ciea, dont la base y vaut 2 horloges de plus.
  Depuis le 2027-01-01, `computeEAbrief` le remet à faux : il restait vrai après le premier format complet, et
  chaque LEA ou MOVEM indexé bref coûtait ensuite 2 horloges de trop.
  Depuis le 2026-12-28, un déplacement de 16 bits sur An ou PC, sans index dans les crochets, coûte 2 horloges de
  moins que `(d16,B)`, comme l'impriment les lignes `(d16,An)`, `(d16,An,Xn)` et `([d16,An]…)` des quatre tableaux.
- **MOVEM** : le calcul d'adresse, que `Cpu68k.cpp` ajoutait au premier accès du bus, est dans la durée. Une lecture de la
  pile servie par le cache de données le paie donc aussi (12 + 4n pour `(An)+`). En écriture, `-(An)` coûte 2 et non 4.

`cmpEaAdjustment030` disparaît, CMP et CMPA passant par `feaCache030`.

**CHK, CHK2, CMP2, CAS, CAS2, MOVES et champs de bits (2026-12-28)** : § 11.6.7 p. 11-39 (MOVES, ciea + 7 en lecture, + 5 en écriture),
§ 11.6.8 p. 11-41 (CMP2, fiea + 20), § 11.6.14 p. 11-47 (champs de bits, ciea en mémoire, quatre ou cinq octets) et § 11.6.16
p. 11-49 (CHK fea + 8, CHK2 fiea + 18, exception prise 28 et 40 ; CAS ciea + 13 ou + 11). CAS2 prend 24 horloges en cache dans les deux cas,
sans temps de calcul d'adresse supplémentaire. Le signe « + » du tableau indique un maximum pour CAS2, CHK2 et
l'exception de CHK. `testFalconCasMovesChk` sépare ces durées des attentes de la ST-RAM.

**Multiplications et divisions** (§ 11.6.8, p. 11-41) : MUL.L 44, DIVS.W 56, DIVU.W 44, DIVS.L 90 et DIVU.L 78 (la colonne 68020
comptait 84 pour les deux), plus `feaCache030` en `.W` ou `fieaCache030` en `.L`. [B] Le manuel donne des maxima, le temps réel dépend
des données. MUL.W y vaut 28 ; un Falcon de série en met 26 pour `MULU.W D1,Dn` avec D1 = 2 ([A] rapporté : NemBench 2.1, 0,616 Mips
et 8,007 Mips pour une instruction de 2 horloges, Xerus, atari-forum p. 212022). [F] `mulWord030` = 27, entre les deux
(`TODO.md`, « 68030 : durée réelle des multiplications et divisions »).

Garde : `testFalconFamilies` (`tests/bus030_logic.cpp`), 27 instructions en cache. `syncCyclePenalty` n'avance l'horloge que
d'un nombre pair : une durée impaire se mesure sur deux exécutions, et cinq anciennes attentes ont été reprises ainsi.

Mesures, avant → après : GEMBench 6 ([A] rapporté, exxos), Falcon VDI Graphics +7,1 → +2,1 % et Enquire +3,6 → +2,3 % ; TT
Blitting +13,1 → +3,3 % sans cache et +17,2 → −3,7 % avec. En sens inverse, Falcon Dialog −1,0 → −2,4 %, VDI Text
0 → −2,1 % et RAM −3,6 → −4,7 % ; TT RAM +0,7 → +3,9 % sans cache. Entracte : 16 795 tours, dans sa fenêtre. CoreMark Falcon
16 MHz ST haute : 6,099 → 6,003, puis 6,041 avec les multiplications et divisions (fer 6,49).

## MC68000, erreur d'adresse et TAS fautif d'après un STE réel (2026-12-28)

[A] Tables de Dio, STE, 2013 (Atari-Forum p228066 à p228069), rejouées par `tests/dio_ste_logic.cpp`.

- **`execAddressError`** : le `SYNC(2)` revient avant la trame, à la place que lui donne l'amont. Le patch du
  2026-11-28 le reportait après, ce qui coûtait quatre cycles de trop sur le STE. [D] fx68k @ `0602ee46` donne les mêmes
  dates sur vingt instructions. Un patch local de moins.
- **`execTasEa`** : après une faute de lecture, le PC empilé ne compte que l'opcode et les adresses absolues. NeoST ne le
  corrigeait qu'en absolu long ; la correction couvre tous les modes, sauf `-(An)` qui garde l'incrément.
- `execTasEa` : `SYNC(1)` avant la trame d'une faute de lecture. [A] Dio, `TAS -(An)` ; [D] fx68k @ `0602ee46`, 15 cycles contre 14.

## MC68030 : cache de données, opérandes relatifs au PC et code de fonction (2026-12-31)

[B] MC68030UM 3e éd. (sha256 `ec2a2e6c…`), § 6.1.2, p. 6-6 : le cache de données garde les références de tout espace sauf
l'espace CPU, « including those references made with PC relative addressing modes », et l'étiquette de chaque ligne contient
FC0, FC1 et FC2. Le cache d'instructions ne compare que FC2 (§ 6.1.1, p. 6-6). Moira faisait passer les opérandes relatifs au
PC à côté du cache et n'y comparait que FC2.

- `MoiraDataflow_cpp.h`, `read` : une lecture `AddrSpace::PROG` marquée `pcRelData` passe par `readDataCache`. Le flux
  d'instructions n'y passe pas.
- `Cache/Cache.h` et `Cache.cpp` : l'étiquette reçoit FC2 (instructions) ou FC2-FC0 (données). `writeDataCache` transmet le code entier.
- État : format 115. `DCache::serializeStorage` convertit les étiquettes plus anciennes (FC 5 ou 1, seules lectures alors en cache).

[C] Contrat d'un logiciel réel : l'interruption du Timer B d'Enraged (Avena, 1995) lit un pointeur par `(d16,PC)`, puis
décompte une variable de la même ligne ; le changement d'étiquette lui fait relire la mémoire (`docs/CASE_STUDIES.md`).
Garde : `testFalconPcRelativeDataCache` (`tests/bus030_logic.cpp`). Le 68000, le 68010 et le 68040 ne changent pas.
