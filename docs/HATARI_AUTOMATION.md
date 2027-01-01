# Automatiser Hatari (oracle de référence)

Recettes pour exécuter Hatari sans affichage et le comparer à NeoST. Ouvrir ce document pour :
installer l'oracle et connaître son épingle ; capturer une image ; poser ou contrôler une
référence `ref_kind: hatari` ; injecter clavier, joystick ou souris ; lancer le banc temporel des
IRQ, la suite de tests d'Hatari ou le banc Mega STE à 16 MHz ; tracer les deux émulateurs ;
capturer le démarrage du TOS 2.06 et auditer les patchs TOS d'Hatari ; démarrer l'oracle en TT ou
en Falcon ; retrouver une option ou un piège de capture. Les écarts constatés sont dans
[`HATARI_DIVERGENCES.md`](HATARI_DIVERGENCES.md), la valeur de preuve d'une référence `hatari` dans
[l'échelle des références](REFERENCE_LADDER.md#les-échelons).

Hatari est une **référence comparative** de NeoST ; le vrai Atari reste la
cible et ses preuves matérielles priment (cf. `CLAUDE.md`). Les défauts
confirmés d’Hatari ne sont pas des comportements à reproduire. Au-delà de la
lecture des sources (`extern/hatari/src`), on peut **exécuter** Hatari de façon
déterministe et **sans affichage** pour comparer son comportement à NeoST (boot, écran,
détection HW, IRQ). Ce doc note la recette vérifiée (Hatari v2.6.1, macOS Silicon, juin 2026).

## Installer et épingler l'oracle : `tools/setup_hatari.sh`

⚠ `extern/hatari` est **gitignoré et n'est PAS un sous-module** : `git clone` du dépôt
NeoST ne le ramène pas, `git submodule update` non plus, et **rien ne le rapatrie
automatiquement** (ni la configuration CMake ni la suite de tests). Sur une machine fraîche
(ou après un ménage), il est simplement ABSENT. Le récupérer et le bâtir :

```sh
tools/setup_hatari.sh        # clone À LA VERSION ÉPINGLÉE + patch NeoST + build (options macOS incluses)
```

⚠ **La version est ÉPINGLÉE** (depuis le 2026-08-26) : c'est la valeur `PIN=` de `tools/setup_hatari.sh`, recopiée dans
`HATARI_PIN` de `tools/hatari_oracle.sh` — `36a8acf0` (2026-11-24, v2.6.1-devel) depuis le
2026-11-26 ; `f0736b24` (2026-08-18) avant. Les citations `@ f0736b24` du code et des documents
restent vraies à leur révision. Toutes les entrées `ref_kind: hatari` du dépôt sont posées avec
l'épingle : un clone au « HEAD du jour » produirait des références **pixel** différentes sans
qu'aucune ligne du dépôt n'ait bougé. `tools/hatari_oracle.sh`
**avertit** (sans bloquer) quand l'arbre présent ne correspond pas au pin. Pour changer
d'oracle en connaissance de cause : `tools/setup_hatari.sh --update-pin`, puis régénérer les
références et regarder ce qui bouge.

⚠ **Les options CPU sont passées EXPLICITEMENT** par `hatari_oracle.sh`
(`--cpu-exact on --compatible on`), alors que ce sont aujourd'hui les défauts d'Hatari.
Mesuré le 2026-08-26 sur `blitter_timer` : forcer les deux à `off` déplace la comparaison de
**69 px** (397 → 328). Une référence oracle dépend donc de ces réglages, et s'en remettre au
défaut d'un binaire qu'on ne contrôle pas laisserait une référence bouger toute seule.
Vérifié : rendre les options explicites ne déplace **aucune** référence existante (0 px sur
`blitter_hog` et `scroll_8264`).

Le build à la main reste possible (`cmake -S extern/hatari -B extern/hatari/build
-DCMAKE_BUILD_TYPE=Release [-DCMAKE_OSX_ARCHITECTURES=arm64 -DENABLE_OSX_BUNDLE=0]`).

Les deux options macOS ne sont pas cosmétiques (mesuré le 2026-08-19, Hatari
v2.6.1-devel, macOS 15 / Silicon) :
- **sans `-DCMAKE_OSX_ARCHITECTURES=arm64`**, la configuration vise **x86_64** et l'édition
  de liens échoue sur `_png_write_row… symbol(s) not found for architecture x86_64` (les
  bibliothèques Homebrew sont arm64) ;
- **sans `-DENABLE_OSX_BUNDLE=0`**, la cible est un `Hatari.app` dont l'étape finale lance
  `ibtool` sur un XIB : celui-ci part en `Abort trap: 6` (« A required plugin failed to
  load »), et make **supprime le binaire déjà lié**. Avec `=0`, on obtient exactement le
  chemin qu'attend l'outillage : `extern/hatari/build/src/hatari`.

Sous Linux (CachyOS / Ubuntu) les deux options sont inutiles ; dépendance : `libsdl2-dev`.
`ffmpeg` et `imagemagick` sont requis pour extraire les images (`tools/hatari_oracle.sh`).

Le binaire est `extern/hatari/build/src/hatari` sur macOS comme sous Linux ; il n'est pas sur le
`PATH`, et un `hatari` d'Homebrew (`/opt/homebrew/bin/hatari`, non installé par défaut) ou d'apt
(2.4.1) n'est pas l'épingle ; un ancien symlink `~/.local/bin/hatari` a pu rester cassé (chemin
`src/NeoST/…`, casse différente ; réparation :
`ln -sf "$PWD/extern/hatari/build/src/hatari" ~/.local/bin/hatari`). Invoquer le binaire par son
chemin, ou mieux `tools/hatari_oracle.sh`, qui le trouve seul. macOS n'a pas `timeout` :
`--run-vbls` fait sortir Hatari seul (sous Linux, `timeout` est conseillé en plus).

## Patch NeoST de l'oracle : `tools/hatari_neost_oracle.patch`

`extern/hatari` est gitignoré : les modifications NeoST qu'il porte ne survivent à aucun
clone frais. Elles sont donc conservées dans **`tools/hatari_neost_oracle.patch`** —
**script joystick daté par VBL** (`NEOST_JOY_SCRIPT` /
`NEOST_JOY_START`), **graine figeable** (`HATARI_SEED`, déterminisme run-à-run), `Hatari_rand`
portable entre macOS et Linux, et deux diagnostics conditionnés par variable d'environnement
(`HATARI_LINE_ADDR=1`, `NEOST_HAT_IPLDIAG=1`). Aucune ne change le matériel émulé. Les événements
souris de la fifo (`leftdown`, `mousemove`…) sont dans l'amont à l'épingle courante et ont quitté
le patch. Le patch s'applique sur l'épingle et `tools/setup_hatari.sh` l'applique lui-même ; à la
main, après une mise à jour du patch :

```sh
git -C extern/hatari apply ../../tools/hatari_neost_oracle.patch
cmake --build extern/hatari/build -j
```

⚠ Figer la graine ne rend PAS les deux timelines parallèles : le décalage NeoST↔Hatari
**dérive** et saute à chaque chargement disque. Mesures sur Super Sprint et limites de l'ancrage :
[Oracle différentiel — `tools/drive_oracle.py`](SERVER.md#9-oracle-différentiel--toolsdrive_oraclepy).

## Recette headless : boot → image PNG

```sh
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy   # aucune fenêtre / audio (CI, headless)
HATARI=extern/hatari/build/src/hatari                # cf. ci-dessus : PAS sur le PATH
"$HATARI" --machine megaste --tos roms/etos256us.img --monitor rgb \
       --sound off --fast-forward on --confirm-quit off --statusbar off --drive-led off \
       --alert-level fatal \
       --run-vbls 400 \
       --avirecord on --avi-vcodec png --avi-file /tmp/h.avi
# Extraire une frame (ffmpeg dispo via Homebrew). N = n° de frame ; ~60 fps dans l'AVI.
# -reinit_filter 0 et --drive-led off : cf. Pièges de capture Hatari.
ffmpeg -y -reinit_filter 0 -i /tmp/h.avi -vf "select=eq(n\,300)" -frames:v 1 -update 1 -pix_fmt rgb24 /tmp/h.png
```

- **`--avirecord` capture l'écran ÉMULÉ** (pas la fenêtre hôte) → marche avec
  `SDL_VIDEODRIVER=dummy`. C'est la clé du headless : pas besoin d'un display ni d'envoyer
  la touche screenshot. `--avi-vcodec png` = frames PNG sans perte dans un conteneur AVI ;
  sans lui le défaut peut être un codec moins pratique à décoder. `--avirecord` exige `--avi-file`.
- **`--avirecord on`, booléen explicite** : sur le build épinglé de `extern/hatari` sous Linux
  (v2.6.1-devel), la forme drapeau `--avirecord` échoue (« Usage: … »). La forme drapeau passe
  sur le binaire Homebrew macOS ; `hatari_oracle.sh` tente « on », puis se replie sur le drapeau nu.
- Choisir une frame **du milieu** (pas la dernière : les toutes dernières frames peuvent
  être noires/transition de sortie). L'AVI fait la taille de l'overscan (ex. 832×552) avec
  de larges bordures noires ; le contenu utile est au centre.
- `--alert-level fatal` : **indispensable** — sinon Hatari ouvre des **dialogues GUI
  bloquants** (ex. l'avertissement TOS≤1.4, cf. Pièges de capture Hatari) qui figent l'exécution.
- `--run-vbls N` : exécute N VBL (≈ N/50 s de temps ST en PAL) puis quitte proprement.
  `--fast-forward on` accélère (ne change pas le nombre de VBL émulées).

## Hatari n'est pas déterministe : graine et `oracle_scan`

`sdl/main_sdl.c` fait `Hatari_srand(time(NULL))`. Ce RNG alimente notamment ([D] Hatari `src/`,
lignes vérifiées @ `f0736b24` ; `main_sdl.c:120`, soit `:126` @ `36a8acf0`) :

| Site Hatari | Ce qui est tiré au hasard |
|-------------|---------------------------|
| `fdc.c:2077` (`IndexPulse_Time = … - Hatari_rand() % FdcCyclesPerRev`) | **position angulaire initiale de la disquette** au démarrage |
| `video.c:1155` | wakeup state MMU/GLUE **si** `--video-timing random` (défaut : `ws3`, donc figé) |
| `mfp.c:1392` | jitter de timer (« for wod2 ») |
| `ikbd.c:973` (`IKBD_Delay_Random`) | délai de réponse de l'IKBD à l'ACIA |

Conséquence pratique, mesurée le 2026-08-19 sur `cuddly_demos` : **deux runs avec la
MÊME ligne de commande ne donnent pas la même image au même numéro de trame** dès que le
programme boote d'une disquette — la durée du boot varie, et tout le film glisse. Mesure :
la trame NeoST 3499 tombait sur la trame Hatari **3560** dans un run et **3497** dans un
autre (deux runs lancés à quelques secondes d'écart sont, eux, identiques : le sel est
l'horloge en secondes). Au bon décalage, NeoST rend cette démo **byte-identique** à Hatari
(0 px sur 220 trames consécutives) : un balayage à `frame:` figé ne peut pas converger.

**Règle 1** : pour tout étalon qui boote un disque, ne JAMAIS épingler un numéro de trame
oracle. Utiliser `oracle_scan: N` dans `tools/etalons.json` — `run_etalons.py --oracle`
extrait alors la fenêtre `[frame-N, frame+N]` (via `HATARI_ORACLE_SCAN` que comprend
`hatari_oracle.sh`) et retient la trame **identique** à la capture NeoST, jamais la moins
pire ; s'il n'y en a aucune, il le dit et échoue — c'est alors une vraie divergence.
Côté NeoST rien de tout ceci ne se pose : l'émulation est déterministe, et une référence
une fois commise se compare de façon reproductible.

**Règle 2 : `oracle_scan` ne rattrape PAS un décalage sous-trame.** Il corrige une
**renumérotation de trames**. Mesuré le 2026-09-01 sur `spec512_bands` —
l'étalon généré dont TOUT l'objet est de rendre *un cycle CPU visible à l'œil* (la
position horizontale des bascules de palette) — avant son ancrage sur la VBL : le tirage RNG
décalait le démarrage du programme de quelques cycles, donc les BANDES elles-mêmes. Deux runs de
la même ligne de commande donnaient deux jeux de phases **entièrement disjoints** (md5 des trames
de la fenêtre : aucun commun), et aucune des 4 phases présentes dans une fenêtre de 181 trames
ne correspondait à la référence commise — la moins pire à 2 460 px, couleurs permutées
circulairement sur 4 px au bord de chaque bande, signature d'un décalage de 4 cycles.
Une référence oracle peut donc être **vraie et pourtant non re-dérivable**. Le manifeste sait le
déclarer (`oracle_check: false` + `oracle_check_note`, obligatoire) : `--oracle-check` saute alors
l'étalon **en le nommant** ; `--oracle` le laisse aussi intact, le dit, et compare quand même
NeoST à la référence commise. Un étalon à changement de disquette (`disk_at`) est
écarté de la même façon sans déclaration : `hatari_oracle.sh` ne prend qu'une
disquette, sa capture resterait sur le disque A (`oracle_blocker`, `run_etalons.py`).

**Règle 3, pour tout étalon généré dont la mesure est sous-ligne** : ancrer sur la VBL par
`stop`, jamais sur le compteur vidéo. Dans `spec512_bands`, la séquence vit dans le handler de VBL
et le programme attend en `stop #$2300` — latence d'exception FIXE, là où une boucle de scrutation
(ou un `bra.s` d'attente) prend l'interruption à une frontière d'instruction. Deux runs Hatari
rendent alors les mêmes phases, NeoST les mêmes images ; l'étalon est re-dérivable.

## Contrôler une référence hatari sans l'écraser : `--oracle-check`

Ce qu'est une référence `ref_kind: hatari` et ce qu'elle vaut face à `snapshot` ou `rtl` :
[Les échelons](REFERENCE_LADDER.md#les-échelons).

`run_etalons.py --oracle` **régénère et écrase** les références `ref_kind: hatari`. C'est
l'outil pour en POSER une, pas pour en contrôler une : il efface la preuve qu'il devrait
comparer. D'où le mode de contrôle :

```sh
python3 tools/run_etalons.py --oracle-check            # tous les étalons oracle
python3 tools/run_etalons.py --oracle-check --only blitter_hog
```

Il rejoue Hatari au pin, retient (via `oracle_scan`) l'image identique à la capture NeoST
du jour, puis la **confronte** à la référence commise — sans jamais écrire dans
`tests/reference/`. Trois choses sont donc vraies quand il passe :

```
NeoST  ==  référence commise  ==  Hatari (aujourd'hui, au pin)
```

Ce que ça attrape et qu'aucun autre palier ne voit : une référence régénérée à la main
contre un oracle **non épinglé**, un pin déplacé sans repose des références, un ffmpeg
dont le décodage bouge. Le périmètre est imprimé à chaque exécution (`--oracle-check sur
N étalon(s)`), et ce qui en sort — `ref_kind ≠ hatari`, ou ROM propriétaire absente — est
recensé nommément : un vert sur deux étalons au lieu de sept doit se voir.

Il tourne en CI **hebdomadairement** (`.github/workflows/oracle.yml`, plus
`workflow_dispatch`), pas au push : bâtir Hatari et rejouer les fenêtres coûte des
minutes, et ce qui dérive ici dérive en semaines. Le réflexe reste de le lancer à la main
après un changement de pin ou une repose de références.

## Injecter des entrées dans Hatari

La fifo de commandes (`--cmd-fifo`) porte des événements clavier et, à l'épingle courante, souris ;
elle n'a **aucun événement joystick**. `--cmd-fifo` ne ralentit pas `--fast-forward` (562,9 VBL/s
avec la fifo, 565,0 sans, sur `blitter_hog`, 3 000 VBL ; 1070 à 1707 VBL/s mesurés
avec la fifo). La fifo est ouverte `O_RDONLY | O_NONBLOCK` ([D] Hatari `src/control.c:553` @ `f0736b24`, `:585` @ `36a8acf0`) : elle ne bloque pas à
l'ouverture, mais un writer laissé connecté fait rendre `EAGAIN` à chaque lecture, que Hatari
journalise à chaque trame (« command FIFO read error ») — n'ouvrir le writer que le temps d'un
message. `hatari-debug screenshot <chemin>` exige un nom de fichier.

### Clavier : `HATARI_ORACLE_KEYS` et `oracle_keys`

`tools/hatari_oracle.sh` sait tenir une touche **à la VBL près**, sans aucune attente
horloge :

```sh
HATARI_ORACLE_KEYS="900:960:57" bash tools/hatari_oracle.sh <tos> <disk> <vbls> <frame> out.png st fastfdc 1
#                    down:up:scancode  (répétable, séparés par des espaces ; espace = 57, entrée = 28)
```

Dans le manifeste, c'est `"oracle_keys": [[900, 960, 57]]` — `run_etalons.py` le traduit
en `HATARI_ORACLE_KEYS` pour `--oracle` comme pour `--oracle-check` (exemple : `nocooper`,
espace tenue vers la VBL 900).

**Le mécanisme, mesuré sur le build épinglé** :
- `--parse` pose un point d'arrêt `b VBL = N :once` par événement ; Hatari s'y GÈLE et
  attend une commande du débogueur sur **stdin** — une fifo que le script tient ;
- le script pousse alors `hatari-event keydown|keyup <scancode>` dans la fifo de contrôle
  (`--cmd-fifo`), puis `c` sur stdin. L'événement est lu par la boucle SDL au tour suivant
  ([D] Hatari `src/sdl/gui_event.c:133` @ `f0736b24`, `:157` @ `36a8acf0` → `Control_CheckUpdates`) : appliqué à la VBL **N+1**, déterministe ;
- tout prompt du débogueur reçoit un `c`, même inattendu (vu : ré-entrée après un `:file`) ;
  la boucle ne se fie qu'au `VBL=N` imprimé par le prompt pour décider ce qui est dû.

Un `keypress` (make + break instantanés) peut être **ignoré** par le
poll clavier d'une démo — tenir la touche (`down:up` distants de quelques dizaines de
VBL). Les scancodes sont ceux de l'ST (57 = espace, 28 = entrée).

⚠ **Égaliser la DURÉE d'appui.** Un `keydown`/`keyup` poussé à la main dans `--cmd-fifo` tient la
touche ~600 ms, là où `--keys-at` du headless NeoST ne la tient par défaut que **2 trames ≈ 40 ms**.
Comparer 40 ms à 600 ms n'est pas une A/B : un verdict « confirmé à l'oracle » a
déjà été rendu **FAUX** par cet écart. Côté NeoST, utiliser `--key-hold N` (1 ≤ N ≤ 216000 trames ; hors bornes, refus et code de sortie 2) pour égaliser.

### Joystick : `NEOST_JOY_SCRIPT`, ou tir au clavier par `kFire`

`hatari-event key{press,down,up}` ne débouche que sur `IKBD_PressSTKey` /
`Keymap_SimulateCharacter` ([D] Hatari `src/control.c:87-140` @ `36a8acf0`), et un `grep` de tout chemin joystick dans
`control.c` rend **vide**.

**Voie normale, celle de l'outillage** : le script joystick du patch. `NEOST_JOY_SCRIPT=<fichier>`
pose l'état du joystick 1 VBL par VBL, `NEOST_JOY_START=<VBL de la première entrée>` le cale. Le
fichier est produit par `neost-headless --joy-script-compile` : la même suite de masques est jouée
des deux côtés. `compare_titles.py --joy TRAME:FICHIER`, `make_ref_traces.py`, `drive_oracle.py`
et `hatari_oracle.sh` passent par là ; ce dernier avertit si la variable est posée et que Hatari
n'a pas chargé le script (oracle non patché). Grammaire des scripts :
[Scripts joystick](SERVER.md#scripts-joystick----joy-script-n-script---joy-script-file-n-fichier).

**Sans le patch, à la main** : faire passer le tir par une **touche**, via la configuration
joystick d'Hatari (contournement vérifié deux fois indépendamment le 2026-08-25) ; l'option
`--joystick <port>` met de même un port sur les touches curseur.

```ini
# hatari.cfg passé avec -c : le port ST 1 est piloté au CLAVIER
[Joystick1]
nJoystickMode = 2      ; 2 = émulation clavier
kFire = f              ; la touche « f » devient le bouton de tir
```

puis, sur la FIFO de commandes : `hatari-event keydown f` … `hatari-event keyup f`.
Le chemin est `Keymap_SimulateCharacter → Keymap_KeyDown → Joy_KeyDown`
([D] Hatari `src/sdl/keymap.c:836/904` @ `36a8acf0`). La règle d'égalisation de la durée d'appui ci-dessus s'applique.

### Vérifier les commandes de comparaison

`compare_titles.py` vérifie les dates avant de lancer les émulateurs. Une commande
invalide sort avec le code 2. Dans une même passe, donner des noms de fichiers
distincts aux disquettes principales, car ces noms identifient les captures.

- `--frames` prend des numéros distincts de 1 à 99 999 999, séparés par des virgules.
  NeoST exécute une trame de plus. Le pas et le nombre de tâches doivent être
  positifs. Une fenêtre de largeur nulle est admise. Après `--offset`, chaque
  fenêtre doit encore contenir au moins une VBL à partir de 1.
- `--key`, `--mouse` et `--swap` commencent à la trame 1 au plus tôt.
  Un seul `--joy TRAME:FICHIER` est admis et il peut commencer à 0.
  La dernière date de départ acceptée par le headless est 100 000 000.
- Le scancode de `--key` est décimal (0 à 255). Deux touches différentes peuvent
  partir ensemble. Pour répéter la même touche, laisser passer la trame de
  relâchement. Avec la durée par défaut de huit trames, un appui à 5 se termine
  à 13 et le suivant peut commencer à 14. La durée admise va de 1 à 216 000.
- Le banc vérifie les deux calendriers. Par exemple, deux échanges de disquettes
  à 3 et 8 se confondent sous Hatari avec `--hatari-delay-from 8 --hatari-delay -5`.
  La commande est refusée pour éviter de perdre le premier échange.

Lancer `python3 tools/check_title_cases.py` pour les 100 cas synthétiques sans
média. Ils font aussi partie de `python3 tools/run_all.py --tier fast --step check-compare-titles`.

### Souris : `compare_titles.py --mouse` et `scene_hashes`

`compare_titles.py --mouse 5200:D --mouse 5280:11111111111111111111
--mouse-step 60` injecte le même déplacement relatif et le même clic dans
NeoST et Hatari. Grammaire `.LRUDlrud123`, un caractère par trame ; `3` tient
les deux boutons ; `l/r/u/d` déplacent bouton gauche tenu (glisser-déposer). Le déplacement par défaut reste 8. Le relâchement final
occupe la trame suivante ; des scripts qui la chevauchent sont refusés.

Côté Hatari, l'injection passe par `hatari-event mousemove DX DY`
(-127 à 127), qui alimente les accumulateurs du chemin souris hôte : événement du patch
`hatari_neost_oracle.patch` jusqu'au 2026-11-26, de l'amont à l'épingle courante.
Un oracle d'une autre révision doit être rebâti ; un événement rejeté invalide
la comparaison. Le pilote n'arme qu'un arrêt d'entrée à la fois pour éviter
que les mouvements ralentissent tout le démarrage.

Les champs de rejeu `mouse` et `mouse_step` transmettent ces options.
`scene_hashes` peut verrouiller les étapes réellement inspectées : SHA-256
des pixels RGB NeoST, publié sous `neost_rgb_sha256` dans le résumé.
C'est une garde **snapshot**, distincte de la référence **hatari** : deux
menus identiques ne doivent pas valider une course. Ne pas renouveler ces
empreintes sans inspecter les scènes et justifier le changement.

## Comparaison des enveloppes sonores

```sh
python3 tools/check_sound_cases.py
python3 tools/compare_sound.py /tmp/neost-son disks/diskA.st --frames 600 --launch
```

Le premier banc exécute 100 cas synthétiques en six groupes, sans émulateur.
Le second demande ffmpeg, NeoST headless et Hatari. Il donne à chaque émulateur sa
propre copie temporaire de la disquette et écrit les verdicts dans `summary.json`.
Avec `--launch`, le comparateur cherche le plus gros PRG, TOS ou APP à la racine
d’une image ST ou MSA. Il vérifie la longueur des pistes MSA, le nom, le premier
cluster et la taille des candidats, sans parcourir leur chaîne FAT. Le verdict
`no-program` peut donc aussi indiquer une image illisible par ce sélecteur.

Le comparateur mesure le niveau RMS par fenêtres de 40 ms après retrait de la
composante continue de chaque canal. Il cherche la meilleure corrélation sur au
moins une seconde commune, dans les deux sens, borne `--window` incluse. Ainsi
`--window 8.04` admet un décalage de 201 fenêtres. À corrélation égale, il préfère
le recouvrement le plus long, puis le décalage le plus court. Les valeurs à moins
de 10⁻¹⁴ de ±1 sont ramenées à la borne pour départager les motifs périodiques.

Un verdict `silent` signifie que les deux captures ont moins de 2 % de fenêtres
au-dessus du seuil RMS de 30. Il ne valide pas le rendu d’un son audible.
Voir aussi [la portée de la comparaison avec Hatari](REFERENCE_LADDER.md).

## Comparaison temporelle des IRQ

```sh
python3 tools/run_timing_oracle.py                    # NeoST ↔ références commises
python3 tools/run_timing_oracle.py --oracle-check     # + Hatari rejoué deux fois
python3 tools/run_timing_oracle.py --strict           # même politique que le mode normal
python3 tools/run_timing_oracle.py --record-reference # reposer les références (voir plus bas)
python3 tools/test_timing_oracle.py                   # mutations du comparateur
```

Ce banc complète le cycle-bench CPU (auto-régression NeoST) et les comparaisons
pixel. Il réutilise le parseur de `trace_diff.py` et son principe de périodes,
mais vérifie aussi la phase cumulée : une IRQ perdue ou une petite dérive répétée
peuvent conserver la même période dominante.

### Sondes et configuration

Vingt cartouches libres générées par `tools/make_timing_probe.py` et
`tools/timing_extended.py` prennent la main avant TOS. Pile et tampons restent
sous 128 Ko : la MMU n'a pas encore été programmée. Les dates sont relevées sur
les PC du programme invité, sans interpréter les diagnostics propres à chaque
émulateur.

| Sonde | Configuration et mesure |
|---|---|
| Timer A | delay, division 4, donnée 192 ; 256 IRQ après 32 échauffements |
| Timer B | delay, division 10, donnée 83 ; idem |
| Timer C | delay, division 64, donnée 37 ; idem |
| Timer D | delay, division 200, donnée 17 ; idem |
| Son DMA STE | 256 octets, 50066 Hz stéréo, repeat, Timer A event-count 1 ; idem |
| Timer B vidéo | event-count 1, DE descendant ; idem, après deux VBL PAL |
| DMA disquette | lecture réelle du secteur 2 synthétique, 32 rafales de 16 octets + IRQ |
| DMA disquette, STX | même programme qu'en lecture, sur une piste Pasti à descripteurs : IDs à des angles non standard, `ReadTime` de 20 000 µs pour le secteur lu |
| DMA disquette, écriture | WRITE SECTOR du secteur 2 ; rafales vues au compteur `$FF860D` (le DMA lit la RAM) ; statut contrôlé, secteur relu sur l'image NeoST |
| Blitter HOG | 64 copies de 16×8 mots, après huit échauffements, IRQ GPIP3 |
| Blitter partagé | mêmes données, CPU scrutant BUSY pendant les transferts |
| Partagé petit / grand | 16×1 et 16×16 mots ; 64 copies après huit échauffements |
| Partagé / HOG MULU | 16×8 mots, multiplication entière dans la boucle de poll |
| Partagé / HOG TAS | BUSY posé par TAS sous verrou read-modify-write |
| Partagé / HOG RAM | même programme copié en RAM ST, créneaux GLUE actifs |
| DIVU / DIVS RAM | 24 couples (débordements compris) exécutés en RAM ST ; chaque itération comparée au cycle près |

Les deux machines utilisent STE, 1 Mo, 8 MHz, RGB/PAL et EmuTOS 256 Ko FR.
Hatari tourne avec `--cpu-exact on --compatible on --timer-d off`, configuration
et HOME temporaires, SDL dummy, graine fixe 1. Le FDC est physique (`--fastfdc off`),
sa disquette est créée dans le dossier de sortie, jamais une image utilisateur.
Les traces portent `NEOST_TRACE_CYC=1` et `cpu_disasm,cpu_video_cycles`.
Les fichiers complets, dont les deux captures Hatari distinctes (`hatari-1` et
`hatari-2`), restent dans `tests/out/timing/` pour le diagnostic.

**Trace et horloge.** `willExecute` trace une seule fois avant chaque
instruction réelle : le PC et les registres décrivent l'entrée réelle, sans
compter deux fois les continuations d'IRQ/RTE ni les attentes STOP.
L'horloge comparée est celle du Scheduler (`Scheduler::liveNow`), sans les 40 cycles
du reset : le compteur CPU brut les inclut, hors Scheduler, absorbés au premier IACK, et
une mesure à cheval sur ce rebase donnerait un faux écart de 38 cycles (**2 cycles**
sur les quatre timers dans le bon domaine). Le comparateur refuse une mutation
réintroduisant ces 40 cycles.

Les traces sans horloge, incomplètes ou non monotones, les sources absentes,
les redémarrages, les erreurs de données, les IRQ manquantes et les exceptions
mémoire font échouer le banc. Les tests du comparateur injectent aussi des
mutations : IRQ perdue, dérive lente, ancien biais de reset, suppression des
32 cycles par rafale, modification du travail CPU et retard de fin, quatre
cycles de moins sur une seule division, deux tours de scrutation de plus en écriture.

Le banc reste limité aux configurations listées. Le Mega STE à 16 MHz a le sien :
[CPU et cache MegaSTE à 16 MHz](#cpu-et-cache-megaste-à-16-mhz).

### Bornes par sonde

#### Timers MFP et son DMA

Chaque capture dure 40 trames. Pour les six sondes MFP/son, les 256 dates après
32 échauffements sont normalisées sur la première ; aucun recalage ultérieur
n'est permis. La période dominante doit être identique. Phase cumulée et
première IRQ depuis l'armement sont bornées à **4 cycles sur les timers**, et
**512 sur le son DMA** (une ligne PAL, [D] Hatari `src/includes/video.h:47` @ `36a8acf0` ;
résolution du refill HBL ; premier écart actuel 158 cycles). La sonde Timer B attend deux VBL avant l'armement pour ne pas
confondre le régime PAL avec la trame transitoire 60→50 Hz du reset ([D] Hatari
`src/video.c:906-910` @ `f0736b24` : le reset remet `$FF820A` à 0, soit 60 Hz).

#### DMA disquette : lecture, STX, écriture

Le programme scrute le premier mot de chaque rafale, avance
son pointeur de 16 octets, puis attend l'IRQ. Il vérifie tous les mots du secteur
et le statut WD1772. Les 32 dates sont comparées depuis la première rafale
(borne de 24 cycles, une itération du poll), ainsi que la date de l'IRQ depuis
la dernière rafale (4 cycles). Les 31 comptes de tours CPU entre rafales doivent
être **identiques** : cette mesure du travail effectué pendant la DMA complète
la cadence des données et détecte un stall CPU supprimé sans changement des
échéances. L'attente rotationnelle initiale est exclue, jamais ajustée pour
masquer une dérive dans les rafales. Mesure actuelle : phases et travail CPU
identiques, IRQ à −2 cycles.

**Résolution de l'écriture disquette.** La première rafale n'arrive pas au même
angle de rotation chez les deux émulateurs (NeoST rencontre le secteur environ
9 500 cycles plus tard ; cette attente initiale est exclue, comme en lecture).
La scrutation de `$FF860D` coûte 22 cycles par tour : la phase est donc bornée à
24 cycles et le travail CPU toléré à un tour près par intervalle. La lecture,
elle, reste exacte sur le travail CPU. La lecture STX a la même limite, et sa
fin se mesure depuis une dernière détection elle aussi arrondie : fin bornée à
24 cycles. Le cadencement `ReadTime` reste vérifié sans ambiguïté (une rafale
toutes les ~5 000 cycles au lieu de 4 096 ; [B] WD177X-00 p. 1-1, sha256 `a2b26709` :
250 kbit/s en double densité, soit 32 µs par octet et 4 096 cycles à 8 MHz pour 16 octets).

#### Blitter

Chaque copie réinitialise la destination et les adresses, scrute
BUSY et vérifie tous les mots copiés. Les durées armement→fin observée et
armement→IRQ sont comparées individuellement ; le compte de tours CPU qualifie
le partage de bus. Les dix sondes HOG/partagées rendent **fin à +4
cycles, IRQ à +2 en ROM / +4 en RAM et compte CPU identique**. Aucune exception KNOWN n'est admise,
les bornes restent ±4 cycles et zéro tour CPU. Les références restent des
mesures pures de Hatari, vérifiées par deux captures identiques.

Ce que ces bornes vérifient dans NeoST : les reprises PRE_START sous-instruction, les bornes
avant et après accès bus, l'exclusion de l'accès pendant lequel la tranche a commencé et
le recouvrement CPU interne jusqu'au prochain accès bus, en HOG comme en partagé. TAS mémoire reste
verrouillé entre lecture et écriture, préfetch libre. Le dispatch DMA par accès
est préservé par rebase du quantum ; les autres événements ne sont pas servis
par le seul helper PRE_START. Le crédit CPU fait partie de l'état sauvegardé : le mutant
qui l'omet fait échouer le test réel TAS D0 → snapshot → BRA (deux cycles perdus).
Le modèle : [IMPLEMENTED](IMPLEMENTED.md) ; l'histoire des correctifs :
`docs/archive/CHANGELOG_0.6.md`, entrées du 2026-10-19.

L'étalon pixel `blitter_timer`, exécuté en RAM, est à **zéro
pixel** contre Hatari : les 100 valeurs TADR et les données copiées concordent.
L'alignement RAM se fait au début du cycle, avant SYNC(2) ; un calcul au callback
médian ajoute une attente après une tranche blitter. La référence PNG provient de
Hatari (`--oracle`), sans modification des sondes ni tolérance pixel ajoutée ;
l'oracle a été reproduit deux fois.

### Reposer les références

Le palier `full` compare NeoST à la référence sans requérir Hatari. La CI
hebdomadaire `oracle.yml` vérifie en plus que deux captures Hatari reproduisent
exactement la référence commise, y compris les comptes CPU. La référence
(`tests/reference/timing_hatari.json`) porte
le pin et les SHA-256 des principaux sources temporels Hatari (dont FDC et
blitter), de la ROM, des cartouches et de la disquette synthétique. Une variation
du pin ou de ces sources bloque la redérivation. Pour reposer volontairement
les références après examen des écarts :

```sh
python3 tools/run_timing_oracle.py --record-reference
```

Cette commande exige le pin de `tools/setup_hatari.sh`, deux captures Hatari
identiques et la comparaison NeoST stricte réussie avant
toute écriture. Les autres modes ne modifient jamais les références.

## Suite de tests d'Hatari rejouée sous NeoST

```sh
python3 tools/run_hatari_suite.py        # palier full ; SKIP (code 77) sans extern/hatari
```

Les programmes de `extern/hatari/tests` qui écrivent leur verdict dans un fichier
sont posés dans `C:\AUTO` d'un disque hôte (`--gemdos`) : EmuTOS les lance au boot,
à défaut du mode `--tos none` d'Hatari. Le fichier produit est comparé ligne pour
ligne au résultat attendu versionné par Hatari. Couverts :

- `cycles/cyccheck.prg` (ST) et `blitter/blitemu.ttp` (STE). `NEOST_RAM_SLOT=0` fait échouer
  `cycles` sur sept lignes ;
- `buserror/buserr_b|w.prg` sur ST, Mega ST 4 Mo, STE, MegaSTE 4 Mo, TT, Falcon et Falcon en mode
  de bus compatible STE (bit 5 de `$FFFF8007` effacé par un programme lancé avant le test), soit
  quatorze cas ; TT et Falcon tournent sous EmuTOS 512 Ko ;
- `cpu/int_test.tos` (30 tests d'instructions entières, 68000) et `gemdos/gmdostst.tos`
  (chemins, fichiers, appels système sur le disque hôte), qui écrivent leur verdict sur la
  console : Hatari le lit sur sa sortie en `--tos none`, NeoST le relève avec
  `--console-log FILE` (ce que l'option relève, et sa limite sous `Fforce` :
  [DEV § Options et pilotage daté](../DEV.md#options-et-pilotage-daté)). Verdict : celui de leur `run_test.sh` (ni « fail » ni « error »), plus un
  compte exact des lignes `Test '…' OK` contre la table `tests[]` du source ;
- `serial/mfp_ser.tos`, `midi_ser.tos` (ST) et `scc_ser.tos` (MegaSTE) : ce qui sort du port,
  relevé par `--serial-dump`, `--midi-dump` et `--scc-dump`, doit égaler `serial/expected.txt`.

Restent hors banc : `xbios` et `mem_end`, qui appellent des extensions propres à Hatari
(`Dbmsg` en XBIOS 11, `Scrdmp` intercepté en capture) et non du matériel ST, et `screen`
(PNG au format de capture d'Hatari). Échelon de chaque verdict (les `buserror` sont des relevés de
machines réelles) : [Les verdicts hors étalons pixel](REFERENCE_LADDER.md#les-verdicts-hors-étalons-pixel).

## CPU et cache MegaSTE à 16 MHz

```sh
python3 tools/run_megaste_bus_oracle.py
python3 tools/run_megaste_bus_oracle.py --oracle-check
python3 tools/run_megaste_bus_oracle.py --record-reference
```

Onze cartouches libres, MegaSTE + EmuTOS 256 Ko FR, RAM sous 128 Ko. Les sondes
basculent à 16 MHz via $FF8E21 : lectures byte/word/long avec cache off, miss
avec remplissage ou hit amorcé, écritures word/long et contrôle des données.
Elles masquent les interruptions et n'exécutent pas de DMA. Quatre trames,
huit échauffements puis 64 durées mesurées sur les PC début/fin de l'instruction.
Hatari exprime ces intervalles stables en cycles CPU 16 MHz, NeoST en cycles bus
8 MHz : division exacte par deux côté Hatari, hors intervalle de bascule.
Aucune tolérance de cycle : les 64 durées doivent coïncider.

Référence `tests/reference/megaste_bus_hatari.json`, schéma/protocole, empreintes
ROM/programmes et sources au pin vérifiés. Enregistrement seulement après deux
captures Hatari identiques et comparaison NeoST réussie ; `--oracle-check`
rejoue ces conditions sans modifier les références. Vérifié dans `full` et la
CI oracle ; les tests des comparateurs refusent un cycle d'écart, un facteur
deux, une sonde modifiée ou un échantillon manquant. Les tests
locaux couvrent séparément les quatre phases RAM, l'invalidation avant
arbitration et la conservation d'un hit déjà lu quand la DMA change la RAM.

Ces résultats qualifient les accès CPU/cache en régime établi, pas la chaîne
globale blitter/IRQ à 16 MHz : celle-ci a son banc,
`python3 tools/run_megaste_blitter_checks.py [--oracle-audit]`, et son document,
[Blitter et IRQ MegaSTE : contrôle des domaines d'horloge](HATARI_MEGASTE_AUDIT.md)
(douze configurations, défauts d'Hatari isolés, écarts résiduels, patch diagnostique).

## Traces de référence pour `trace_diff` (2026-11-12)

`tools/trace_diff.py` lui-même (`--align-pc`, `--periods`) :
[DEV § Recettes](../DEV.md#recettes--cartouches-de-diagnostic---loopback-trace_diff-oracles-hatari).

`tools/make_ref_traces.py` produit, pour chaque titre de `tests/traces/ref_traces.json`, une
trace NeoST et une trace Hatari de la même fenêtre de jeu, avec les mêmes entrées, puis les
passe à `trace_diff.py`. Une entrée reprend un parcours de `tests/replays/replays.json`
(`replay`) ou écrit le sien (disque, ROM, `keys`, `scancodes`, `mouse`, `auto`…). NeoST trace
les trames `[neost_from, neost_from + frames]` (`--trace --trace-from --regs --irq`) ; Hatari
arme `cpu_disasm,cpu_regs` à la VBL `hatari_from` puis le coupe deux VBL après la fin, par son
débogueur (`b VBL = … :once :trace :file`). Les deux débuts diffèrent du décalage **mesuré**
entre les émulateurs (`compare_titles.py`, meilleure image dans une fenêtre), et `align_pc`
choisit le PC où `trace_diff` commence la comparaison.

```sh
/usr/bin/python3 tools/make_ref_traces.py --list
/usr/bin/python3 tools/make_ref_traces.py                      # tout, dans build/ref-traces/
/usr/bin/python3 tools/make_ref_traces.py --only arkanoid2_round1 --out /tmp/refs
```

Chaque capture laisse `neost.trace`, `hatari.trace`, `flow.txt` (flux seul), `registers.txt`
(flux et registres) et `capture.json` (commandes exactes, empreintes des médias, de la ROM et
des deux binaires, révision Hatari). Le code 0 dit que les captures sont faites, **pas** qu'elles
concordent : lire `flow.txt`. Les traces dérivent de médias privés (jeux, TOS Atari) et ne se
versionnent pas ; seule la recette l'est. Pillow est exigé par le pilote d'entrées, d'où le
`python3` du système sous macOS.

Une première divergence est un point de départ d'enquête, pas un défaut établi ; la règle de
`CLAUDE.md` s'applique (comparer les sources avant de désassembler). Les enquêtes ouvertes sur
les premières références sont au [TODO](../TODO.md).

## Patchs TOS : capturer le démarrage et auditer les ROM

Ce que chaque patch d'Hatari contourne, les résultats de l'audit du 2026-11-04 et la chronologie
du scénario TOS 2.06 :
[HATARI_DIVERGENCES § 14, TOS et configuration](HATARI_DIVERGENCES.md#14-tos-et-configuration--machinecpp--tosc).

Capturer les trois fenêtres du démarrage TOS 2.06 UK original, dans des répertoires
de sortie neufs :

```sh
python3 tools/trace_tos206_boot.py --phase reset --out build/tos206-reset
python3 tools/trace_tos206_boot.py --phase preauto --out build/tos206-preauto
python3 tools/trace_tos206_boot.py --phase auto --out build/tos206-auto
```

Le pilote fixe STE 1 Mo, RGB, CPU 8 MHz, SPACE aux trames 100/300 pendant huit
trames ; désactive patchs TOS, fast boot et fast FDC ; utilise des copies de
`diskA.st` et vérifie les empreintes des originaux. Il conserve les commandes,
la configuration effective Hatari, son commit et le diff local (`source.patch`),
les empreintes des exécutables et les
comparaisons de flux/registres. `reset` s'arrête avant le premier appui ; `preauto` va de la
trame 340 à l'entrée d'AUTO (`$E01240`) ; `auto`
reprend NeoST après les deux appuis, à `$E01240`. Son code de sortie zéro valide
la capture, **pas l'absence de divergence**. Pillow est requis par le pilote FIFO.
La graine 4/4 ne garantit pas un même angle de disque ; le premier écart trouvé
au reset précède toutefois toute commande FDC. Les événements clavier partagent
leurs numéros de trame, pas une datation commune des broches.

La reprise TOS 2.06 a aussi isolé une dérive de l'origine VBL du témoin Hatari
lors d'un callback au milieu d'une instruction. Les traces ordinaires restent
celles du binaire de référence ; les copies instrumentées et les essais de
phases imposées sont séparés et décrits dans `CASE_STUDIES.md`. Aucun réglage
de phase ni changement du témoin n'est une correction de NeoST.

Auditer ce que les patchs changent, sans disque et sans écriture dans les ROM sources :

```sh
python3 tools/audit_tos_patches.py \
  roms/tos100uk.img roms/tos102uk.img roms/tos104uk.img \
  roms/tos106uk.img roms/tos162uk.img roms/tos205fr.img roms/tos206uk.img \
  --out build/tos-patch-audit
```

Le débogueur relève ROM et RAM basse avant la première instruction du TOS dans
trois modes : patchs désactivés, patchs actifs sans fast boot, puis avec fast boot.
Le JSON conserve révision, commandes, empreintes et plages réellement différentes.

**Règle pour les rejeux** : `compare_titles.py` force `--fast-boot off --fastfdc off` toujours, et
`--patch-tos off` sauf avec `--gemdos` (sans le patch, EmuTOS cherche `A:\EMUDESK.INF` au lieu de
`C:` et ne lance rien). Les médias restent des copies identiques, et les délais matériels
ne dépendent plus de ces préférences implicites de l'oracle. Les références pixel et les seuils
n'ont pas été modifiés pour accompagner ce réglage. `--patch-tos off` est nécessaire en
plus de `--fast-boot off` pour comparer l'état initial de la RAM.

## Démarrer l'oracle en TT et en Falcon

Hatari démarre les deux machines **jusqu'au bureau GEM**, en headless, avec un EmuTOS 512 Ko
([feuille de route TT030](../TODO.md#1-feuille-de-route-du-tt030--mesures-sur-le-fer)). Relevé
fait à `f0736b24` le 2026-11-11 (écrans et durées : `docs/archive/HATARI_TT_FALCON_BOOT_2026-11-11.md`) ;
depuis, `tools/run_hatari_suite.py` rejoue ses cas TT et Falcon sous la même ROM.

**La ROM.** EmuTOS 1.4, paquet `512k` (GPL), une image **par langue** (`etos512us.img`,
`etos512fr.img`, …) et non une image multilingue. Les images EmuTOS de 192, 256 et 512 Ko sont
**versionnées** sous `roms/` (512 Ko depuis le 2026-12-04, mêmes empreintes que ci-dessous) : rien
à télécharger. Le paquet `192k` est pour ST/STE (TOS 1.x), le `256k` pour Mega ST/STE/TT/Falcon
(TOS 2.x/3.x) ; source : `emutos-{192k,256k,512k}-1.4.zip` sur SourceForge.

| Fichier | Source | sha256 |
|---|---|---|
| `emutos-512k-1.4.zip` | `https://downloads.sourceforge.net/project/emutos/emutos/1.4/emutos-512k-1.4.zip` | `1ef7bd25f61bcfc66d19debc2f0ebb0d5e5ba811ccd7f0fddfcb105bb72d1663` |
| `etos512us.img` (dans le zip) | idem | `167f5f148419a684a3646519ef12cd7be00e1a35e10040358184f4d471e27da9` |
| `etos512fr.img` (dans le zip) | idem | `6787ef0b2e5f6e372fb50f24ff6594f70416d9613fa98063ea47109b51b32a3b` |

**Les deux démarrages** (même socle que la recette ST, plus la mémoire de la machine) :

```sh
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy HOME=/tmp/hatari_home
mkdir -p "$HOME"
HATARI=extern/hatari/build/src/hatari
ROM=roms/etos512us.img
COMMON=(--tos "$ROM" --monitor vga --memsize 4
        --sound off --fast-forward on --confirm-quit off --statusbar off --drive-led off
        --alert-level fatal --run-vbls 1500 --avirecord on --avi-vcodec png)
# TT030 : 4 Mo de ST-RAM + 16 Mo de TT-RAM (Alt-RAM).
"$HATARI" --machine tt --ttram 16 "${COMMON[@]}" --avi-file /tmp/tt.avi
# Falcon030 : DSP émulé (c'est déjà le défaut de --machine falcon, on l'écrit quand même).
"$HATARI" --machine falcon --dsp emu "${COMMON[@]}" --avi-file /tmp/falcon.avi
for m in tt falcon; do
  ffmpeg -v error -y -reinit_filter 0 -i /tmp/$m.avi -vf "select=eq(n\,1450)" \
         -frames:v 1 -update 1 -pix_fmt rgb24 /tmp/$m.png
done
```

Ce que `--machine` impose [D] Hatari `src/options.c:2081-2113`
@ `f0736b24` : TT → 68030 à 32 MHz + FPU 68882 ; Falcon → 68030 à 16 MHz, DSP `emu`,
sans FPU.

**Limites connues.**

- **Lent à démarrer** : l'écran d'accueil d'EmuTOS (« Hold <Shift> to pause ») et le
  test mémoire repoussent le bureau au-delà de 1 000 VBL (bureau GEM à la VBL 1 100 en TT,
  1 300 en Falcon) ; `--fast-boot on` ne le
  raccourcit pas de façon visible (essayé sur Falcon : rien qu'un écran blanc à la
  VBL 850). Prévoir 1 500 VBL et extraire vers 1 450.
- **Bruit de journal normal** : une rafale de `WARN : Bus Error reading/writing at
  address …` au boot (EmuTOS sonde le matériel absent) ; en TT, `ERROR: Automatically
  enabling 32-bit addressing to support TT-RAM` ; en Falcon, `ERROR: Microphone:
  SDL_OpenAudioDevice failed` (pilote audio factice) et `Strange screen size 16x480`
  (transitoire de VIDEL au changement de mode). Aucun ne bloque.
- **Cette commande ne vérifie que le boot** : ni disquette, ni SCSI/IDE, ni son DMA/Crossbar, ni
  programme DSP, ni les autres moniteurs (`rgb`/`tv`/`mono`). `--cpu-exact` /
  `--compatible` n'y sont pas forcés, contrairement à `hatari_oracle.sh` : les écrire
  pour toute référence TT/Falcon, pour la même raison qu'en ST.
- La langue suit l'image (`etos512us` → anglais/clavier US) ; avec `--monitor vga` la
  fréquence de la ROM ne joue pas (le VGA balaie à 60 Hz quelle que soit la ROM ; [F] aucune
  source ouverte pour EmuTOS, à trancher par les tables VGA du VIDEL de la ROM ou par une mesure de la
  synchro verticale d'un Falcon en VGA ; pour TOS 4.04, le calcul de NeoST donne 525 lignes et 59,94 Hz :
  [Falcon030 § Compteurs et cadence](FALCON_BRINGUP.md#compteurs-et-cadence)).

## Options Hatari utiles

| Option | Effet |
|--------|-------|
| `--machine st\|megast\|ste\|megaste\|tt\|falcon` | profil matériel |
| `--tos <file>` | image TOS/EmuTOS |
| `--cpulevel <0..>` | type 680x0 (EmuTOS/TOS 2.06 seulement) |
| `--monitor mono\|rgb\|vga\|tv` | type moniteur (mono = haute rés) |
| `--country <x>` | code pays pour EmuTOS multi-langue |
| `--fast-boot on` | patche TOS/memvalid pour booter plus vite |

Signaux sans image :

- `--conout 2` : redirige la **console EmuTOS/VT-52** vers stdout — utile pour suivre le
  boot (messages, panics) sans image.
- `--trace <flags>` (`--trace help` pour la liste) + `--trace-file FILE` : trace CPU /
  IRQ / vidéo… façon MAME. Comparable aux traces NeoST headless (`trace_diff.py`).
- `--parse FILE` : exécute des commandes du **débogueur** intégré (points d'arrêt, dump
  mémoire/registres après N cycles) → introspection scriptée.
- `--log-file FILE`, `--log-level info|warn|...`.

## Pièges de capture Hatari (AVI, ffmpeg, LED, TOS ≤ 1.4, audio)

- **ffmpeg renumérote les trames en cours d'AVI si on le laisse faire.** Hatari encode chaque
  image PNG en `pal8` dès qu'elle tient en 256 couleurs, en `rgb24` sinon : le format change
  sans arrêt le long de l'AVI (nocooper : 0-2 pal8, 3 rgb24, 4-408 pal8, 409 rgb24…). À
  chaque changement ffmpeg RECONSTRUIT son graphe de filtres et le `n` de `select` **repart
  de zéro** — « frame 1000 hors de l'AVI » alors que `ffprobe` compte 1 100 images, ou pire,
  une fenêtre de scan silencieusement décalée. `hatari_oracle.sh` passe `-reinit_filter 0`
  (+ `-pix_fmt rgb24`) sur ses deux extractions depuis le 2026-09-01 ; ne pas l'oublier
  dans une commande à la main.
- **La LED disquette n'est pas une fatalité** : `--drive-led off` la supprime des captures
  (zone vérifiée entièrement noire). Le masque `buffer_noled` de `compare_screenshot.py`
  reste nécessaire tant que des références COMMISES la portent encore.
- **TOS ≤ 1.4 → forcé en mode ST.** Hatari lit la version dans l'en-tête TOS ; un EmuTOS
  **192 Ko** (`etos192*.img`) se présente en **« TOS 1.4 / Atari ST »** et Hatari **refuse**
  de le lancer en MegaSTE/TT (« TOS versions <= 1.4 work only in ST mode », bascule auto en
  ST). Pour MegaSTE il faut un **EmuTOS 256 Ko** (`etos256us/fr.img`, qui se présente
  « Atari Mega STe ») ou un TOS 2.05/2.06. C'est ainsi qu'on a tranché la question du SCU :
  EmuTOS 256K **programme** le SCU comme TOS 2.06
  ([IMPLEMENTED § Mega ST / Mega STE](IMPLEMENTED.md#mega-st--mega-ste--rtc-scu-cache-scc)).
- **Oracle AUDIO** : l'AVI embarque la piste son → `ffmpeg -i h.avi -vn -acodec pcm_s16le h.wav`
  donne le WAV de référence (48 kHz via `--sound 48000`). ⚠ Hatari applique un HPF sous-sonique
  + IIR LMC au mix ([D] Hatari `src/dmaSnd.c:699,706` @ `f0736b24`) : les métriques à composante
  continue ne sont PAS comparables à NeoST (pas de HPF sur le canal DMA ; écart à relire :
  `src/core/DmaSound.cpp:694-702` filtre aujourd'hui le mix YM+DMA du STE) — comparer des ratios de contenu (fenêtres, spectres), ou mieux :
  `--trace dmasound` logge chaque fetch FIFO (« DMA snd fifo refill adr=… ») à diff-er contre
  `NEOST_DMASND_TRACE=1` côté NeoST :
  [DEV § Sondes audio et base de temps](../DEV.md#sondes-audio-et-base-de-temps-neost_dmasnd_trace-neost_mw_trace-neost_qdelta_diag-neost_blit_trace).
- Au **premier lancement** Hatari crée `~/Library/Application Support/Hatari/` (config,
  NVRAM). Un `INFO : NVRAM not found` au boot est normal.
