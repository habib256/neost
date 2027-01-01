# Le mode serveur de `neost-headless` : piloter NeoST depuis l'extérieur

(c) 2026 VERHILLE Arnaud — projet NeoST.

`neost-headless --server` remplace la boucle `--frames` par une **boucle de commandes** sur
stdin/stdout : un **programme tiers** (serveur MCP, harnais de test, fuzzer, explorateur
d'états) conduit la machine de façon **reproductible** — il injecte des entrées trame par
trame, observe l'écran et quelques variables, sauvegarde puis reprend un état, recommence.

Ouvrir ce document pour :

- **écrire un client** : [Spécification du protocole](#spécification-du-protocole-pour-écrire-un-client) ;
- **déboguer un programme au tuyau** (points d'arrêt, pas à pas, registres, symboles, carte de
  chaleur) : [Commandes de débogage](#commandes-de-débogage) ;
- **comparer NeoST à Hatari** sur un même script d'entrées :
  [§ 9, oracle différentiel](#9-oracle-différentiel--toolsdrive_oraclepy) ;
- **brancher un agent par MCP** : [§ 12](#12-serveur-mcp--toolsneost_mcppy).

Il porte aussi le contrat de déterminisme (§ 1), les coûts mesurés (§ 2), les injections et
les sondes de la ligne de commande (§ 3 et § 4), la boucle d'exploration sans serveur et sa
recette datée sur Rick Dangerous (§ 6 et § 7), les pièges du headless piloté (§ 8), la
recherche des variables d'un jeu (§ 10) et ce qu'il faut joindre à un rapport de divergence
(§ 11).

Les outils `tools/drive*.py` sont des clients d'exemple du mode serveur. Ils sont nés d'un
premier usage : brancher un moteur d'exploration d'états
([OpenDST](https://github.com/pingidentity/opendst), Yannick Lecaillez) sur un jeu Atari ST,
façon [Go-Explore](https://www.uber.com/fr/en/blog/go-explore/).

⚠ **Aucune ROM TOS ni image de jeu ne peut être fournie avec NeoST.** EmuTOS mis à part
(livré, libre), il faut ses propres dumps. Les recettes ci-dessous nomment des fichiers qui
ne sont pas redistribuables.

## 0. Démarrer en cinq commandes

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j      # 1. bâtir
python3 tools/drive.py                                                 # 2. le menu
python3 tools/drive.py server roms/etos192fr.img --machine st --disk jeu.st --fastfdc \
        --probe x=1A34:2 --probe ammo=1A40:1                              # 3. un serveur
#   → sur son stdin :  hello / run 2000 / save 0 / play "R*30 [DF]*8" / observe / load 0 / quit
python3 tools/drive.py memdiff --rom … --disk … --load-state cell0.state --input "R*30"
                                                                         # 4. trouver les variables
python3 tools/drive.py explore --rom … --disk … --load-state cell0.state \
        --cell-from probes --probe x=1A34:2 --iterations 200             # 5. explorer
```

Tout est piloté par **`tools/drive.py`** — un verbe, le reste de la ligne passe à l'outil :

| verbe | ce que ça fait | section |
|---|---|---|
| `server` | `neost-headless --server` : la machine au bout d'un tuyau | [§ 5](#5-le-mode-serveur----server) |
| `memdiff` | **trouver les variables du jeu en RAM** par diff d'états (position, munitions…) | [§ 10](#10-trouver-les-variables-dun-jeu-et-explorer--memdiff-explore) |
| `explore` | boucle Go-Explore minimale (archive de cellules) | [§ 10](#10-trouver-les-variables-dun-jeu-et-explorer--memdiff-explore) |
| `oracle` | rejouer le même script sous NeoST **et** Hatari, comparer | [§ 9](#9-oracle-différentiel--toolsdrive_oraclepy) |
| `compile` | compiler un script joystick en masques (un octet par trame) | [§ 3](#3-injecter-les-entrées) |
| `equiv` | le verdict : le serveur rend exactement ce que rend la boucle `--frames` | [équivalence](#équivalence-avec-la-boucle---frames-vérifiée-en-ci) |
| `hatari` | installer l'oracle Hatari épinglé, patch NeoST appliqué | [§ 9](#9-oracle-différentiel--toolsdrive_oraclepy) |
| `doc` | où lire quoi | — |

Le client Java (ou autre) est à écrire côté planner : le **contrat du protocole**
([Spécification du protocole](#spécification-du-protocole-pour-écrire-un-client)) est
exhaustif et sans dépendance au C++ — c'est tout ce qu'il faut.

## 1. Le contrat de déterminisme

NeoST est déterministe **à configuration figée**. Le déterminisme n'est pas une propriété
absolue de l'émulateur, c'est une propriété du couple (binaire, configuration). À figer,
une fois pour toutes, pour toute la durée d'une campagne :

| À figer | Pourquoi |
|---|---|
| la révision de NeoST (un tag, pas `main`) | le projet bouge vite ; une datation qui change déplace tout |
| `--machine`, `--mem`, la ROM TOS | `adjustMachineForTos` peut rétrograder la machine ; la ROM fixe aussi 50/60 Hz |
| l'image disque, `--fastfdc` | le FDC rapide change les temps de chargement, donc les trames |
| l'absence de tout accès hôte | voir ci-dessous |
| les variables `NEOST_*` du processus, dont `NEOST_IPLFETCH` | `NEOST_IPLFETCH` reste propre au processus : un `load` (ou `--load-state`) ignore les seuils écrits dans l'état et applique ceux de l'environnement courant |

**Interdit pendant une campagne** — ces options branchent le monde extérieur, donc
l'horloge murale et le réseau, et détruisent la reproductibilité : `--slirp`,
`--slirp-restricted`, `--modem`, `--midi-net` et `--ethernec`/`--netusbee` avec un vrai
backend. Elles sont toutes **OFF par défaut** : il suffit de ne pas les demander.

**Lecteur GEMDOS hôte (`--gemdos`)** : permis, à condition de figer aussi le dossier. Le
chemin absolu du montage entre dans l'état, et les dates que l'invité lit (Fsfirst,
Fdatime) sont celles des fichiers hôtes — la convention d'Hatari. Un fichier que l'invité
CRÉE prend l'heure de l'horloge émulée (figée ci-dessous), un Fwrite ne change pas la date
d'un fichier (comme le TOS, qui ne la pose qu'à la création et par Fdatime) : deux runs
identiques donnent le même état. À préparer donc : le même chemin, les mêmes fichiers avec
les mêmes dates (`cp -p`, `touch -t`), un dossier remis à neuf avant chaque run, et le
même fuseau horaire sur l'hôte (les dates GEMDOS sont en heure locale). `--gemdos-ro`
protège le dossier en écriture (EWRPRO), utile pour rejouer sans le remettre à neuf.

`neost-headless` fige les horloges IKBD, RTC et UltraSatan au 1er janvier 2026, 12 h. `--state-hash-every N` hache l'état complet, et la première ligne qui diffère date une perte de déterminisme. `tools/run_determinism.py` le contrôle au palier `fast`, reprise de save-state comprise.

Vérification en une commande, à refaire après tout changement de configuration :

```sh
./build/neost-headless <rom> --machine st --disk <image> --fastfdc \
    --frames 900 --save-state-test
# → [save-state-det] screen OK (identical) | re-serialized state OK (identical)
```

Ce test fait le vrai travail : il exécute N trames, sauvegarde, poursuit 200 trames, puis
**restaure et rejoue les mêmes 200 trames**. L'état re-sérialisé ET l'écran doivent être
identiques — c'est exactement la primitive dont dépend une archive de cellules.

## 2. Coûts mesurés : trame, save, load, itération

Mesures sur un cœur (Linux x86-64, build Release), sur le boot d'un jeu réel (Rick Dangerous,
900 trames, `--fastfdc`), relevées le 2026-09-04 ; reprise et sauvegarde d'un état
re-mesurées le 2026-09-05 sur le code publié, machine au repos. Ce tableau fait foi pour tout
le document.

| Grandeur | Valeur |
|---|---|
| Une trame | **1,45 ms** (EmuTOS au bureau comme Rick Dangerous en jeu — mesuré dans les deux cas) |
| Reproductibilité | deux exécutions → PPM **et** dump de 32 Ko de RAM au **même md5** |
| Save-state | **1,35 Mo** en 512 Ko de RAM (non compressé) |
| Reprise d'un état | **5,1 ms** (`load` en mémoire) |
| Sauvegarde d'un état | **3,1 ms** |
| Itération « reprise + 60 trames + sauvegarde » | 5,1 + 60 × 1,45 + 3,1 ≈ **95 ms**, dont **91 %** d'émulation pure |

Une itération d'exploration coûte donc quelques dizaines de millisecondes, dominées par
l'émulation elle-même. Les itérations sont indépendantes : elles se parallélisent en
lançant N processus (ou N serveurs).

Valeurs d'avant la table de CRC-32 et histoire de cette optimisation :
[CHANGELOG 0.6, « Pilotage externe déterministe de NeoST »](archive/CHANGELOG_0.6.md#pilotage-externe-déterministe-de-neost-2026-09-04).

### Ce que le serveur fait gagner

Itérations par seconde, un cœur :

| Itération | Ligne de commande | Serveur |
|---|---|---|
| reprise seule | 129/s | **249/s** |
| reprise + 5 trames | 79/s | **109/s** |
| reprise + 60 trames + sauvegarde | 15,1/s | **16,3/s** |

Rapport mesuré sur Rick Dangerous en jeu, sur une lignée du code antérieure au tableau
ci-dessus : c'est le **rapport** entre les deux colonnes qui compte, pas les valeurs absolues.
Le serveur gagne franchement sur les **rollouts courts** et sur les boucles qui sauvegardent
beaucoup, et presque rien quand l'émulation domine : à 1,45 ms la trame, 60 trames coûtent
87 ms qu'aucune tuyauterie ne fera disparaître.

## 3. Injecter les entrées

### Scripts joystick — `--joy-script N "SCRIPT"`, `--joy-script-file N FICHIER`

Un token = une trame, à partir de la trame N : `U` `D` `L` `R` `F`, neutre `.`, combinaison
`[UF]`, masque brut `[$88]`, répétition `TOKEN*N`. Tableau de la grammaire :
[DEV § Débogage headless](../DEV.md#débogage-headless-loutil-n1) ; implémentation et raisons
du choix : [`src/util/JoyScript.hpp`](../src/util/JoyScript.hpp), grammaire testée par
`neost-selftest`. Un script fautif est **refusé avant le démarrage de la machine**, avec un
message.

⚠ Deux ruptures assumées avec l'ancien parseur : un caractère inconnu **refuse le run avant
le boot** (il valait « neutre »), et les minuscules `u/d/l/r/f` valent la direction (elles
valaient « neutre »). Une recette archivée avec un caractère de remplissage doit être
réécrite avec `.`.

Les combinaisons ne sont pas un confort : sans elles, un jeu d'action est injouable. Dans
Rick Dangerous, le tir est feu+haut et la dynamite feu+bas. Vérifié au niveau 1, au bout de la recette du
[§ 7](#7-recette-vérifiée--rick-dangerous-jusquen-jeu) : le feu **seul** ne fait rien à ce
point du niveau, et `D` seul non plus — mais `[DF]` (dynamite) produit un écran distinct des
deux, et `[$82]` donne le **même hachage** que `[DF]`, aux deux notations près. C'est la
preuve de bout en bout que la combinaison atteint bien la machine.

Autres injections datées : `--joy-at N MASQUE` (état tenu), `--keys-at N "STR"`,
`--key-down`/`--key-up` (touche tenue), `--mouse-at N "SCRIPT"`.

## 4. Observer — `--probe`, `--probe-every`, `--hash-ram`

```sh
--probe rick_x=1A34:2 --probe ammo=1A40:1 --probe-every 10 --hash-ram 1A00:200
```

Émet sur **stdout** une ligne par échantillon, format stable et bête à analyser :

```
probe frame=120 screen=b8226b05dc894991 ram=5c1c18311829437f rick_x=0x0058 ammo=0x06
```

- `NOM=ADRESSE:LONGUEUR` — longueur 1, 2 ou 4 octets, big-endian (68000) ; adresse en hexa
  (`$`/`0x` optionnels) ; `NOM=` optionnel. Option **répétable**.
- `screen=` — FNV-1a 64 bits du framebuffer décodé : une **clé de cellule** prête à
  l'emploi, sans sortir la moindre image.
- `ram=` (`--hash-ram ADR:LEN`, les deux en hexa) — même hachage sur une tranche de RAM :
  clé plus fine que l'écran, qui ignore l'état caché.
- L'échantillon de la trame `N` est l'état **après N trames exécutées**, avant les
  injections de la trame courante — c'est ce que « voyait » la machine au moment où le
  pilote a décidé de l'entrée suivante. Un dernier échantillon est toujours émis à la fin
  du run, sur l'état que `--save-state` grave.

**Les sondes sont sans effet de bord** : lecture par `Bus::peek8`, comme un débogueur — ni
dispatch MMIO, ni wait state, ni bus error. Une sonde ne doit rien changer à ce qu'elle
observe, sinon elle détruit le déterminisme qu'elle sert à mesurer. Contrepartie assumée :
**l'espace I/O `$FF8000+` n'est pas sondable** (il se lit `$FF`). Pour observer une puce,
c'est `--dump-at` ou `--trace`.

Vérifié : `--probe-every 1` sur 900 trames, avec hachage de 512 Ko de RAM à chaque trame,
rend **exactement la même capture d'écran** qu'un run sans sonde.

⚠ Les échantillons sortent sur **stdout** (vidée à chaque ligne, pour un pilote qui lit au
fil de l'eau), les journaux sur **stderr**. Ne pas combiner avec `--trace -`, qui écrit aussi
sur stdout.

## 5. Le mode serveur — `--server`

`--server` remplace la boucle `--frames` par une **boucle de commandes** : une commande par
ligne sur stdin, une réponse par ligne sur stdout (`ok …` ou `err …`). Le processus vit, la
ROM n'est chargée qu'une fois, et les états tiennent dans des **emplacements en mémoire**.

Commandes, réponses et bornes :
[Spécification du protocole](#spécification-du-protocole-pour-écrire-un-client). Points
d'arrêt, pas à pas, registres, symboles et carte de chaleur :
[Commandes de débogage](#commandes-de-débogage).

`run`, `play`, `load` et `observe` répondent avec **les champs d'observation** (`frame=`,
`screen=`, `ram=`, sondes) : un rollout entier ne coûte qu'un aller-retour.

```
$ printf 'hello\nplay R*20 [DF]*8\nsave 0\nrun 40\nload 0\nquit\n' \
      | ./build/neost-headless <rom> --machine st --disk <jeu> --fastfdc \
                               --probe x=1A34:2 --server
ok neost=… machine=st ram=512k tos=… disk=… … fastfdc=1 … commit=… built=…
ok frame=28 screen=7520a6b0409ae583 x=0x0058
ok bytes=1349097
ok frame=68 screen=… x=0x0071
ok frame=28 screen=7520a6b0409ae583 x=0x0058
ok bye
```

### Options refusées au démarrage

Refusé avec le code 2, avant le boot : ce que seule la boucle `--frames` applique —
entrées datées (`--keys`, `--keys-at`, `--scancode-at`, `--key-down/up`, `--joy-at`,
`--joy-script*`, `--mouse-at`, `--disk-at`, `--reset-at`, `--button-at`), `--loopback*`,
`--walk-mouse`, arrêts (`--break`, `--watch`, `--break-sym`, `--until-pc` : le serveur a ses
commandes `break`, `watch` et `cont`), empreintes
périodiques (`--state-hash-every`, `--arch-hash-every`), `--trace-from`, et les pompes
hôte réseau. Les sorties de fin
de run (`--screenshot`, `--save-state`…) restent seulement signalées. Un média demandé et
introuvable (`--disk`, `--acsi`, `--sd1/2`, `--gemdos`, `--cart`) empêche le démarrage.

### Équivalence avec la boucle `--frames`, vérifiée en CI

Une session serveur rend exactement ce que rend la boucle
`--frames` : mêmes champs d'observation, même capture d'écran au bit près, et un état
`export`é se relit par `--load-state`. C'est le rôle de `tools/run_server_equiv.py`, câblé
au palier `fast` de `run_all.py` — sans lui, une divergence entre les deux chemins
fausserait toute l'archive d'un pilote, silencieusement, puisque les deux « marchent ».

### Commandes de débogage

Le moteur est celui du débogueur du bureau : points d'arrêt et surveillances du
processeur, pas à pas en phase avec l'ordonnanceur, pas par-dessus et retour. Rien n'entre
dans l'état sauvegardé : les points d'arrêt survivent à `load`, et un `save` pris sur un
arrêt au milieu d'une trame se relit comme celui du bureau.

| commande | réponse | sémantique et bornes |
|---|---|---|
| `break ADR\|SYM` | `ok id=<n> kind=exec addr=<hexa> [sym=…]` | arrêt **avant** l'instruction. `ADR` hexadécimal (`$`/`0x` facultatifs) ; un symbole chargé l'emporte (`fade` est un symbole s'il existe, sinon `$FADE`) |
| `watch SPEC` | `ok id=<n> kind=access\|read\|write\|readwrite lo=… hi=…` | arrêt **après** l'accès. `SPEC` = grammaire de `--watch` : `ADR` (un octet, tout accès, prélectures comprises), `ADR:r\|w\|rw`, `LO-HI[:r\|w\|rw]`. Pour une adresse seule, un symbole chargé l'emporte sur l'hexa, même avec un type (`fade:w`). Utiliser `$fade:w` pour la valeur littérale. Après `:`, le type est obligatoire. Une plage qui reboucle est refusée avant masquage des bornes |
| `breaks` | `ok count=<n> <id>=<type>:<lo>[-<hi>]:hits=<n> …` | les identifiants sont **stables** : retirer l'un ne renumérote pas les autres |
| `delete ID\|all` | `ok count=<restants>` | |
| `cont [N]` | `ok stop=… <champs>` | court jusqu'à un arrêt, **N trames finies** au plus (3000 par défaut, 10 M au plus) |
| `step [N]` | `ok stop=step pc=… <champs>` | N instructions (1 par défaut, 1 M au plus). Les points d'arrêt d'exécution sont ignorés pendant le pas (comme au bureau), une surveillance arrête |
| `next` | `ok stop=… <champs>` | par-dessus un `BSR`/`JSR` (course jusqu'au retour, 3000 trames au plus) ; un pas simple sur toute autre instruction |
| `finish` | `ok stop=… <champs>` | jusqu'au retour du sous-programme ou du traitant d'exception courant |
| `regs` | `ok pc=… sr=… d0=…d7=… a0=…a7=… usp=… ssp=… [isp= msp= vbr= cacr=] halted=0\|1 stopped=0\|1 midframe=0\|1` | 8 chiffres hexa, 4 pour `sr` ; les registres du 68030 sur TT et Falcon. `midframe=1` : arrêté au milieu d'une trame |
| `poke ADR\|SYM HEXA` | `ok bytes=<n>` | 1 à 4096 octets (`4E71`), **tout ou rien** : chaque octet doit tomber en RAM (ST-RAM telle que la MMU la décode, TT-RAM, RAM rapide), jamais ROM, cartouche ni registre. Caches du 68030 et du Mega STE vidés avant l'écriture |
| `disasm [ADR\|SYM] [N]` | `ok <instr>\|<instr>…` | N instructions (8 par défaut, 256 au plus), depuis le PC par défaut. Chaque élément : `ADRESSE OCTETS [<symbole>] TEXTE`, séparés par `\|` (le texte contient des espaces, jamais de `\|`) |
| `symbols FICHIER [BASE\|auto]` | `ok count=<n> base=<hexa>` | remplace la table (`--symbols` donne celle du départ). Fichier `nm` (adresses absolues) ou exécutable TOS (symboles DRI/GST décalés de `BASE`). `auto` : la base est l'adresse de TEXT du **processus courant**, vérifiée par la taille de TEXT (refus si un autre programme tourne) |
| `sym NOM\|ADR` | `ok addr=<hexa> name=<nom>[+déc]` ou `name=-` | adresse d'un symbole, ou symbole le plus proche en dessous d'une adresse |
| `heat on\|off\|clear` | `ok heat=on\|off` / `ok` | carte de chaleur des accès mémoire, attachée au serveur ; un `load` l'efface |
| `heat top [N] [r\|w\|x\|m]` | `ok <cellule>\|<cellule>…` | les N cellules (mots de 16 bits, 10 par défaut, 1000 au plus) les plus sollicitées par type : `TYPE ADRESSE count=<n> [pc=<dernier PC>] [src=blitter\|disk\|sound\|host] [<symbole+déc>]` ; `r` lecture, `w` écriture, `x` exécution, `m` autre maître du bus |

#### Champs d'arrêt

`cont`, `step`, `next` et `finish` répondent toujours par des jetons
d'arrêt **suivis** des champs d'observation ; `run` et `play` aussi, mais **seulement** si un
arrêt les a interrompus — sans point d'arrêt armé, leur réponse est celle d'avant, octet
pour octet. Les jetons d'arrêt précèdent `frame=`. Le serveur réserve leurs noms pour éviter
qu'une sonde ne les masque dans un dictionnaire :

| `stop=` | autres jetons | cause |
|---|---|---|
| `break` | `id=` `pc=` `[sym=]` | point d'arrêt d'exécution, PC **sur** l'instruction non exécutée |
| `watch` | `id=` `addr=` `[sym=]` `access=read\|write\|any` `pc=` `[sym=]` | surveillance ; `addr` = donnée touchée, `pc` = instruction **suivante** |
| `step` | `pc=` `[sym=]` | fin d'un pas, d'un `next` ou d'un `finish` |
| `frames` | `pc=` `[sym=]` | budget de trames épuisé sans arrêt |
| `halted` | `pc=` | processeur figé (double faute de bus) : `cont` refuse de courir |

#### Compteur de trames et arrêts

`frame=` compte les trames **finies**. Un arrêt au milieu
d'une trame ne la compte pas ; la commande suivante qui fait courir (`run 1` pour « avancer
d'une trame », `cont`) la finit et la compte. Un pas qui franchit la fin de trame la compte
aussi. Un `play` interrompu ne joue pas le reste du script.

#### Vérification au palier `fast`

`tools/run_server_equiv.py`, programme fabriqué par
`tools/make_debug_prg.py`, lancé d'un lecteur GEMDOS hôte : un arrêt `break` au tuyau laisse
un état **identique au bit près** à celui de `--frames N --break ADR --save-state` ; trois
arrêts, deux pas et un `next` suivis d'un `run` donnent le même état qu'une course continue
du même nombre de trames (mutation vérifiée : compter la trame interrompue fait échouer
la comparaison) ; 308 lignes mal formées reçoivent chacune `ok` ou `err` et le serveur
sort proprement.

```
$ mkdir C && python3 tools/make_debug_prg.py C/DBGTEST.PRG      # le programme des bancs
$ printf 'run 400\nsymbols C/DBGTEST.PRG auto\nbreak tick\ncont\npeek counter 4\nnext\ndisasm tick 2\nquit\n' \
    | ./build/neost-headless roms/etos192us.img --no-disk --gemdos C --auto 'C:\DBGTEST.PRG' --server
ok frame=400 screen=256a7fb572bbd7fb
ok count=5 base=01381C
ok id=1 kind=exec addr=01381E sym=tick
ok stop=break id=1 pc=01381E sym=tick frame=400 screen=0d3eee80a321ad83
ok 0000005E
ok stop=step pc=013822 sym=tick+4 frame=400 screen=0d3eee80a321ad83
ok 01381E 41FA0016 <tick> lea     ($16,PC), A0; ($13836)|013822 5290 addq.l  #1, (A0)
ok bye
```

### Spécification du protocole (pour écrire un client)

#### Transport

Un processus `neost-headless … --server`. Commandes sur **stdin**, une par
ligne (terminée par `\n` ; un `\r` final est toléré). Dans une commande, la tabulation
est le seul caractère de contrôle ASCII accepté. Un octet nul dans un chemin fait
refuser la commande entière avant tout accès au fichier. Réponses sur **stdout**, une par
commande, vidées immédiatement. **Tout journal va sur stderr** — stdout ne porte que des
réponses. Aucune sortie sur stdout avant la première commande.

#### Forme des réponses

Exactement trois : `ok`, `ok <champs>`, `err <message>`. Une ligne
vide ou commençant par `#` ne produit **aucune** réponse (ne pas en envoyer si le client
compte les réponses). Un verbe inconnu répond `err unknown command '…'`.

#### Champs d'observation

Rendus par `run`, `play`, `load` et `observe` : jetons `clé=valeur` séparés
par une espace, dans cet ordre : `frame=<entier>` `screen=<16 chiffres hexa>`
`[ram=<16 chiffres hexa>]` puis une paire par sonde, `nom=0x<hexa>` (2, 4 ou 8 chiffres
selon la longueur). Les noms de sonde ne contiennent ni espace ni `=` (refusés sinon) et
sont uniques. Les noms `frame`, `screen` et `ram` sont réservés. En mode serveur,
`stop`, `id`, `addr`, `pc`, `sym` et `access` le sont aussi, pour la commande `probe` comme
pour `--probe`, quel que soit l'ordre des options. `screen`/`ram` sont des FNV-1a 64 bits ; `ram` n'apparaît qu'avec `--hash-ram`.

#### Nombres

Masques joystick, adresses et longueurs de `--hash-ram` : **hexadécimal**, préfixe
`$` ou `0x` facultatif (`80`, `$80`, `0x80` = feu). Comptes de trames, indices d'emplacement,
longueur de `peek`, `mouse` : **décimal strict** (le jeton entier doit être un nombre).
Arité stricte : un argument de trop est une erreur.

Le banc `python3 tools/run_server_equiv.py` vérifie notamment 100 cas limites sur ST.
Pour 90 commandes invalides, il exige `err` et compare avant et après les réponses de
`observe`, `regs`, `breaks`, `slots` et `hello`. Ces témoins couvrent une partie de
l'état observable, dont le hachage RAM de `$0000` à `$7FFF`. Dix commandes valides
vérifient entre autres la priorité des symboles, les identifiants stables et les
bornes inclusives de la souris. Le banc monte une copie temporaire de la disquette.

#### Commandes

| commande | réponse | sémantique et bornes |
|---|---|---|
| `hello` | `ok neost=… machine=… ram=… tos=… disk=… diskb=… driveb=on\|off fastfdc=… mono=0\|1 fpu=0\|1 fpu_model=… cpu=… fast_ram_mib=… …` | **Informatif** : les chemins peuvent contenir des espaces, ne pas le découper en `clé=valeur`. `disk` et `diskb` désignent les images montées **à l'instant**, avec `-` si le lecteur est vide. La configuration et l'identité de build sont détaillées ci-dessous. |
| `run N` | `ok <champs>` | N trames, 0 ≤ N ≤ 10 000 000 ; entrées inchangées |
| `play SCRIPT` | `ok <champs>` | grammaire d'`--joy-script` ([§ 3](#3-injecter-les-entrées)) ; pilote le port 1, un masque **posé avant** chaque trame ; le dernier masque **reste posé** (comme la boucle `--frames` quand le script s'épuise) : terminer par `.` pour relâcher ; le port 0 est **mis à zéro** pendant le script ; total ≤ 10 M trames ; un script fautif ne joue **rien** |
| `joy P1 [P0]` | `ok` | masques **hexa**, comme `--joy 80` et `--joy-at N 80` ; état tenu jusqu'au prochain `joy`/`play` ; bits haut 01 bas 02 gauche 04 droite 08 feu 80. Au démarrage du serveur, le tenu est celui que `--joy` ou `--load-state` a posé sur la machine, pas 0 |
| `key make SC` / `key break SC` | `ok` | scancode ST hexa, 01..7F (`39` = espace) |
| `mouse DX DY BTN` | `ok` | relatif, DX/DY ∈ [−32768, 32767], BTN 0..3 (bit 0 gauche, bit 1 droite) |
| `peek ADR LEN` | `ok <2·LEN chiffres hexa>` | 1 ≤ LEN ≤ 4096 ; adresse 24 bits, reboucle ; **sans effet de bord**, comme une sonde ([§ 4](#4-observer----probe---probe-every---hash-ram)) : l'espace I/O `$FF8000+` se lit `FF`. Un symbole chargé l'emporte sur la lecture hexadécimale |
| `observe` | `ok <champs>` | sans avancer |
| `save N` | `ok bytes=<taille>` | emplacement 0 ≤ N < `--server-slots` (64 par défaut, max 4096) ; mémorise l'état, la trame **et le joystick tenu**. `err save: <motif>` sinon — notamment pendant un blit HOG à cheval sur la fin de trame (instruction garée, `The CPU is halted by a blitter transfer…`) : réessayer après quelques `run` |
| `load N` | `ok <champs>` | restaure les trois ; `err load: <motif>` si vide ou refusé (CRC, version, ROM, machine…) — la machine reste intacte. Pendant une instruction garée, l'état entier est validé, puis l'instruction est **abandonnée** (comme un reset) et l'état chargé ; refusé, l'instruction continue |
| `export N FICHIER` | `ok bytes=<taille>` | le fichier est relisible par `--load-state` et par `import`. Il remplace l'ancien fichier après écriture et fermeture complètes, comme `--save-state`. |
| `import N FICHIER` | `ok bytes=<taille>` | magie, version et CRC vérifiés avant de remplacer l'emplacement. La compatibilité avec la session est vérifiée par `load`. La limite de lecture est de 64 Mio plus la RAM rapide configurée, comme pour `--load-state`. La trame devient **0** et le joystick tenu est repris de l'état lors du `load`. |
| `probe NOM=ADR:LEN` | `ok` | ajoute une sonde (LEN 1, 2 ou 4) ; nom ≤ 64 caractères, unique |
| `shot FICHIER` | `ok` | capture PNG si `FICHIER` finit par `.png` (casse indifférente), PPM (P6) sinon |
| `slots` | `ok used=<n>/<max> bytes=<total>` | |
| `insert A\|B FICHIER` | `ok drive=<A\|B> path=<FICHIER>` | change la disquette **à chaud** (.st/.msa/.dim/.stx/.ipf/.scp), comme la main de l'utilisateur ; aucune trame ne passe. Arme la fenêtre de changement de média d'Hatari (**WPRT forcé 18 VBL**, [D] Hatari `floppy.h:20` et `floppy.c:475-501` @ f0736b24), que le TOS lit pour remarquer l'échange (`Mediach`). `err` si l'image est illisible (le lecteur reste **tel quel**) ou si B est débranché (`--drive-b off`). ⚠ Laisser passer **≥ 40 trames** avant que le programme ne touche le lecteur : le TOS ne lit WPRT de A que toutes les 16 VBL ([D] Hatari `fdc.c:217-221` @ f0736b24, qui rapporte le code du TOS 1.02 FR entre `$FC1BC4` et `$FC1EBC` : un lecteur testé toutes les 8 VBL, donc chacun toutes les 16 avec deux lecteurs ; ROM non relue ici), et un accès < 0,5 s après le précédent pendant que WPRT est haut lui fait conclure « pas de changement » (EmuTOS `flop_mediach`, comme Atari TOS ; [E] ni version ni adresse : à remplacer par `bios/floppy.c` d'EmuTOS à une révision nommée et par l'adresse de la routine dans une ROM Atari désassemblée). Les écritures suivent `--disk-ro` |
| `eject A\|B` | `ok drive=<A\|B> path=-` | même fenêtre (WPRT forcé), puis lecteur vide (le TOS lit « Drive not ready ») |
| `quit` | `ok bye` | alias `exit` ; puis le processus sort (code 0) ; une fin de stdin fait pareil |

#### Identité de `hello`

`ram` indique la ST-RAM, `fast_ram_mib` la RAM rapide en Mio et
`cpu` le modèle du processeur. Le Falcon à 68040 ou 68LC040 ajoute `cpu_mhz`.
`fpu` indique la présence de l'unité de calcul et `fpu_model` son modèle, ou `-` en
son absence. `cart`, `gemdos`, `acsi` et `fdcseed` valent `-` en l'absence du
périphérique ou de la graine correspondante. `quartz` (`pal`, `32042`, `32216`) et
`mfpphase` (0 à 63) décrivent les horloges de session (voir `DEV.md`, modèle d'horloge).
`commit` est le hash court de HEAD, suffixé `+xxxxxxxx` si l'arbre diffère de HEAD,
ou `nogit` hors dépôt. `built` est en ISO 8601 sans espace. Un banc compare `commit`
à `git rev-parse --short=12 HEAD` pour refuser un binaire périmé.

#### Compteur de trames

Il part de 0 au démarrage (ou après `--load-state`), avance de 1 par
trame émulée, et **est restauré par `load`** : la trame publiée après un `load` est celle du
`save`. C'est ce qui rend la datation des cellules comparable d'une branche à l'autre.

#### Cadrage de `shot` en basse résolution ST/STE

Avec les bordures, la zone de 320 × 200
commence à x = 48 et y = hauteur − 247, soit y = 38 à 50 Hz (416 × 285, neuf lignes de fond
supplémentaires en haut) et y = 29 à 60 Hz (416 × 276). Les coordonnées partent de zéro.

#### Médias et états

Un save-state ne contient **pas** la disquette (ni son contenu ni son chemin, comme `--save-state`) : `load` après un `insert` reprend la machine **avec la disquette montée maintenant**. Pour rejouer une cellule, rejouer aussi ses `insert`.

#### Destinations des sorties

Le headless réserve les chemins de la ROM, de la cartouche et
des images de média déclarées, y compris les disquettes prévues par `--disk-at`. Un conflit
avec une trace, une capture ou une autre sortie fixe est refusé avec le code 2 avant
l'ouverture de la sortie. Les captures périodiques vérifient chaque chemin calculé.
En mode serveur, `shot` et `export` répondent `err` si la destination désigne un média
réservé ou une disquette montée à chaud. Pour une disquette extraite d'une archive, la
protection couvre l'archive et l'image montée. Le compagnon `.wd1772` qui contient les
écritures d'une image STX, IPF ou SCP est aussi réservé, y compris si l'image a une autre
extension. Ces contrôles s'appliquent avec ou sans
`--disk-ro`, qui garde les écritures invitées de la disquette en RAM.

#### Garanties

Une même séquence de commandes, sur un même binaire et une même configuration
(§ 1), rend des réponses **identiques octet pour octet** — y compris à travers
`save`/`load`/`export`/`import` (vérifié par `equiv`, dont le verdict est mutation-testé).
Une commande en erreur ne modifie **ni** la machine **ni** les emplacements. Si le client
meurt, le serveur sort proprement (EPIPE) ; si stdout devient inutilisable (disque plein),
il sort avec un code ≠ 0 au lieu de répondre dans le vide.

#### Coûts

Trame, `save`, `load` et itération : [§ 2](#2-coûts-mesurés--trame-save-load-itération). S'y
ajoutent ~0,5 ms pour un `observe` (hachage de l'écran) et 25 µs de plancher par commande. Un
`run`/`play` long **bloque** la réponse d'autant : prévoir le délai côté client, pas de délai
d'attente court.

### Paralléliser

Les itérations d'une exploration sont indépendantes : **N serveurs sur N cœurs**, chacun
avec ses emplacements, et les cellules circulent entre eux par fichiers (`export`/`import`).
Un serveur = un processus = un cœur ; il n'y a rien d'autre à faire. Ce qui NE se partage
pas : un emplacement en mémoire n'existe que dans son serveur — passer par `export`.

```python
# N serveurs, une file de cellules à explorer, des états échangés par fichiers
from concurrent.futures import ProcessPoolExecutor
with ProcessPoolExecutor(max_workers=8) as ex:
    ex.map(explore_one_cell, cells)          # chaque worker lance SON neost-headless --server
```

## 6. La boucle d'exploration, en ligne de commande

```sh
# 1. Une fois : atteindre le point de départ et le graver
./build/neost-headless <rom> --machine st --disk <jeu> --fastfdc \
    --frames 32000 <injections de boot> --save-state cell0.state

# 2. N fois : reprendre une cellule, jouer un rollout, observer
./build/neost-headless <rom> --machine st --disk <jeu> --fastfdc \
    --load-state cellK.state --frames 120 \
    --joy-script 0 "R*40 [DF]*8 .*72" \
    --probe-every 10 --probe x=1A34:2 --hash-ram 1A00:200 \
    --save-state cellK+1.state
```

Les injections datées sont **relatives au point de reprise** (`--joy-script 0 …` part de
l'état chargé) : après `--load-state`, le compteur de trames repart à 0
([Compteur de trames](#compteur-de-trames)).

## 7. Recette vérifiée — Rick Dangerous jusqu'en jeu

Exemple **daté** : reproduit le 2026-09-04, `machine=st`, `tos102uk`, image `disks/st/Rick
Dangerous (1989)(Core Design - Firebird)[cr TDA][m EMT][t +4].st` (non redistribuable). Les
trames absolues dépendent du timing de la révision : les recaler avant de s'y fier.

| Trame | Action | Écran obtenu |
|---|---|---|
| 4000 | `--keys-at 4000 " "` | la cracktro E.M.T. rend la main au **bureau GEM** (fenêtre `A:\` ouverte sur `RICKLOAD.TOS`) |
| 6000 | `--mouse-at 6000 "DD....1.1..........."` | **double-clic** sur `RICKLOAD.TOS` → intro T.D.A. |
| 10000→22000 | `--keys-at <f> " "` tous les 2000 | l'intro passe la main au jeu (**Hall of Fame**) |
| 26000 | `--joy-script-file 26000 pulse.joy` (feu pulsé : `.*36 F*4` répété) | **niveau 1 en jeu** vers la trame 32000 |

Coût : ~40 s pour les 32 000 trames. On grave alors `--save-state rick_l1.state`, et toute
l'exploration repart de là en ~60 ms par itération.

## 8. Pièges du headless en mode piloté

- `--shot-every N PRÉFIXE` prend **deux** arguments : intercaler une autre option entre les
  deux fait passer le préfixe pour l'option et la ROM pour autre chose.
- `--dump-at` lit par `bus.read8`, contrairement aux sondes `--probe` (`peek8`) : il relit
  les puces (palette comprise), effets de bord MMIO inclus. Une faute de bus hors
  instruction (`$FF8604` en octet, `$FF9200`) ne termine pas le processus.
- La ROM fixe la fréquence de balayage : suffixe `us` → 60 Hz NTSC, `uk`/`fr`/`de`/`es` →
  50 Hz PAL. Ça change l'image ET le nombre de trames par seconde de jeu.
  [C] En-tête TOS, mot `os_conf` à l'offset `$1C`, bit 0 = 1 en PAL et 0 en NTSC : relu sur les
  ROM TOS 1.00 à 2.06 US (`$0000`), UK (`$0007`) et FR (`$0005`), EmuTOS `us` et `fr` de même
  (`src/core/Machine.cpp`, `resolveQuartz`) ; TOS 1.04 DE `$0003` (`src/core/TosChoice.cpp`).
  [C] pour `es` : mot `$1C` = `$0009` sur les images locales TOS 1.04, 1.06 et 2.05 ES (`roms/`,
  hors Git), bit 0 à 1.
- Un save-state ne se relit qu'avec **la même configuration machine** (type, RAM, ROM).

## 9. Oracle différentiel — `tools/drive_oracle.py`

La propriété intéressante n'est pas « le jeu ne plante pas », c'est :

> pour tout script d'entrées, **NeoST ≡ Hatari**.

C'est la forme *property-based* du problème, et c'est ce qui transforme un explorateur
d'états en **chercheur de divergences** : chaque situation nouvelle qu'il atteint devient
un point de comparaison gratuit contre la référence matérielle.

```sh
python3 tools/drive_oracle.py --rom roms/tos102uk.img --disk <jeu.st> \
    --frames 2600 --joy-at 1500 --joy-script-file rollout.joy
# → alignement : trame NeoST 1500 == trame Hatari 1390  →  décalage -110 (unique sur 301 images)
# → VERDICT : IDENTIQUE — trame NeoST 2600 == trame Hatari 2465 (décalage -135, alignement -110)
```

**Deux obstacles, tous deux traités.**

1. *Hatari ne sait pas injecter un joystick daté.* `--cmd-fifo` ne connaît que des touches,
   tourne en temps réel et ne pose rien à la trame près. Le patch versionné
   [`tools/hatari_neost_oracle.patch`](../tools/hatari_neost_oracle.patch) ajoute à Hatari
   la lecture d'un script joystick **indexé sur la VBL** (`NEOST_JOY_SCRIPT`,
   `NEOST_JOY_START`). Le fichier est produit par `neost-headless --joy-script-compile` :
   la grammaire n'a **qu'une** implémentation, des deux côtés.
2. *Hatari n'est pas déterministe d'un run à l'autre.* Le même patch rend la graine
   figeable (`HATARI_SEED`), ce qui autorise enfin à mesurer un décalage dans un run et à
   le réutiliser dans le suivant.

**L'alignement en deux passes**, et pourquoi il ne suffit pas d'« ancrer sur une attente » :

- passe A — sans aucune entrée, on cherche la trame Hatari identique à la trame NeoST
  d'ancrage, sur **toute** la fenêtre. Le décalage n'est retenu que si cette image est
  **unique** : sur une scène statique (bureau, écran-titre figé) toutes les images de la
  fenêtre sont identiques et « la plus petite » n'est que la borne basse — le décalage
  vaudrait mécaniquement `−scan` et le verdict final serait trivialement « identique »
  (mesuré : 121 images sur 121). L'outil **refuse** alors (`ALIGNEMENT AMBIGU`) et demande
  une ancre sur une scène qui bouge d'une trame à l'autre, avant toute entrée ;
- passe B — on rejoue avec `NEOST_JOY_START = ancre + décalage`, si bien que chaque entrée
  tombe au même instant-programme des deux côtés.

Mesuré sur Super Sprint : la première entrée tombe bien pendant l'attente des deux côtés,
mais les machines en sortent à des trames différentes, et toutes les entrées suivantes,
datées en absolu, arriveraient sinon décalées — les deux trajectoires de jeu divergent
alors pour de bon, sans qu'aucune divergence d'émulation soit en cause.

### Limite : le décalage saute à chaque chargement disque

⚠ À connaître avant d'accuser l'émulateur. Le décalage n'est pas constant : il **saute à
chaque chargement disque** — Hatari charge plus vite, `--fastfdc` des deux côtés n'étant pas
la même approximation. Conséquence : une comparaison n'est fiable que si l'ancre et la cible
ne sont **pas séparées par un chargement**.

Graine 1, Super Sprint, **sans aucune entrée** — tableau **à re-mesurer** :

| trame NeoST | 600 | 1000 | 1500 | 2000 | 2500 |
|---|---|---|---|---|---|
| décalage Hatari | −7 | −11 | −110 | −200 ⚠ | *aucune trame identique* |

Deux réserves sur ce tableau :

- il a été mesuré contre un oracle **non épinglé** (`981f291`, sept semaines plus vieux que
  l'épingle d'alors, `f0736b2`, avec un `fdc.c` différent de 176 lignes — là où la dérive
  saute) : à refaire contre l'épingle de `tools/setup_hatari.sh` ;
- le point **−200 à la trame 2000** vaut exactement la demi-fenêtre utilisée (±200) : il a été
  mesuré AVANT que l'outil ne détecte les ancres statiques, et peut n'être que l'artefact
  `−scan` décrit à la passe A. Les trois premiers points (≠ −scan) ne sont pas concernés.

Au-delà d'un chargement, aucune trame identique n'a été trouvée — des mesures, **pas** des
divergences d'émulation établies : trame 2500 sans entrée, 901 images (±450), la plus proche
à 305 px (0,27 % de la zone comparée, écart localisé sur 22 scanlines de 16 px) ; trame 3400
en pleine course, 601 images (±300), la plus proche à 587 px, au centre de la fenêtre. Détail
et lecture de ces deux points :
[archive](archive/ORACLE_SUPER_SPRINT_2026-09.md).

L'outil ne sait aligner que sur une trame sans entrée : il ne réancre pas après un
chargement. Restes au [TODO](../TODO.md) : « Dérive NeoST↔Hatari de Super Sprint à re-mesurer
contre l'épingle » et « Oracle différentiel : réancrer après un chargement ».

**L'oracle sait échouer** — sans quoi un « IDENTIQUE » ne vaudrait rien. Contrôle négatif
fait : NeoST avec le script de tir contre Hatari **sans** script, sur 241 trames de
fenêtre, aucune trame identique (la plus proche à 2 280 px). Avec le script des deux
côtés, **0 px**.

## 10. Trouver les variables d'un jeu et explorer — `memdiff`, `explore`

### Trouver les variables du jeu — `tools/drive_memdiff.py`

C'est le premier travail sur tout nouveau jeu : de quelle adresse faire une clé de cellule ?
L'outil applique la méthode des « cheat engines », rendue **exacte** par le déterminisme :

1. point de départ commun (état importé, ou N trames de boot) ;
2. rollout neutre de N trames → image D1 ; rollout neutre de 2N → D2 : ce qui diffère bouge
   **avec le temps** (compteurs, animations) — exclu ;
3. rollout avec **ton entrée**, même longueur → DI : ce qui diffère de D1 a bougé **à cause de
   l'entrée**.

Candidats = (DI ≠ D1) − (D2 ≠ D1) : *change quand j'appuie, pas quand j'attends*. Lecture par
`peek` (sans effet de bord), 512 Ko analysés en **0,4 s**.

```sh
python3 tools/drive.py memdiff --rom roms/tos102uk.img --disk <jeu.st> --machine st \
    --load-state rick_l1.state --input "R*30"          # « aller à droite 30 trames »
```

Auto-test sans jeu (EmuTOS, `--input "R*20 [UF]*10"`) : les compteurs TOS `$465`, `$469`,
`$4BC` sont bien **exclus comme temporels**, et l'entrée joystick laisse sa trace en
`$25A7..$25B2` — 6 octets candidats sur 512 Ko. Pour affiner : refaire avec une autre entrée
(`L*30`) et croiser ; puis `--probe x=$ADR:2` et `--cell-from probes` dans l'explorateur.

### Client d'exemple — `tools/drive_explore.py`

Une boucle Go-Explore minimale, ~200 lignes, qui pilote le serveur : archive de cellules,
reprise d'une cellule peu visitée, rollout d'actions **tenues** (pas du bruit par trame),
archivage de toute clé jamais vue.

```sh
python3 tools/drive_explore.py --rom roms/tos102uk.img --disk <jeu.st> --machine st \
    --load-state cell0.state --iterations 200 --rollout 40 --cell-from screen --out /tmp/x
```

Mesuré sur Rick Dangerous depuis un état en jeu : **60 itérations en 13,5 s**, 56 cellules
gravées, chacune relisible par `--load-state` — et l'explorateur pose de la dynamite tout
seul (la table d'actions contient les combinaisons feu+direction).

Ce n'est **pas** une politique d'exploration sérieuse, et c'est délibéré : le sujet est
l'interface avec l'émulateur. Deux réglages font toute la différence dans un vrai usage :

- `--cell-from screen` est trop fin — chaque trame d'animation est une cellule distincte.
  Pour aller loin, prendre `--cell-from probes` avec les variables du jeu (numéro d'écran,
  position quantifiée, munitions) : c'est la clé de cellule qui fait marcher Go-Explore ;
- `--score NOM` (une sonde à maximiser) remplace la nouveauté pure par un critère de
  qualité — reprendre la cellule où l'on avait le plus de bombes, pas seulement une
  situation jamais vue.

## 11. Rapporter une divergence

Toute divergence ou plantage trouvé par ces outils doit être rapporté avec **le save-state
et le script d'entrées** : c'est un cas de reproduction parfait, dans la monnaie que le
projet utilise déjà. Ajouter la graine Hatari (`--seed`) et le décalage d'alignement
affiché par l'oracle : sans eux, la comparaison n'est pas rejouable.

## 12. Serveur MCP — `tools/neost_mcp.py`

Un pont [MCP](https://modelcontextprotocol.io/specification/2025-06-18) (Model Context
Protocol) au-dessus de `--server`, pour qu'un agent de programmation lance un programme
Atari, s'arrête sur un symbole, lise registres et mémoire, désassemble, avance et prenne une
capture.

**Pourquoi un script.** Le serveur parle déjà un protocole stable et vérifié ; MCP n'en est
qu'un habillage JSON-RPC. En Python, bibliothèque standard seule : ni analyseur JSON dans le
cœur C++, ni dépendance tierce ; le pont copie les médias et encode la capture en base64
sans toucher à l'émulation, et un plantage de l'émulateur ne tue pas la session MCP.

**Transport.** stdio seulement : un message JSON-RPC 2.0 par ligne, journaux sur stderr.
**Aucune socket** n'est ouverte, ni par le pont ni par le serveur. Révision suivie :
2025-06-18 (cycle de vie `initialize` → `notifications/initialized`, `tools/list`,
`tools/call`, contenus `text` et `image`, erreurs d'outil en `isError`, outil inconnu en
erreur JSON-RPC −32602), relue sur la spécification publique le 2026-12-19. Le pont reprend
la version que le client annonce si elle est l'une de 2024-11-05, 2025-03-26, 2025-06-18 ou
2025-11-25, et répond 2025-06-18 sinon. Non pris en charge : pagination de `tools/list`
(une seule page), `outputSchema` et `structuredContent`, annulation et progression.

**Arguments.** Le pont contrôle les arguments des 23 outils avant d'envoyer une commande.
Il refuse avec le code JSON-RPC −32602 un champ inconnu ou manquant, un type incorrect,
une valeur hors limites ou absente de la liste annoncée par `tools/list`. Un compteur
accepte `1.0` comme `1`, mais refuse `true`, `1.5` et `"1"`. Les adresses, les codes de
touche et les identifiants de point d'arrêt restent des chaînes. Une commande valide
qui échoue pendant l'exécution, par exemple faute de fichier, renvoie `isError: true`.

**Remplacement de la machine.** La machine précédente et ses états en mémoire restent
disponibles si `start_machine` échoue. Les deux processus coexistent le temps du démarrage.
Avec `program`, le pont teste la présence du programme au départ, puis toutes les
25 trames et à la dernière trame du budget `boot_frames` (25 à 100 000, par défaut 3 000).
En cas d'échec, il arrête le nouveau processus et efface ses copies temporaires.

**Médias.** `start_machine` copie toute image disquette et tout dossier GEMDOS dans un
dossier temporaire avant de les monter (l'émulateur écrit dans l'image montée) ; le
programme donné par `program` est copié dans un lecteur C: privé et lancé par `--auto`, puis
ses symboles sont chargés à son adresse réelle (`symbols … auto`). `stop_machine`, ou la fin
de stdin, efface les copies. La ROM par défaut est l'EmuTOS livré de la machine choisie.

| Outil | Rôle |
|---|---|
| `start_machine` | machine (`st`…`falcon`), ROM, RAM, disquette, dossier C:, programme à lancer, symboles |
| `stop_machine`, `machine_info` | arrêt et nettoyage ; identité (`hello`) |
| `set_breakpoint`, `set_watchpoint`, `list_breakpoints`, `delete_breakpoint` | points d'arrêt |
| `continue`, `run_frames`, `step`, `step_over`, `step_out` | exécution ; la réponse dit pourquoi et où elle s'est arrêtée |
| `read_registers`, `read_memory`, `write_memory`, `disassemble` | lecture et écriture de la machine |
| `load_symbols`, `lookup_symbol` | symboles |
| `screenshot` | capture PNG, rendue en contenu `image` |
| `heatmap` | carte de chaleur : `on`, `top`, `clear`, `off` |
| `press_key`, `save_state`, `load_state` | clavier, états en mémoire |

Exemple de configuration d'un client MCP (la forme `mcpServers` est la plus répandue ; le
nom de la clé et l'emplacement du fichier dépendent du client) :

```json
{
  "mcpServers": {
    "neost": {
      "command": "python3",
      "args": ["/chemin/vers/neost/tools/neost_mcp.py",
               "--headless", "/chemin/vers/neost/build/neost-headless"]
    }
  }
}
```

Puis, côté agent : `start_machine {"program": "/chemin/MONPROG.PRG"}` →
`set_breakpoint {"location": "main"}` → `continue` → `read_registers` →
`read_memory {"location": "score", "length": 2}` → `step_over` → `screenshot`.

**Vérifié au palier `fast`** par `tools/run_mcp_bridge.py` : ce scénario complet, sur un
programme fabriqué par le banc, plus les erreurs (outil inconnu, adresse refusée, écriture
en ROM, méthode inconnue, ligne qui n'est pas du JSON) et la sortie propre en fin de stdin.
Le banc comprend 100 cas adversariaux supplémentaires. Il vérifie 95 requêtes invalides,
quatre échecs de remplacement avec relecture de la RAM et une lecture où l'adresse
formatée d'un symbole est aussi le nom d'un autre symbole.
