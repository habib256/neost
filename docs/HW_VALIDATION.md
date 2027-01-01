# Validation sur matériel réel — registre par cible

(c) 2026 VERHILLE Arnaud. Registre de l'item du [TODO § 7](../TODO.md#7--livraison-et-interface)
« A12 — validation des paquets sur machines hôtes » : une ligne par cible de livraison, avec
la CONFIG de la machine qui a servi. Ouvert le 2026-09-01.

**À ouvrir avant de prétendre qu'un paquet tourne sur une cible.** Le document contient la mesure de
débit (`--budget`), le protocole en cinq pas, le contrôle du contenu des huit paquets, une section
par cible avec ses mesures, les vérifications et gardes qui ne demandent pas la cible, et un relevé des
navigateurs essayés avec la page web (2026-12-19, hors protocole). Les défauts trouvés en chemin sont racontés dans
[l'entrée A12 du CHANGELOG 0.6](archive/CHANGELOG_0.6.md#a12--la-première-cible-de-livraison-est-validée-sur-du-vrai-matériel-et-le-paquet-macos-nenregistrait-rien-2026-09-01).

**Toutes les passes visent la release 0.6** (sauf Android : artefact de CI `dev-ede89f6`). Aucune passe
n'est consignée sur les 0.7 ni sur la 0.8.0 (`project(NeoST VERSION 0.8.0)` dans `CMakeLists.txt`).

| Cible | Paquet | Pas 1-2 | Pas 3 confiance | Pas 4 exécution | Pas 5 débit | Date |
|---|---|---|---|---|---|---|
| [macOS arm64](#macos-arm64) | `NeoST-0.6-macOS-universal2.dmg` | ✅ | ◐ scellé ad hoc, non notarisé | ◐ headless seul, interface non observée | ✅ pire ×26,88 | 2026-09-01 |
| [Windows x64](#windows-x64) | `NeoST-0.6-windows-x86_64.zip` | ✅ | ⭘ | ⭘ jamais lancé hors CI | ⭘ | — |
| [Android arm64](#android-arm64) | `NeoST-0.6-android-arm64-debug.apk` (pas 1-2), artefact CI `dev-ede89f6` (pas 3-4) | ✅ | ✅ émulateur | ✅ émulateur arm64 API 36 ; **aucun appareil réel** | — non mesuré | 2026-11-12 |
| [Raspberry Pi (borne)](#raspberry-pi-borne) | `NeoST-0.6-raspberry-aarch64.AppImage`, `-pi400-` | ✅ | ⭘ | ⭘ | ⭘ aucun budget temps réel mesuré | — |
| [Linux x86_64](#linux-x86_64) | `NeoST-0.6-x86_64.AppImage`, `-aarch64` | ✅ | ⭘ | ⭘ non consigné | ⭘ | — |
| Web | `web-wasm.zip` (release 0.6) | ✅ somme ; licences absentes du paquet 0.6, ajoutées par la CI le 2026-09-01 | — | ⭘ non consigné | — | — |

✅ passé · ◐ partiel · ⭘ jamais fait · — sans objet. Les pas 1 et 2 datent du 2026-09-01
([détail](#contenu-et-sommes-des-huit-paquets-release-06)).

## Règle du registre : rien que du mesuré

NeoST livre huit paquets ([procédure de release](RELEASE.md#la-procédure)) et **aucun n'avait été validé sur du matériel réel** : la CI
construit, elle n'exécute pas ; le perfbench garde des *ratios* — machine-indépendants
par construction, donc incapables de dire si une cible tient le temps réel ; et l'APK
n'avait jamais quitté QEMU. Un émulateur temps réel qu'on n'a jamais lancé sur la
machine visée n'est pas un produit livré, c'est un pari.

Ce registre n'accepte que du **mesuré**. Une case vide vaut mieux qu'une case remplie
de bonne foi : c'est la règle qui donne sa valeur aux cases pleines.

## La mesure de débit : `--budget`

```sh
python3 tools/run_perfbench.py --budget          # lisible
python3 tools/run_perfbench.py --budget --json   # à archiver
NEOST_HEADLESS=/chemin/vers/le/binaire/LIVRÉ python3 tools/run_perfbench.py --budget
```

Il rend le **facteur temps réel** : trames/s mesurées ÷ balayage annoncé par la machine
émulée (50 Hz PAL / 60 Hz NTSC — lu sur la sortie, jamais supposé, cf. `CLAUDE.md`).
×1,0 = la cible émule tout juste à la vitesse du vrai ST. Bandes de lecture : **< 1,0**
la cible ne suit pas, interface exclue ; **< 2,0** le headless tient mais sans marge
pour le rendu, l'audio et le throttling ; **≥ 2,0** confort.

⚠ Il ne doit **jamais** être câblé dans un palier de test : un seuil absolu sur un
runner de CI est exactement le piège que l'en-tête de `run_perfbench.py` décrit. Il se
lance à la main, sur une cible, et son résultat se consigne ici. La **charge** de la
machine est capturée avec la mesure — une durée sans sa charge n'est pas une mesure.

### Relecture du budget

Chaque répétition monte une nouvelle copie de la disquette. La copie et son nettoyage
restent hors chronométrage. Une mesure exige un unique bilan vidéo complet du headless,
une fréquence stable entre répétitions et une durée positive et finie. Le JSON conserve
les débits et facteurs sans arrondi décimal pour retrouver le verdict aux seuils ×1 et ×2.

Le 2027-01-01, sur Apple M1, 8 cœurs, 8 Gio, Darwin 24.6.0 arm64, charge à une minute
de 5,05, headless Release 0.8.0 `074cd024f944+2856d6ae` (compilé à 22 h 30),
le meilleur de trois passages de 600 trames donne les résultats suivants.
Le modèle CPU et la RAM ont été relevés séparément par `sysctl`, inaccessible au banc
dans son environnement restreint.

| Charge | Trames/s | Balayage (Hz) | Facteur temps réel |
|---|---:|---:|---:|
| Démarrage ST | 899,4 | 50 | ×17,99 |
| Blitter STE | 800,2 | 50 | ×16,00 |
| MFP | 805,4 | 50 | ×16,11 |
| TT030 | 207,1 | 60 | ×3,45 |
| Falcon030 | 328,9 | 60 | ×5,48 |

Ces chiffres portent sur le headless local. Ils ne mesurent ni le coût de l’interface
ni celui de la sortie audio.

## Le protocole d'une passe

Cinq pas. Une passe partielle se consigne comme partielle.

1. **Intégrité** — télécharger l'asset publié, vérifier sa somme contre `SHA256SUMS.txt`.
2. **Contenu** — le paquet porte ses licences ; il ne porte **aucune ROM Atari**
   (`roms/` = `etos*` seulement).
3. **Chaîne de confiance de la plateforme** — signature/scellement, et ce que le
   système RÉPOND à l'utilisateur (macOS : `codesign --verify --deep --strict`,
   `syspolicy_check distribution` ; Windows : SmartScreen ; Android : installation
   d'un APK debug).
4. **Exécution** — le binaire LIVRÉ démarre, `--version` dit la vraie version, il
   boote EmuTOS depuis les données du paquet, **et l'interface s'ouvre et rend une
   image** (ce dernier point demande une session graphique réelle).
5. **Débit** — `--budget` sur le binaire livré, résultat + config collés ici.

---

## Contenu et sommes des huit paquets (release 0.6)

Ces deux pas ne demandent **aucun matériel** : ils se font depuis n'importe quelle
machine, sur les assets publiés. Ils sont donc soldés pour toute la surface livrée,
là où les pas 3 à 5 dépendent de la cible.

| Paquet | Somme | ROM Atari | Disquettes | Licences |
|---|---|---|---|---|
| `macOS-universal2.dmg` | ✅ | ✅ aucune | 3 démos + `diskA` | ✅ 3 |
| `windows-x86_64.zip` | ✅ | ✅ aucune | 3 démos + `diskA` | ✅ 3 |
| `x86_64.AppImage` | ✅ | ✅ aucune | 3 démos + `diskA` | ✅ 3 |
| `aarch64.AppImage` | ✅ | ✅ aucune | 3 démos + `diskA` | ✅ 3 |
| `raspberry-aarch64.AppImage` | ✅ | ✅ aucune | 3 démos + `diskA` | ✅ 3 |
| `pi400-aarch64.AppImage` | ✅ | ✅ aucune | 3 démos + `diskA` | ✅ 3 |
| `android-arm64-debug.apk` | ✅ | ✅ aucune | `diskA` seul (voulu) | ✅ 3 |
| `web-wasm.zip` | ✅ | ✅ aucune | 3 démos + `diskA` | ❌ **AUCUNE** → corrigé |

**Méthode.** `shasum -a 256 -c SHA256SUMS.txt` pour le pas 1 — **les huit passent**.
Pour le pas 2 : `unzip -l` sur les archives ; pour le bundle web, le manifeste
`files:[…]` d'`index.js`, qui est la liste FAISANT FOI de ce qu'`index.data` embarque
(17 entrées, EmuTOS seul) ; pour les quatre AppImage, `unsquashfs` n'existant pas sur ce
poste, `tools/appimage_ls.py` décompresse directement la table des répertoires
squashfs (`superbloc → directory_table_start`, blocs de métadonnées gzip) et en sort les
noms. ⚠ Sa sortie est une liste de NOMS, pas un inventaire exact : quelques entrées
portent un caractère parasite (`etos256fr.imgX`). Sans effet sur la question posée — on
cherche la présence de `tos*.img` et l'absence de `GPL-3.0.txt` — mais à savoir.

**Ce que ces deux pas ont établi** — la promesse « paquets 100 % libres » n'était
vérifiée que sur le *script* qui fabrique. Elle l'est désormais sur **les huit artefacts
réellement servis** : aucune ROM Atari nulle part, y compris dans le bundle web dont
c'était le troisième canal (fermé le 2026-08-30, ici re-vérifié sur le paquet publié).

**Licences du paquet web.** Le paquet web 0.6 publié ne contenait **aucun texte de licence** (quatre
fichiers `index.*`) alors qu'il est distribué deux fois, par le `.zip` de la release et par le site GitHub
Pages. Depuis le 2026-09-01, le job `wasm` de `.github/workflows/release.yml` pose les trois fichiers dans
`wasm/licenses/` et les vérifie, et les zippe ; le site Pages les reçoit aussi, son artefact étant le dossier
`wasm/`. Huit jobs distincts gardent les licences : sept dans `release.yml` (`linux-bionic`, `linux-arm64`,
`raspberry`, `pi400`, `macos`, `wasm`, `windows`) et `borne` dans `.github/workflows/pi-borne.yml`. Le job
`android` n'a pas de garde propre : `packaging/android/stage_assets.sh` pose les trois licences sous
`set -euo pipefail`, un `cp` qui échoue casse le build. Récit :
[entrée A12 du CHANGELOG 0.6](archive/CHANGELOG_0.6.md#a12--la-première-cible-de-livraison-est-validée-sur-du-vrai-matériel-et-le-paquet-macos-nenregistrait-rien-2026-09-01).

📌 Reste ouvert (UX, pas conformité) : la page web ne **renvoie** vers aucune licence — item « Page web :
lien vers les licences » du [TODO § 7](../TODO.md#7--livraison-et-interface).

---

## macOS arm64

**Cible** : MacBook Air M1, 8 cœurs, 8 GiO, Darwin 24.6.0 (macOS 15.6), charge 1 min
≈ 10,8 pendant la mesure (indexation Spotlight — les chiffres tombent malgré tout à
2 % de la référence du 2026-08-26, l'estimateur « meilleur de 3 » fait son office).
**Paquet** : `NeoST-0.6-macOS-universal2.dmg`, 19 605 735 o, publié 04:07:42 UTC.

| Pas | Résultat |
|---|---|
| 1. Intégrité | ✅ `90301eca…b8351` == `SHA256SUMS.txt`. Le `.dmg` a été **remplacé après** la publication du fichier de sommes (04:07 vs 04:05) — vérifié : les sommes sont bien celles de l'asset servi. |
| 2. Contenu | ✅ `roms/` = `etos192fr/us` + `etos256fr/us` seulement ; `disks/` = `nocooper`, `closure`, `cuddly_demos`, `diskA.st` ; `licenses/` = `GPL-2.0`, `GPL-3.0`, `THIRD-PARTY`. **La promesse « 100 % libre » est vérifiée sur le paquet réellement publié**, pas seulement sur le script qui le fabrique. |
| 3. Confiance | ◐ `.app` : `adhoc`, `Sealed Resources version=2 rules=13 files=27`, `Info.plist entries=9`, *valid on disk* + *satisfies its Designated Requirement*. **Le palier 0 tient sur l'artefact publié.** `syspolicy_check distribution` ne relève qu'**un seul** défaut fatal : *Notary Ticket Missing* — la cause du cul-de-sac « NeoST est endommagé » a bien disparu, il ne reste que la notarisation. Le `.dmg` lui-même, en revanche, **n'est pas signé du tout**. |
| 4. Exécution | ◐ Les deux binaires sont vraiment `universal2` (`x86_64 arm64`). `--version` dit `0.6`. Le headless livré boote EmuTOS et monte `diskA.st` depuis le paquet monté. **Le rendu de l'interface n'a PAS pu être observé** (cf. ci-dessous). |
| 5. Débit | ✅ binaire **livré** : boot ×34,56 / blitter ×31,06 / MFP ×26,88 → pire ×26,88, **confort**. Build de dev natif sur la même machine : ×26,44. **Le paquet universal2 ne coûte rien de mesurable** face au build natif. |

Recette de signature, paliers 0 et 1 : [Signature et notarisation : état et recette](RELEASE.md#signature-et-notarisation--état-et-recette).

**Défauts trouvés par cette passe, corrigés le 2026-09-01** — récit et expériences :
[entrée A12 du CHANGELOG 0.6](archive/CHANGELOG_0.6.md#a12--la-première-cible-de-livraison-est-validée-sur-du-vrai-matériel-et-le-paquet-macos-nenregistrait-rien-2026-09-01).

- Le paquet n'enregistrait jamais sa configuration : sur le `.dmg` monté, `Contents/` est en lecture seule,
  la règle d'emplacement de `neost.cfg` (`src/util/ConfigPath.hpp`) retombe sur `~/.config/neost/neost.cfg`, et rien ne créait ce
  dossier (`[cfg] cannot write … configuration NOT saved` à chaque lancement). `writeConfigAtomic`
  (`src/gui/AppConfig.cpp`) crée désormais le dossier parent ; revérifié bundle en `chmod a-w` et
  `~/.config/neost` supprimé : `neost.cfg` écrit.
- Le `.dmg` ne contenait pas de lien vers `/Applications`. `package_macos.sh` monte un dossier de présentation
  (le `.app` et le lien). ⚠ `ditto` et non `cp -R` — lui seul préserve la signature — et le sceau est vérifié
  APRÈS la copie.
- 📌 Notarisation (item « Notarisation macOS » du [TODO § 7](../TODO.md#7--livraison-et-interface)) :
  `syspolicy_check notary-submission` bute d'abord sur `Contents/MacOS/neost-headless`. La recette de
  `docs/RELEASE.md` prévoit déjà de signer le binaire secondaire en premier — elle vise juste.

**Ce qui reste sur cette cible** : le pas 4 visuel. Lancé depuis une session
d'automatisation, le `.app` prend la barre de menus mais **aucune fenêtre n'apparaît**.
Le **build de dev se comporte à l'identique** sur la même machine — le contrôle est
donc négatif : rien n'incrimine le paquet, c'est le contexte d'exécution qui ne donne
pas de fenêtre. À reprendre **à la main, dans une session graphique**, en une minute :
ouvrir le `.app`, voir le bureau EmuTOS, lire le compteur `fps` de la barre d'état.

## Vérifications statiques, sans la cible

Les pas 3 à 5 demandent la machine ; ces quatre résultats, non. Les deux premiers sont des vérifications
faites le 2026-09-01 sur les artefacts 0.6 publiés, depuis un poste quelconque ; les deux derniers sont
les gardes posées le même jour. Récit : [entrée A12 du CHANGELOG 0.6](archive/CHANGELOG_0.6.md#a12--la-première-cible-de-livraison-est-validée-sur-du-vrai-matériel-et-le-paquet-macos-nenregistrait-rien-2026-09-01).

1. **Windows, dépendances DLL : ✅ aucune manquante.** La table d'importation PE des deux exécutables ne
   cite que des DLL **système** — `KERNEL32`, `USER32`, `GDI32`, `OPENGL32`, `WINMM`, `WS2_32`, `SHELL32`,
   `msvcrt` — et le `.zip` n'embarque aucune DLL : le build MinGW est statique. Le classique « il manque
   `libstdc++-6.dll` » est **exclu**, sans machine Windows. Architecture confirmée `x86-64`, PE32+.
   Gardé par `check_dlls` de `packaging/windows/build_mingw.sh`.
2. **Raspberry Pi, plancher glibc : gardé en CI.** Les jobs `raspberry` et `pi400` de
   `.github/workflows/release.yml` extraient le symbole `GLIBC_x.y` le plus haut (`objdump -T`) et
   **échouent** au-delà de `GLIBC_2.36` (bookworm / Pi OS).
3. **Paquet en lecture seule** : phase 5/5 de `tools/smoke_package.sh`
   ([ci-dessous](#smoke-tests-sur-paquet-en-lecture-seule)).
4. **Écriture de la configuration dans un dossier absent** : `tests/selftest_logic.cpp`
   ([ci-dessous](#smoke-tests-sur-paquet-en-lecture-seule)).

**Ce que la CI exerce déjà.** **Six jobs** (`linux-bionic`, `linux-arm64`, `raspberry`, `pi400`, `macos`,
`windows`) lancent `tools/smoke_package.sh` sur le paquet — version, boot EmuTOS, disquette embarquée, HD
GEMDOS. Il manque trois choses précises : **l'interface** (aucun affichage en CI), **le matériel réel**
(thermique, GPU, budget temps réel d'un Pi, un vrai téléphone) et **le chemin d'installation d'un
utilisateur** (Gatekeeper, SmartScreen, glisser-déposer).

### Smoke-tests sur paquet en lecture seule

**Le défaut.** Les quatre premières phases de `smoke_package.sh` tournent sur un dossier EXTRAIT, donc
INSCRIPTIBLE — `squashfs-root/usr`, `dist/NeoST.app/Contents`, `_check/*/`. Le support de livraison réel,
une image montée en lecture seule, n'y est jamais exercé. Dans un dossier extrait, le
chemin portable est inscriptible et la règle d'emplacement de `neost.cfg` (`src/util/ConfigPath.hpp`) n'atteint jamais la
branche « config utilisateur » : c'est ce qui a laissé passer le défaut de configuration de macOS.

**Portée réelle de ce défaut : 5 paquets sur 8, pas seulement macOS.** Aucun paquet ne
livre de `neost.cfg` portable (vérifié sur les huit), donc tout support monté en lecture
seule bascule sur `~/.config/neost/` — c'est le cas du `.dmg` **et des quatre AppImage**,
dont le contenu est monté en lecture seule par construction. Le `.zip` Windows y échappe
(l'utilisateur l'extrait dans un dossier inscriptible), l'APK a sa propre logique de
stockage, le bundle web n'est pas concerné.
⚠ Pour le `.dmg`, c'est **mesuré** ; pour les AppImage, c'est **déduit** de trois faits
vérifiés (aucun `neost.cfg` livré, montage en lecture seule, règle d'emplacement de `neost.cfg`) — pas exécuté,
faute de machine Linux. La distinction est maintenue exprès.

**Garde système : phase 5/5 de `tools/smoke_package.sh`** (2026-09-01). Elle retire le droit d'écriture
sur le paquet, relance le binaire livré depuis un répertoire EXTÉRIEUR et vérifie qu'il démarre en rendant
une image **sans rien déposer dans son paquet**. Elle ne prouve pas le réglage lui-même — l'écriture de
`neost.cfg` est le fait du binaire GUI, qu'aucune CI ne peut lancer faute d'affichage — mais la PROPRIÉTÉ
dont ce défaut n'était qu'un cas. Mutation : une écriture délibérée dans le paquet est détectée ; les
permissions sont rendues même en cas d'échec.
⚠ `chmod` et non un vrai montage : celui-ci dépend de la plateforme (hdiutil, FUSE, root) alors que le
retrait du droit d'écriture capture la même propriété partout. Sous MSYS2 il est largement inopérant — la
phase y est faible, et c'est écrit dans le script.
La phase passe ROM et disquette en chemins **absolus**, parce que `neost-headless` résout ses médias par
rapport au répertoire courant : [DEV § Débogage headless](../DEV.md#débogage-headless-loutil-n1).

**Garde unitaire : `tests/selftest_logic.cpp`**, vérifiée par mutation. Écrire une config dans un dossier
qui n'existe pas encore doit réussir et créer le dossier ; `src/gui/AppConfig.cpp` entre dans
`neost-selftest` pour cela (il ne dépend pas d'ImGui). Mutation : correctif retiré → **2 FAIL**. Le test
voisin de la règle d'emplacement était PUR — il prouvait quel chemin la règle retient, jamais qu'on sache
y écrire.

## Windows x64

`NeoST-0.6-windows-x86_64.zip`. Aucune machine Windows ici. Le `.zip` n'est pas signé
(décision assumée : token FIPS/HSM obligatoire depuis 2023, et SmartScreen n'est qu'un
clic, pas un cul-de-sac —
[Signature et notarisation : état et recette](RELEASE.md#signature-et-notarisation--état-et-recette)).
Le protocole ci-dessus s'applique tel quel ; `run_perfbench.py --budget` gère déjà le suffixe `.exe`.

## Android arm64

`NeoST-0.6-android-arm64-debug.apk`. L'APK **entier** a tourné sur l'**émulateur Android arm64 API 36**
le 2026-11-12. Ce n'est **pas** un appareil réel : la case « appareil » reste vide — rien ici ne dit le
GPU (l'émulateur rend en SwiftShader), le tactile, l'audio ni la thermique d'un vrai téléphone.
Lancement de l'AVD, piège de l'AVD par défaut (1 cœur, 2 Go : lancer en `-cores 4 -memory 3072`) et
recette des touches : [Essayer sur l'émulateur Android](../packaging/android/README.md#essayer-sur-lémulateur-android).
Cœur seul sous `qemu-aarch64` (2026-08-11) : [Valider le cœur arm64 sous QEMU](../packaging/android/README.md#valider-le-cœur-arm64-sous-qemu).

**Config** : MacBook Air M1, 8 cœurs, 8 GiO, macOS 15.6 ; émulateur 35.4.9, AVD
`Medium_Phone_API_36` (image `google_apis_playstore/arm64-v8a`, 1080×2400, rendu
`swangle_indirect`).
**APK** : artefact CI `NeoST-dev-ede89f6-android-arm64-debug.apk` (run « Artefacts
(release) » 43198943692), puis un APK debug construit sur ce poste avec la page ROM.

| Pas | Résultat |
|---|---|
| 1. Intégrité | — artefact de CI, pas un asset publié : pas de `SHA256SUMS.txt` à confronter. |
| 2. Contenu | (cf. tableau des pas 1-2 ci-dessus, release 0.6.) |
| 3. Confiance | ✅ `adb install -r` d'un APK debug : *Success*, sans avertissement. |
| 4. Exécution | ✅ boot EmuTOS (logo puis bureau GEM) depuis les assets déballés ; souris au doigt ; **clavier** : `Ctrl+R`, `Ctrl+O`, `Ctrl+N`, saisie, Échap, Entrée reçus par le ST (captures, recette au README) ; **ROM** : bascule `etos192fr` (50 Hz, saisie AZERTY par la table FR), reprise au relancement ; `etos256fr` en STE. Défaut trouvé et corrigé : « REWIND: OFF » débordait de son bouton dans l'en-tête du menu. |
| 5. Débit | — non mesuré : `--budget` vise le headless, et un émulateur sur Mac ne dirait rien d'un téléphone. |

## Raspberry Pi (borne)

`NeoST-0.6-raspberry-aarch64.AppImage` / `-pi400-`. **C'est la cible qui motive ce registre** :
le mode borne est un objectif déclaré du projet, et personne ne sait si un Pi tient le
temps réel. `--budget` a été écrit pour ça, et `_cpu_name()` interroge
`/proc/device-tree/model` en premier — c'est là que le Pi met son identité. Une passe
prend cinq minutes le jour où un Pi est branché.

## Linux x86_64

`NeoST-0.6-x86_64.AppImage` / `-aarch64`. La plateforme est un poste de dev du projet
(CachyOS), mais aucune passe sur le PAQUET n'est consignée.

## Navigateurs (page web) — essais du 2026-12-19

Relevé daté, venu de [DEV § Builds spécialisés](../DEV.md#builds-spécialisés), qui garde la règle JSPI, l'avis
`#browserNotice`, la boucle de repli et la recette de la sonde Safari
([WebAssembly : trames garées et JSPI](../DEV.md#webassembly--trames-garées-et-jspi)). Il ne suit pas le
protocole en cinq pas et ne remplit aucune case de la ligne « Web » du tableau de tête, qui porte sur le
paquet `web-wasm.zip` de la release 0.6.

**Navigateurs.** Essayés le 2026-12-19 sur macOS : Chrome 159 et Firefox 162 par le banc
(`--browser firefox`), Safari 27.2 par une page sonde servie en local (Safari n'est pas
pilotable sans « Allow remote automation ») ; sonde non versionnée, recette : elle charge `index.html` dans un cadre de
même origine, lit `ready`, `Module.neostJspi` et la barre d'état, capture l'écran du ST par
`neost_screenshot`, monte la disquette du blit HOG du banc, et poste le tout à son serveur ;
`open -a Safari http://127.0.0.1:PORT/sonde.html`. Les trois ont JSPI. Sans JSPI, la page le dit
sous l'écran (`#browserNotice`). Démarrage accéléré de la Workstation mesuré en enveloppant
`WebAssembly.promising` (temps passé dans chaque trame, trous entre deux) : chiffres au
[CHANGELOG 0.7.9](archive/CHANGELOG_0.7.md#079--débogueur-complet-paint-editor-workstation-en-un-clic-serveur-mcp-2026-12-20).
Sans JSPI, la boucle de repli (`mainLoopBody`) enchaîne les trames du démarrage accéléré par tranches de
50 ms.

**Médias gardés dans le navigateur.** La case « Keep my floppies » (montage IDBFS `/uploads`) date du
2026-12-19. Verrou Web Locks par base : la page qui se recharge retente 2 s ; l'ancienne page tient le
verrou ~200 ms, mesuré sous Chrome 159.
