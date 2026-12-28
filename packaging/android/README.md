# Paquet Android

APK **arm64-v8a**, Android 5.0 (API 21) minimum. `./build_apk.sh [debug|release]`.

## Ce que c'est (et ce que ce n'est pas)

C'est un **troisième frontend**, calqué sur le **web** et non sur le GUI de bureau —
et ce n'est pas un choix esthétique : le GUI de bureau (`src/gui/`) rend en OpenGL **mode immédiat**
(`glBegin`/`GL_QUADS`) et pilote son interface avec `imgui_impl_opengl2`, deux choses
qui n'existent pas sur Android. Le frontend web, lui, rend déjà en **GLES 2** et
produit son son au modèle « push ». `src/android/main_android.cpp` en est la
transposition : même shader, même chaîne audio partagée (`core/AudioMix.cpp`), même
cadence sur le **temps émulé**.

Le cœur (`neost_core`) est repris **tel quel** : il ne dépend ni de GL ni de GLFW.

SDL2 fournit ce que GLFW ne sait pas faire ici : fenêtre, contexte GLES, cycle de vie
(mise en veille), tactile, manettes et sortie audio. Il est **vendorisé mais non
commité** (`extern/SDL2`, comme Hatari) — `fetch_sdl.sh` le récupère.

**État actuel** : la machine démarre sur EmuTOS, l'image et le son sont là, la souris
se pilote au doigt, une manette physique tient le port joystick 1, et un **menu**
permet de changer de disquette et de **ROM système** — donc de machine : ST, STE, et
depuis le 2026-12-04 **TT030** et **Falcon030** —, de redémarrer et
d'envoyer des touches. Pas encore de stick virtuel. Un clavier physique
(Bluetooth, USB) est relayé au ST menu fermé : symbolique d'abord, selon le pays du TOS
(`gui/StKeysSymbolic`, tables partagées avec le bureau), positionnel sinon. Clavier,
tactile et changement de ROM ont été **exécutés sur l'émulateur Android arm64 (API 36)**
le 2026-11-12 (§ *Essayer sur l'émulateur Android*) — toujours jamais sur un appareil
réel.

## La ROM système

La page **ROM** du menu propose les six EmuTOS embarquées, en huit entrées
(`src/android/AndroidRoms.hpp`, liste unique que parcourent aussi le déballage et la
lecture du choix) — l'EmuTOS 512 Ko sert deux machines :

| ROM | Machine | Balayage | Clavier |
|---|---|---|---|
| `etos192us` (défaut) | ST, 1 Mo | 60 Hz | US |
| `etos192fr` | ST, 1 Mo | 50 Hz | FR (AZERTY) |
| `etos256us` | STE, 1 Mo | 60 Hz | US |
| `etos256fr` | STE, 1 Mo | 50 Hz | FR (AZERTY) |
| `etos512us` | TT030 ou Falcon030 (experimental) | moniteur | US |
| `etos512fr` | TT030 ou Falcon030 (experimental) | moniteur | FR (AZERTY) |

Choisir une ROM **redémarre à froid** (autre OS : RAM, retour arrière et touches tenues
sont vidés) ; la disquette reste dans le lecteur. Le profil est celui de l'entrée (puis
`adjustMachineForTos` comme les autres frontends), la RAM celle du profil, le quartz
celui du headless (`resolveQuartz` : l'oscillateur de 32,215905 MHz sur le TT), et le
**pays du clavier physique** est relu dans l'en-tête de la nouvelle ROM. Le choix est
gardé dans `files/data/rom.cfg` (« `etos512fr.img falcon` » : le fichier et la machine ;
un nom seul, écrit par un APK antérieur, désigne la première entrée de ce fichier ; tout
autre contenu ramène `etos192us`) et repris au lancement suivant.

### Réglages du TT030 et du Falcon030

Sous la liste des ROM, sept rangées : **RAM**, **MONITOR** et **SOUND** de chaque
profil, et **TT030 FAST RAM** (aucune, 4 ou 16 Mo de TT-RAM, lue au démarrage). Taper une rangée ouvre la liste de ses valeurs, comme la page DONGLES.

| Réglage | TT030 | Falcon030 |
|---|---|---|
| RAM | 2, **4**, 10 Mo de ST-RAM | 1, **4**, 14 Mo |
| MONITOR | **VGA couleur**, mono 1280 × 960 | **VGA**, RGB, TV, mono (SM124) |
| SOUND | **sortie ligne**, haut-parleur interne | **casque**, moniteur, haut-parleur interne |

La RAM et le moniteur sont lus par le TOS au démarrage : changer l'un d'eux sur la
machine en marche la **redémarre à froid**, et sur l'autre profil le réglage attend son
prochain démarrage. La sortie écoutée change à chaud. Les valeurs vivent dans
`files/data/machine.cfg`, avec les identifiants de `neost.cfg` préfixés par le profil
(`tt_mem=4m`, `falcon_monitor=rgb`, `falcon_output=speaker`…) ; une clé ou une valeur
inconnue est ignorée. Pas de coprocesseur.

**Page DRIVES** (bouton du menu, TT030 et Falcon030) : le disque dur (cible SCSI 0 du TT,
IDE maître du Falcon) et le disque compact (cible SCSI 6, `.iso` ou `.cue` avec ses `.bin`)
se choisissent parmi les images du dossier d'import. Un disque dur redémarre la machine ;
le premier disque compact branche le lecteur et la redémarre, les suivants s'insèrent à
chaud. L'Atari écrit dans l'image de disque dur. Clés `tt_fast_ram=`, `tt_hd=`,
`falcon_hd=` et `cd=` de `machine.cfg`. La TT-RAM va de 4 à 1 024 Mio (au-delà de 16, cartes
de tiers, comme le GUI et `neost.cfg`, 2026-12-05) ; `tt_fast_ram=` suit la grammaire de
`neost.cfg` (`16M` vaut `16m`), une taille absente du menu est ignorée. La mémoire de
l'appareil et chaque état sauvé portent toute la TT-RAM. Non essayé sur l'émulateur ni sur un appareil (item
TODO « TT030 et Falcon030 hors du bureau : essais réels »).

**Image.** Le tampon du VIDEL et du TT change de taille avec le mode (320 × 200 à
1280 × 960, couleurs vraies comprises) ; la texture GLES2 est réallouée à chaque
changement, et l'aspect suit la règle du web et de la borne (≤ 480 px de large ou
≤ 300 lignes : pixels doublés) — 320 × 480 et 640 × 480 sortent en 4:3. Avant le
2026-12-04, l'aspect était celui du tampon brut, et la moyenne résolution du ST
(640 × 200) sortait deux fois trop large. Un tampon plus grand que
`GL_MAX_TEXTURE_SIZE` est signalé dans le logcat au lieu d'un écran noir muet.

Le **bouton Retour** d'Android (et le geste de bord, le clic droit sous DeX/ChromeOS)
est piégé (`SDL_HINT_ANDROID_TRAP_BACK_BUTTON`) : il **ouvre et ferme le menu**, il ne
quitte jamais — on ne sort que par `QUIT`. Ne pas le confondre avec le `REWIND` du
menu, qui recule la machine.

### Vrai processeur du clavier

Au bas de la page ROM, section **KEYBOARD** (2026-12-19) : *KEYBOARD PROCESSOR* bascule entre le
clavier simulé (défaut) et le HD6301 réel, qui exécute la ROM de 4 Ko du clavier ; *LOAD KEYBOARD
ROM...* (*REPLACE...* une fois fournie) ouvre le sélecteur de fichiers d'Android
(`ACTION_OPEN_DOCUMENT`, aucune permission). Cette ROM appartient à Atari : l'APK ne la contient
jamais (liste blanche de `stage_assets.sh`, contrôle du listing dans `build_apk.sh`).
`NeoSTActivity` copie le fichier choisi (8 Ko au plus) dans `files/data/ikbd.rom.new` ; la boucle
le reconnaît comme les autres frontends (4 096 octets et CRC-32, `Ikbd::isMcuRom`), le garde sous
`files/data/ikbd.rom` (stockage privé, effacé avec l'application) ou le refuse et l'efface ; le
résultat s'affiche sous la section. Le mode vit dans `files/data/keyboard.cfg` (`real` ou
`simulated`) ; une ROM absente ou refusée au lancement ramène le clavier simulé. Changer de mode
redémarre le clavier et vide l'anneau du retour arrière (ses instantanés portent l'autre réglage).
Avec le vrai processeur, un appui et son relâchement reçus avant qu'une trame ait tourné gardent
la touche enfoncée trois trames (sinon la ROM, qui lit la matrice, ne la voyait pas).

**Recette jouée le 2026-12-19** sur l'émulateur (APK debug de ce poste, JDK 17, ROM de l'auteur
poussée dans `Download/` puis effacée) : un faux fichier de 4 Ko choisi au sélecteur est refusé
(logcat « keyboard ROM refused », rien gardé, mode simulé) ; la vraie ROM est acceptée
(`ikbd.rom` et `keyboard.cfg` = `real` dans le stockage privé, « keyboard: real HD6301 processor
(LLE) ») ; RESTART à froid puis le bureau EmuTOS 192 US : la souris au doigt ouvre le menu File et
sélectionne DISK A, la boîte NEW FOLDER reçoit `AQWZM12` tapé par `input keyevent` ; relance de
l'application : le vrai processeur revient ; bascule en simulé puis retour au réel par *REPLACE*.
Limite vue : `input keycombination -t 200 CTRL O` n'ouvre pas la fenêtre avec le vrai processeur
(l'ouvre avec 1 000 ms, et en simulé avec 200 ms). Les deux touches arrivent ensemble ; la ROM les
rapporte dans l'ordre de sa scrutation, O sans doute avant Ctrl. [F] Explication non vérifiée :
à trancher en relevant les octets reçus par l'ACIA pendant l'accord. Une main qui presse Ctrl avant
O n'est pas concernée. Manette et retour arrière en mode réel : non joués sur l'émulateur.

## Où mettre ses disquettes

La ludothèque scanne **deux** dossiers :

- le stockage **interne** (`…/files/data`) — la disquette embarquée `diskA.st` et les
  ROM ; inatteignable sans root ;
- le stockage **externe propre à l'application**,
  `Android/data/net.gistlabs.neost/files` (`.debug` en plus pour l'APK de debug) —
  c'est là qu'on **copie ses images depuis un ordinateur, par USB (MTP)**, sans
  aucune permission. Le menu affiche ce chemin ; `RESCAN` relit la liste.

⚠ Depuis Android 11, les gestionnaires de fichiers *sur l'appareil* n'ouvrent plus
`Android/data` : la copie se fait depuis un ordinateur. Un import par le sélecteur
de fichiers système (SAF) reste à faire.

## Mises à jour de l'APK et données déballées

Les **ROM EmuTOS** sont redéballées quand le contenu embarqué change : un témoin
`data/.assets-stamp` porte une empreinte FNV-1a des assets ROM (noms, tailles, octets).
Ce n'est pas l'identité de build de `src/BuildInfo.hpp` : `neost_build_info` n'est pas
lié à la bibliothèque Android, et l'empreinte change exactement quand les octets
changent. **`diskA.st` n'est jamais écrasée** si elle existe : le FDC y écrit au fil de
l'eau, c'est la disquette de l'utilisateur. Toutes les copies sont atomiques
(fichier `.tmp` puis `rename`).

## Le menu, décalqué de la borne

Le menu (`src/android/AndroidMenu.cpp`) reprend la **grammaire du menu borne** —
elle a été pensée pour être lue à distance et pilotée sans clavier, ce qui est
exactement la contrainte d'un téléphone :

- voile sombre, machine **en pause** derrière ;
- ludothèque en rangées énormes, le disque inséré en vert, les **suites** du jeu en
  cours (face B, disk 2…) teintées et remontées en tête ;
- **insérer ne redémarre pas** (modèle « vraie machine ») : seul `RESTART` relance ;
- page **clavier** séparée, ancrée en bas, machine qui **tourne** — c'est ce qui
  permet de répondre à un « PRESS SPACE » sans figer le jeu ;
- `REWIND` recule d'environ une seconde et referme le menu. Comme sur le bureau, le
  retour arrière est **éteint par défaut** : la bascule `REWIND: OFF/ON` est en tête du
  menu. Budget de 24 Mo, une vingtaine de secondes. Un refus s'affiche en pied de menu.
- page **DONGLES** (2026-11-12), la page Dongles du bureau au doigt : une rangée par
  emplacement (clé du port cartouche, puis joystick 0 et 1, RS-232, imprimante, bouton de
  cartouche) avec ce qui y est branché ; taper une rangée ouvre la liste de ses choix
  (une clé joystick n'est proposée que sur le port que sonde son jeu, depuis le 2026-11-13).
  Brancher ne redémarre
  rien. Un bouton Multiface/Ultimate Ripper branché ajoute `PRESS … BUTTON`, qui referme
  le menu. Le choix vit dans `files/data/dongles.cfg`, au format partagé avec le web
  (`io/DongleTable.hpp`, `formatDongleSetup` : `cart=cubase3`, `joy1=leaderboard`…), et
  se rebranche au lancement. La table `disks/dongles.txt` du bureau (branchement
  automatique selon le nom de l'image) n'est pas reprise.

Les listes (ludothèque, ROM, dongles) défilent **au doigt** depuis le 2026-12-04 : ImGui ne
fait défiler qu'à la molette ou par sa barre, et les réglages du TT et du Falcon, sous les huit
ROM, n'étaient atteignables qu'en visant la barre. Au-delà d'une demi-ligne de glissé, la
rangée pressée est relâchée sans être choisie.

Le tri de la ludothèque n'est pas réécrit : `io/MediaScan` est **partagé** avec la
borne (scan borné, détection des suites, ordre de proximité).

Deux écarts assumés avec la borne, dictés par le support : les rangées sont
**tapables** (pas seulement navigables au curseur), et les actions sont sur une
**rangée horizontale** — empilées comme sur un téléviseur, elles ne laissaient que
deux jeux visibles sur un écran de téléphone tenu en paysage.

### Voir le menu sans téléphone

Le menu ne dépend que d'ImGui et de `io/MediaScan` : une cible de bureau le dessine.

```sh
cmake --build build --target neost-menu-preview
./build/neost-menu-preview disks/st 2.0
# page ouverte d'emblée et capture PPM à la 5ᵉ trame (puis sortie) :
./build/neost-menu-preview disks/st 2.0 dongles:2 /tmp/dongles.ppm   # menu|keys|rom|dongles[:N]
```

C'est ainsi qu'a été trouvée l'erreur de mise à l'échelle du premier jet (tailles en
pixels multipliées par l'échelle alors que la police l'était déjà : rangées deux fois
trop hautes, deux jeux visibles, actions hors cadre). Sur appareil, ça se serait vu à
la première installation — ici, en dix secondes.

## Construire

```sh
sdkmanager --install "platforms;android-34" "build-tools;34.0.0" \
                     "ndk;27.2.12479018" "cmake;3.22.1"
export ANDROID_HOME=~/android-sdk
export JAVA_HOME=~/jdk17          # cf. le piège jlink ci-dessous
./build_apk.sh debug              # → app/build/outputs/apk/debug/app-debug.apk
NEOST_GRADLE_JOBS=3 ./build_apk.sh debug   # poste de 8 Go : 3 compilations natives au plus
```

Sur le Mac de développement (2026-11-12), le SDK d'Android Studio
(`~/Library/Android/sdk`) n'avait ni `sdkmanager` ni NDK : on y a déballé les
*command-line tools* (`cmdline-tools/latest`, archive `commandlinetools-mac-*` de
dl.google.com), puis installé `platforms;android-34`, `ndk;27.2.12479018` et
`cmake;3.22.1` par `sdkmanager --sdk_root=$HOME/Library/Android/sdk`, sans aucun
privilège. Le JDK 23 du système est trop récent pour Gradle 8.9 : un Temurin 17
déballé n'importe où suffit (`JAVA_HOME=…/Contents/Home`).

Le natif est bâti par le **CMakeLists racine** du dépôt (branche `if(ANDROID)`), pas
par un fichier dupliqué ici : une seule définition de `neost_core` pour les quatre
plateformes.

## Pages de 16 Ko (Android 15)

Les appareils Android 15 à pages de **16 Ko** refusent de charger une bibliothèque dont
les segments `LOAD` sont alignés sur 4 Ko. `app/build.gradle` passe donc
`-DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON` à CMake (NDK r27), et AGP ≥ 8.5.1 aligne
les `.so` non compressées sur 16 Ko dans l'APK. Contrôle après un build :

```sh
unzip -o app/build/outputs/apk/debug/app-debug.apk 'lib/*' -d apk-libs
llvm-readelf -l apk-libs/lib/arm64-v8a/libneost.so | grep LOAD
                         # la colonne Align doit valoir 0x4000 (et non 0x1000)
```

(`llvm-readelf` est dans `$ANDROID_HOME/ndk/<version>/toolchains/llvm/prebuilt/*/bin`.
Même contrôle pour `libSDL2.so` et `libc++_shared.so`.)

**`targetSdk` reste à 34**, volontairement : Google Play exige désormais un
`targetSdk` plus récent pour publier, mais le relever peut imposer une autre version
d'AGP/Gradle — et les pièges ci-dessous montrent ce que coûte un tel décalage. À faire
avec un appareil sous la main, pas à l'aveugle.

## Trois pièges rencontrés

- **`jlink` manquant.** Le plugin Android construit ses « system modules » avec
  `jlink` ; un `openjdk-21-jre-headless` n'en a pas, et l'erreur ne dit pas qu'il
  manque un paquet. Il faut un **JDK complet** (Temurin déballé dans `$HOME` suffit).
- **Gradle 8.1 du gabarit SDL2 refuse le JDK 21.** On épingle donc Gradle 8.9 +
  AGP 8.5.2, décalés par rapport à `extern/SDL2/android-project` — c'est voulu.
- **La garde SDL bloquait le cœur seul.** `-DNEOST_ANDROID_APP=OFF` construit
  `neost_core` + `neost-headless` pour arm64 **sans** SDL : c'est ainsi qu'on valide
  le cœur sur l'architecture cible (cf. ci-dessous).

## Essayer sur l'émulateur Android

Un émulateur n'est pas un appareil (GPU logiciel SwiftShader, pas de tactile ni de
thermique réels) — mais il exécute l'APK **livré**, entier : SDL, GLES2, ImGui, le
cœur, et le chemin des touches d'Android jusqu'à l'IKBD. C'est ce que QEMU (ci-dessous)
ne fait pas. Sur Apple Silicon, l'image `arm64-v8a` tourne en virtualisation native.

```sh
SDK=~/Library/Android/sdk; ADB=$SDK/platform-tools/adb
# ⚠ -cores 4 -memory 3072 : l'AVD par défaut (1 cœur, 2 Go) swappe et SystemUI
#   part en ANR — l'émulation n'avance plus et rien ne répond aux entrées.
$SDK/emulator/emulator -avd Medium_Phone_API_36 -no-window -no-audio -no-snapshot \
    -no-boot-anim -cores 4 -memory 3072 &
$ADB wait-for-device
until [ "$($ADB shell getprop sys.boot_completed | tr -d '\r')" = 1 ]; do sleep 3; done
$ADB shell settings put secure immersive_mode_confirmations confirmed   # bulle plein écran
$ADB install -r NeoST-*-android-arm64-debug.apk      # artefact CI : gh run download
$ADB shell am start -n net.gistlabs.neost.debug/net.gistlabs.neost.NeoSTActivity
$ADB exec-out screencap -p > shot.png                # 2400×1080, paysage
$ADB logcat -s SDL/APP                               # journaux du frontend
```

**Piloter.** Le tactile est un pavé relatif : `input swipe X0 Y0 X1 Y1 600` déplace la
souris (≈ 1,4 pixel d'écran par pixel de glissé à l'échelle de ce téléphone),
`input tap` clique **là où est la souris**, pas là où l'on tape. ⚠ Le point chaud de la
flèche GEM est sa **pointe** : viser un bouton par le milieu de la flèche rate le clic.
Les touches : `input keyevent KEYCODE_A`, et les accords par
`input keycombination -t 200 KEYCODE_CTRL_LEFT KEYCODE_O` (API 33+ ; `-t` tient
l'accord 200 ms, la valeur jouée ici). Elles passent par le clavier
virtuel d'Android (source `KEYBOARD`) puis le même `onKey` de SDL qu'un clavier USB.
`adb emu event send EV_KEY:…` (le clavier `qwerty2` de l'émulateur) n'atteint **pas**
l'invité sur l'émulateur 35.4 : `getevent` ne voit rien passer.

**Recette jouée le 2026-11-12** (APK de la CI `ede89f6` pour le clavier US, puis un APK
debug construit sur ce poste avec la page ROM) — EmuTOS 192 US : `Ctrl+R` ouvre
« Switch resolution? », `Ctrl+O` sur l'icône DISK A ouvre la fenêtre du lecteur, `Ctrl+N` la boîte NEW FOLDER, où `A Q W Z M 1 2`
s'inscrivent `AQWZM12`, `Échap` vide le champ et `Entrée` valide (sablier, dossier
créé). Puis page ROM → `etos192fr` : redémarrage sur le bureau français, et les mêmes touches
`A Q W Z M` s'inscrivent encore `AQWZM` sous le TOS français — la table AZERTY du pays
a pris le relais (en positionnel pur, ce serait `QAZW,`). Relance de l'application :
la ROM FR est reprise (`rom.cfg`). `etos256fr` démarre en STE (bureau à l'icône
IMPRIMANTE), et le retour à `etos192us` repasse en ST. Captures : non versionnées.

**Recette jouée le 2026-12-04** (APK debug construit sur ce poste, `NEOST_GRADLE_JOBS=3`,
JDK 17) : au premier lancement, les six EmuTOS se déballent et l'ancien `rom.cfg`
(`etos192us.img` seul) redémarre le ST. Page ROM → « EmuTOS 512K US - Falcon030 » : bureau VGA
640 × 480 en 4:3 ; réglage FALCON030 MONITOR → RGB : redémarrage à froid, bureau 840 × 491 avec
ses bordures, `machine.cfg` écrit ; TT030 MONITOR → mono (le Falcon continue), puis « EmuTOS
512K US - TT030 » : bureau 1280 × 960 ; relance de l'application : `rom.cfg` = `etos512us.img tt`,
le TT repart en mono ; retour au ST : 1 Mo. L'APK debug est compilé en -O0 : le Falcon y met
de 40 s à 2 min pour atteindre son bureau, selon la charge du Mac — aucune mesure de cadence
n'en sort. Le défilement au doigt des listes du menu a été ajouté APRÈS cette séance : il est
compilé (NDK, aperçu de bureau), pas rejoué sur l'émulateur.

Ce que l'émulateur **ne** prouve pas : la couche `.kl`/`.kcm` d'un vrai clavier
(disposition choisie dans les réglages Android, AZERTY physique), que `input` court-circuite.

## Vérifier sans appareil

Le cœur pour arm64 se valide **hors Android**, en le compilant pour ARM64 Linux et en
le lançant sous `qemu-aarch64` : on compare alors sa sortie à celle du x86-64.

```sh
cmake -B build-arm64 -DCMAKE_TOOLCHAIN_FILE=<toolchain-arm64>.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build-arm64 --target neost-headless -j
qemu-aarch64 -L <sysroot> ./build-arm64/neost-headless roms/etos192us.img \
    --frames 200 --screenshot a.ppm --sound-dump a.wav
./build/neost-headless roms/etos192us.img --frames 200 --screenshot x.ppm --sound-dump x.wav
cmp a.ppm x.ppm && cmp a.wav x.wav      # doit être IDENTIQUE
```

Mesuré le 2026-08-11 : **image et son identiques au bit près**. Perf : 1000 trames ST
(20 s émulées) en 7,1 s sous QEMU — or QEMU coûte lui-même un facteur 5 à 10, donc du
temps réel très confortable sur du silicium ARM réel. À re-mesurer sur appareil.

## Données embarquées, et la licence

`stage_assets.sh` ne copie que **EmuTOS** (GPL, six images dont les deux 512 Ko du TT
et du Falcon), `disks/diskA.st` et les textes de licence — ~3 Mo, avec un garde-fou qui refuse tout autre fichier. **Aucun TOS Atari**, aucun jeu : la politique
du Play Store est plus stricte que celle des paquets de bureau, qui redistribuent
`tos102uk`/`tos162uk`. L'utilisateur importera ses propres images quand le sélecteur
de fichiers existera.

## Signature

`assembleRelease` produit un APK **non signé** : aucune clé n'est dans le dépôt, et il
n'y en aura pas. Pour publier :

```sh
apksigner sign --ks ma-cle.jks --out neost.apk app-release-unsigned.apk
```

L'APK `debug`, lui, est signé avec la clé de debug d'Android : il s'installe
directement (`adb install -r app-debug.apk`) mais ne se publie pas.

## Reste à faire

Stick et boutons virtuels · import de disquettes (SAF) · import de ROM utilisateur ·
réglages restants (RAM de la famille ST, volume, zoom ; TT-RAM, coprocesseur et disque
dur du TT et du Falcon) · sauvegarde d'état · bruits de lecteur · effets CRT
(portage du GLSL de bureau vers ES 3) · **mesures et essais sur appareil réel**.
