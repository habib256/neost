# Changelog archivé — NeoST 0.5.4 et avant
Versions 0.5.4 (2026-08-23) à 0.5 (2026-08-10) et chantiers datés du 2026-08-23 au 2026-06-15, dans l'ordre inverse ; texte d'origine, seules les cibles des liens sont recalées.
Registre daté : chemins entre accents graves (depuis la racine du dépôt), symboles et §§ du TODO valent à la date de l'entrée. Version courante et index : [CHANGELOG.md](../../CHANGELOG.md) ; après : [0.6](CHANGELOG_0.6.md).

## 0.5.4 — dongles, ports, MIDI vérifié (2026-08-23)

Depuis la 0.5.2 : **clés de protection** (Cubase rouge/noire, Notator/Creator, Leader
Board, Cricket Captain, B.A.T. II, Music Master, Jeanne d'Arc, Multiface, Ultimate
Ripper, DAC Pro Sound) avec page Dongles, `disks/dongles.txt` et oracle de rejeu ;
**page Input par port** (souris / manette / clavier sur chaque DE-9) ; **Cubase Lite
vérifié note à note** en headless, corpus MIDI piano/blues ; port MIDI ALSA sous Linux ;
save-state v16. Détail dans les chantiers datés ci-dessous.

## Page Input : ce qu'on branche dans les deux ports joystick (2026-08-23)

Vue **par port** au lieu d'une liste de manettes : « Port 0 (mouse port) » = souris
(défaut) / auto (2ᵉ manette) / clavier / telle manette ; « Port 1 » = auto (1ʳᵉ manette) /
clavier / telle manette. S'exprime sur le mécanisme existant (rôles par GUID `joymap=`,
émulation clavier, nouveau `port0=mouse|auto`) : la fenêtre Joystick et le menu borne
restent cohérents. **Changement de défaut** : une 2ᵉ manette ne prend plus le port souris
toute seule (`port0=mouse`) — on l'y branche explicitement, ou `port0=auto` pour
l'ancien comportement. Un joystick qui occupe le port 0 **débranche la souris hôte**
(`g_port0Joystick`), comme sur un vrai ST ; les clés de protection du port (page Dongles)
s'affichent à côté.

## Dongles, 2e passe : oracle de rejeu, un périphérique par port, port cartouche abstrait (2026-08-23)

Revue d'architecture du chantier dongles, six manques corrigés :
1. **Oracle** — format de trace de référence (`R3`/`R4`/`U`, `docs/EXTENSIONS.md`),
   `--key-log FILE` l'écrit, `--key-replay FILE` rejoue une capture (matérielle ou NeoST)
   contre la machine d'état sans machine et sort 0/1 ; recette de capture documentée.
2. **Un périphérique par port** — `PortDevices` remplace l'enum unique « à la Steem » :
   `joy0=`/`joy1=`/`rs232=`/`printer=`/`cartbutton=`, `--plug PORT=DEVICE`, connecteurs
   vérifiés (une clé joystick entre dans les deux DE-9, le GUI signale le mauvais port),
   coexistence. `disks/dongles.txt` branche la clé d'un jeu au montage (emplacements vides
   seulement), GUI, borne et headless.
3. **Port cartouche abstrait** — `core/CartDevice.hpp` : les périphériques s'abonnent aux
   signaux /ROM3, /ROM4, /UDS ; le `Bus` boucle sur la liste (plusieurs clés possibles),
   plus de `dongleUds` spécial dans le wrapper CPU. `CubaseDongle` → `CartridgeKey`.
4. **Observabilité** — page Dongles : sondages, dernier octet, état, armement.
5. **Save-state v16** — `PortDevices` sérialisé (oscillateur, date, périphériques branchés).
6. **DAC Pro Sound** — bloc DC propre amorcé au branchement (plus de clic), fader `mix_dac=`
   page Sound.
Non couvert : les frontends WASM/Android n'exposent toujours pas les dongles.

## Formats d'état v12 à v16 : ce que chaque version sérialise (2026-08-21 au 2026-08-23)

*Récapitulatif retiré de `docs/EXTENSIONS.md` le 2027-01-01 ; les entrées datées de cette archive portent déjà
chaque numéro (v12 : UltraSatan et NetUSBee ; v12 → v13 : retrait de FujiNet ; v14 : `CubaseDongle` ; v16 :
dongles, 2e passe). Recoupé avec `src/core/Machine.cpp` : drapeau `16u` pour la clé (v14), `usatan.serialize`
(v12), `dongle.serialize` (v14/v15), `ports.serialize` (v16).*

- v12 : UltraSatan et ISP1160 sérialisés (les champs actuels de l'ISP1160 et du routage clavier datent de la v59, src/core/Machine.cpp).
- v13 : drapeaux d'en-tête bit 2 = UltraSatan, bit 3 = NetUSBee.
- v14 : clé du port cartouche, drapeau bit 4.
- v16 : périphériques des ports (oscillateur de Cricket, date de Music Master).

## Page « Dongles » et adaptateurs de port : `PortDongle` (2026-08-23)

Après les clés Steinberg, **les autres** : recherche sur les dongles ST (Steem SSE, WinUAE,
MiSTery, forums — inventaire dans `docs/EXTENSIONS.md`), puis transcription des onze
adaptateurs que Steem émule. `--adapter NAME`, `adapter=`, nouvelle page **Dongles** de la
configuration (la clé Steinberg y déménage depuis la page MIDI). Joystick : **Leader Board /
10th Frame** (haut+bas), **Cricket Captain / Rugby Coach / Multi Player Soccer Manager**
(oscillateur `%1100`/`%1101`). RS-232 : **B.A.T. II** (CTS à 0), **Music Master** (DTR → DCD
retardé de 200 cycles), **Jeanne d'Arc** (DCD sur décroissance de RTS|DTR). Parallèle :
**Pro Sound Designer**, DAC 8 bits sur le port imprimante (Wings of Death, Lethal Xcess sur
STF) — R15 horodaté et rejoué par le YM avant son HPF. Boutons **Multiface ST** (GPIP7) et
**Ultimate Ripper** (RI) : page Dongles ou `--button-at N`, relâchés à la VBL. Crochets :
`Mfp::setGpipReadHook`/`setMonitorButton`, `YM2149::setPortBDac`, sonde joystick IKBD, abonné
port A. **OFF par défaut**, étalons inchangés (`--tier full`), auto-tests par protocole.
**Clé C-Lab Notator / Creator** (`--dongle notator`) : les équations de l'EP600, publiées
par TPH en octobre 2025 et transcrites en C dans le firmware SidecarTridge `md-notator`,
sont portées dans `CubaseDongle` — bascule d'armement `FEEDB1` sur /ROM4 (`$FA00EA`),
8 bascules D cadencées par UDS (désarmée) ou par la **descente** de /ROM3 (armée), resets
asynchrones D8/D9 ; nouveau crochet `rom4Read` dans le `Bus`, save-state **v15**.
Non émulés faute de relevé public : Log 3 (EP330), Pro-24, Avalon, Zodiac.

## Cubase Lite joue un SMF en headless, et on le vérifie note à note (2026-08-23)

La chaîne « classiques du piano → Cubase Lite → Pianoteq » tenait déjà (sortie CoreMIDI
horodatée du 21/08), mais rien ne la **prouvait** sans oreille. Désormais :
`neost-headless --midi-dump FILE` journalise chaque octet MIDI OUT daté de son cycle
68000 ; `tools/midi_compare.py` le confronte au SMF donné au séquenceur (notes, ordre,
vélocités, durées, pédale CC64, pente de tempo, gigue) ou le convertit en SMF (`--to-smf`) ;
`tools/run_midi_sequencer.py` rejoue tout le scénario — boot TOS 1.04 sur un lecteur GEMDOS
temporaire, **auto-lancement de Cubase** par la ligne `#Z` de `DESKTOP.INF`, *File → Import…*
à la souris relative (`--mouse-at`), nom de fichier tapé au clavier **AZERTY** (nouveau
`--azerty` : sur TOS FR, `M` tombait en virgule), Enter du pavé (`|`) = Play — et tranche :
**PASS**, 200 notes, pente 1,001, gigue σ 0,4 ms. Étalon du palier `fast` (≈3 s).
Corpus **piano classique**, un dossier 8.3 par compositeur (`disks/midi/BACH`, `MOZART`,
`BEETHOVE`, `CHOPIN`, `HAYDN`, `SCARLATT` — 159 pièces : inventions, sinfonies et Clavier bien
tempéré I de Bach, 17 sonates de Mozart, sonates de Beethoven/Haydn, préludes et mazurkas de
Chopin ; partitions Humdrum de C. S. Sapp, CC BY-NC-SA, rendues par music21, sources et `.krn`
sous `disks/midi/sources/`) ; le blues déménage en `BLUES/`. Un canal, une piste de notes par
fichier — Pianoteq ne voit plus de note-on en double.
Les 159 pièces classiques ont été passées par `tools/run_midi_sequencer.py --song …` (2026-08-23).
Trois quirks **de Cubase Lite** trouvés par l'étalon et absorbés par `midi_simplify.py` :
une armure (méta 0x59) en cours de morceau lui fait **jeter la piste de notes** à l'import
(gardée au tick 0 seulement) ; doublure à l'unisson ou note répétée sans trou → note coupée à
2 ms (`--detach` : fusion, troncature, tick de séparation) ; note-off un tick interne en
avance (tolérance de durée à part). `disks/midi/README.md` : provenance, recette Pianoteq.

## Clé Steinberg sur le port cartouche : `CubaseDongle` (2026-08-23)

`--dongle cubase3|cubase2|auto`, page MIDI, `dongle=` — **OFF par défaut**. Clé **rouge**
(Cubase 3.10 / Score / Audio : EPLD 5C060, 16 bascules T, A8 → D8, cadencée par /ROM3) et clé
**noire** (Cubase 2.01 : PAL16R8, A1-A8 → D8-D15, cadencée par **chaque** front /UDS du CPU —
crochet `udsDone` dans `NeostMoira`, un test de bool par accès). Banque `/ROM3 $FB0000-$FBFFFF`
(pas `$FA0000` : le TOS ne sonde que /ROM4, la clé cohabite avec le HD GEMDOS). Équations
transcrites de MiSTery (`cubase2_dongle.v`, `cubase3_dongle.v`) ; Hatari n'émule aucune clé.
Save-state **v14** (état de la clé + drapeau). ⚠ Fidèle aux équations, **pas encore confrontée
à un Cubase à clé** (aucun dans le dépôt) — cf. `docs/EXTENSIONS.md`, `TODO.md`.

## Warnings de build éliminés (2026-08-23)

`Ne2000.cpp` (constantes CR inutilisées), `SlirpBackend.cpp` (`register_poll_fd` dépréciés
sous libslirp ≥ 4.8 : pragma + `SlirpCb` remplie en place, le constructeur de déplacement
implicite déclenchait l'avertissement hors de portée du pragma), `CMakeLists.txt`
(`neost_core` lié deux fois via `neost_net` PUBLIC → `ld: duplicate libraries`).

## Pages servi par la CI : `wasm/` sort du dépôt (2026-08-23)

**Le bundle WebAssembly n'est plus commité.** Le job `wasm` de `release.yml` le dépose
en **artefact Pages** et un job `pages` le publie (`build_type=workflow`). Une seule
construction Emscripten par push — le job existant sert les deux usages, l'archive de
release et la démo en ligne. `wasm/` est gitignoré ; `cmake --build build-web --target
neost-web` le régénère pour qui veut la démo hors ligne.

**Ce que ça règle.** En `build_type=legacy`, Pages servait la branche : le dépôt était
publié **en entier** sur habib256.github.io/neost/, ROM Atari et jeux compris — une
contrepartie qui avait été assumée faute de mieux (cf. `TODO.md` § contenu propriétaire).
Le déploiement par artefact ne publie QUE le bundle. Et la CI ne pose plus de commit de
bot sur `main` à chaque push, ce que faisait la recommission du bundle.

**L'URL change** : la démo passe de `/neost/wasm/` à la **racine** `/neost/`. Le lien du
README suit.

Troisième et dernier état d'un aller-retour assumé : garde de fraîcheur
(`tools/wasm_stamp.sh`, rouge sans réparer) → recommission par la CI (réparait, mais
commit de bot systématique) → déploiement par artefact.

## Cartes SD UltraSatan amorçables : `tools/make_hd_image.py` (2026-08-22)

Un dossier hôte devient une carte SD que le **vrai TOS** monte en C:, pilote compris.
`make_hd_image.py SRC OUT.img` écrit la table de partitions Atari AHDI à la main
(aucun outil hôte ne la connaît : ce n'est pas un MBR DOS), délègue le FAT16 à mtools,
et **greffe automatiquement le pilote** depuis un disque donneur détecté dans `hd/`.
Aucun pilote n'est embarqué dans le dépôt — HDDRIVER est commercial ; on reprend celui
que l'utilisateur possède déjà. Vérifié `drvbits=$00000007` (A B C) sous **TOS 1.04,
TOS 2.06 et EmuTOS**.

**L'amorçage HDDRIVER est en deux étages, chacun gardé par une somme `$1234`** — et
c'est là que tout se joue. L'étage 1 (secteur racine, que le TOS n'exécute que si sa
somme vaut `$1234`) choisit la partition dont le drapeau masqué par `$F8` vaut `$80`,
lit son premier secteur, **refait la même somme dessus** (`cmp.w #$1234,d0` / `bne` →
abandon) et seulement alors saute dedans. Deux conséquences, toutes deux constatées en
échec avant d'être comprises au désassembleur :

- `mformat` écrit un secteur DOS de somme quelconque ⇒ l'étage 1 refuse de l'exécuter,
  et la trace ACSI s'arrête pile après les secteurs 0 et 2. On rétablit `$1234` par un
  mot d'ajustement en `$1FE`, là où DOS met `$55AA`.
- le code de l'étage 2 commence à **`$34`**, cible du `BRA.S` de tête, donc il empiète
  sur les 2 derniers octets du champ « nom de volume ». Le copier depuis `$36` laisse
  ces 2 octets s'exécuter et fait dérailler l'étage 2 **en silence**.

Le BPB de mformat (FAT16, 512 o/secteur) convient tel quel : l'étage 2 sait le lire,
il n'y a pas à reproduire la géométrie du donneur.

**Piège de méthode consigné** : `--keys` tape APRÈS le boot, or TOS 2.06 attend une
touche sur son écran mémoire — utiliser `--keys-at 700 " "`, faute de quoi aucun disque
dur ne se monte et l'on croit à une divergence d'émulation. Et juger sur `_drvbits`
(`$4C2`) et les vecteurs `hdv_*` (`$472`), jamais sur les icônes du bureau : elles
viennent des lignes `#M` de `NEWDESK.INF` et s'affichent sans lecteur monté.

## libmt32emu vendorisé — le MT-32 cesse d'être une option de machine (2026-08-22)

**Munt (`libmt32emu` 2.8.3) passe de dépendance système à copie vendorisée**, dans
`extern/mt32emu`, liée en **statique**. Le `find_package(MT32Emu CONFIG QUIET)` exigeait
`brew install mt32emu` / `libmt32emu-dev` : aucun runner de CI ni aucune image de release
ne l'installait, donc le Roland MT-32/CM-32L n'existait **dans aucun binaire livré** — et
son absence ne se signalait que par une ligne de configuration. Le TODO du 2026-08-21
(« embarquer le `.dylib` ou compiler Munt en statique ») est fermé par cette seconde voie.

Code d'amont **intact** ; seul le `CMakeLists.txt` du dossier est de NeoST — il remplace
les 578 lignes d'amont (installation d'en-têtes, export de paquet CMake, `.pc`) par ce que
NeoST utilise : API C++ seule, statique, rééchantillonneur interne, aucune dépendance
externe. Les en-têtes sont recopiés dans `build/generated/mt32emu/mt32emu/` — les sources
d'amont s'incluent à plat (`"Synth.h"`) alors que NeoST écrit `<mt32emu/mt32emu.h>` —
même schéma que Moira. `add_subdirectory` est placé **après** le garde-fou GLFW : seul le
GUI s'en sert, inutile de le compiler pour les cibles headless, Android et WASM.

Licence : LGPL 2.1+, compatible avec la GPL 3 de NeoST (§ 3 de la LGPL), et l'édition de
liens statique est couverte puisque NeoST publie ses sources, cette copie comprise.
Détails et marche à suivre pour une mise à jour : `extern/mt32emu/NEOST_VENDOR.md`.
⚠ Les ROM Roland ne sont toujours pas incluses (`roms/mt32/`, à fournir).

## FujiNet retiré : NeoST n'émule plus que du matériel qui a existé (2026-08-22)

**Le FujiNet virtuel est supprimé du projet.** Il n'a jamais existé de FujiNet pour
l'Atari ST : c'était un *binding de référence* inventé ici, greffé sur l'opcode vendeur
ACSI `$60`. Un émulateur d'Atari ST n'a pas à porter du matériel imaginaire — et ce
sous-système était par ailleurs le moins tenu du dépôt (`FujiHostLive` : **0 %** de
couverture sous la suite complète).

Retiré : `io/FujiDevice.{cpp,hpp}`, `net/FujiHost.hpp`, `net/FujiHostLive.{cpp,hpp}`,
`net/FujiHostReplay.{cpp,hpp}`, `net/MiniJson.{cpp,hpp}`, `net/HttpClient.{cpp,hpp}`,
les fixtures `tests/fixtures/fuji/`, `dev/fujinet/`, `gemdos/DEMOS/NWGET.TOS`, les
drapeaux `--fujinet*` / `--fuji-selftest`, les clés `fujinet*=` de `neost.cfg`, l'étalon
`fuji_selftest` et la section FujiNet de `docs/EXTENSIONS.md`.

**Ce qui reste et ne bouge pas.** Le modem Hayes, l'anneau MIDI, EtherNEC, NetUSBee et
l'UltraSatan sont intacts — tous correspondent à du matériel réel. La couche socket
partagée qui vivait dans `HttpClient` (namespace `neonet` : `tcpConnect`, `sockSend`,
`sockRecv`…) est extraite dans **`net/Socket.{hpp,cpp}`**, dont c'est désormais le seul
rôle ; le modem et l'anneau MIDI y sont repointés. `NEOST_FUJI_TRACE` devient
`NEOST_NET_TRACE`. Les programmes ST `MIDITEST.C` / `MODMTEST.C`, qui testent le MIDI
ring et le modem, migrent de `dev/fujinet/` vers **`dev/netdemo/`** avec leur `build.sh`.

**Effet de bord bienvenu sur l'ACSI** : l'opcode `$60` était routé vers le périphérique
virtuel sur une cible ; il retrouve le **rejet strict sur toutes les cibles**, exactement
comme le port de `hdc.c`. NeoST est donc *plus* fidèle qu'avant sur ce point.

**Save-states : v12 → v13.** `FujiDevice` et `Acsi::fujiPending_` quittent le flux, et
les bits de drapeau d'en-tête se décalent (bit1 = EtherNEC, bit2 = UltraSatan, bit3 =
NetUSBee). Les `.state` antérieurs sont refusés avec un message explicite.

**Vérification** : `--tier full` vert — 19 étalons, dont les 11 comparaisons pixel, **0
pixel de différence**. Le retrait est neutre sur tout ce que la suite couvre.

## `docs/FUJINET.md` renommé, et un backend Internet réel pour la NE2000 (2026-08-22)

**Renommage.** `docs/FUJINET.md` devient **`docs/EXTENSIONS.md`** : le fichier documentait
depuis longtemps *toutes* les extensions NeoST — UltraSatan (stockage), NetUSBee, EtherNEC,
modem Hayes, anneau MIDI — alors que son nom n'annonçait que le FujiNet, **qui n'a jamais
existé sur Atari ST** (c'est le seul binding « de référence » du lot, sans matériel
correspondant). Un tableau en tête distingue désormais ce qui a réellement existé de ce qui
est une invention NeoST. `git mv` (l'historique suit), 17 fichiers de références mis à jour.

**`NetBackendSlirp` (en cours).** Le TODO « EtherNEC — backend réel » est attaqué :
`src/net/SlirpBackend.{hpp,cpp}` donne à la NE2000 émulée un accès Internet par **NAT en
espace utilisateur** (libslirp, le routeur de QEMU) — aucun privilège, pas de pcap ni de TAP.
L'ST reçoit 10.0.2.15/24, passerelle 10.0.2.2, DNS 10.0.2.3, DHCP servi par SLIRP. Option
CMake `NEOST_WITH_SLIRP` (pkg-config), drapeaux `--slirp` / `--slirp-restricted`, auto-test
`--slirp-selftest`. **3 vérifications sur 4 passent** (ARP, DHCP, compteurs) ; la sortie
réelle (DNS, opt-in `NEOST_SLIRP_ONLINE=1`) reste à finir — état détaillé, pièges déjà
résolus et pistes dans `TODO.md`, entrée en tête de liste.

Trois pièges de libslirp valent d'être retenus : ses callbacks `register_poll_fd` sont
*deprecated* mais appelés **sans test de nullité** (SIGSEGV à la première socket sortante) ;
`clock_get_ns` doit partir de zéro, sinon toute socket UDP naît « expirée » et meurt au
premier tour ; et SLIRP **ARPe l'invité** avant de lui livrer un paquet — sur un vrai ST
c'est la pile TCP/IP qui répond.

## La CI reconstruit ET recommite le bundle `wasm/` — plus de garde, plus de rouge (2026-08-22)

La démo en ligne est le dossier `wasm/` **commité** (Pages sert la branche). Conséquence :
toute modification de `src/**` le périmait, et la garde `tools/wasm_stamp.sh --check`
rendait la CI **rouge** jusqu'à une reconstruction manuelle — le 2026-08-19, puis le
2026-08-21 (chantier UltraSatan/NetUSBee). La garde faisait son travail (sans elle, la
démo restait périmée en silence) mais elle **signalait** au lieu de **réparer**.

Désormais, sur push de `main`, le job `wasm` de `release.yml` recommite le bundle qu'il
vient de construire : `[skip ci]` pour ne pas boucler, rien de commité s'il est identique
(emcc est déterministe à version d'emsdk égale), et en cas de push concurrent il repart du
nouveau sommet en y redéposant le bundle. Le dossier reste donc dans l'arbre de travail
(`git pull` après le run) et la démo suit les sources sans intervention.
`tools/wasm_stamp.sh` est supprimé.

Essai intermédiaire écarté : déployer Pages depuis l'**artefact** de CI (`build_type=workflow`,
`upload-pages-artifact` → `deploy-pages`). Ça marchait — démo à jour par construction, et le
dépôt n'était plus publié — mais le bundle disparaissait de l'arbre de travail, ce que le
mainteneur ne veut pas. Pages reste donc en `build_type=legacy` (`main/(root)`), avec sa
contrepartie assumée : le dépôt est publié en entier, ROM comprises (cf. `TODO.md`).

## Page Sound : mixeur par source + choix MT-32 / CM-32L (2026-08-21)

Configuration → Sound : **faders** YM2149, son DMA (STE), bruits du lecteur, MT-32 (0-200 %,
100 % = matériel), appliqués à chaud et persistés (`mix_ym=`, `mix_dma=`, `mix_drive=`,
`mix_mt32=`). YM et DMA sont dosés **en amont du LMC1992** (`neost::mixEmulatedFrame` reçoit
deux gains optionnels ; headless et web restent neutres, l'image sonore de référence ne
bouge pas — la voie DMA est rendue seule, dosée, puis le YM rejoint le mix). Même page :
sorties MIDI (GM, CoreMIDI, MT-32) et **modèle Roland Auto / MT-32 / CM-32L** (`mt32_model=`,
réouverture de Munt à chaud ; le chargeur ne retient que les ROM complètes et préfère
CM-32L 1.02, jamais la variante CM-32LN).

## Sorties MIDI hôte : synthé GM, port CoreMIDI, Roland MT-32/CM-32L (Munt) — livraison sans gigue (2026-08-21)

Le MIDI OUT de l'ACIA a enfin des oreilles côté hôte (`src/audio/MidiOutMac.*`, macOS) :
**synthé General MIDI intégré** (DLSMusicDevice) et **port CoreMIDI virtuel « NeoST MIDI OUT »**
(GarageBand, Logic, synthés logiciels). Mesure sur Cubase Lite : tempo exact (pente hôte/ST
1,0007) mais livraison au fil de l'exécution = **gigue ±60 ms** (σ 28 ms), le « bizarre » —
l'émulation avance par rafales de trames. Correctif : **livraison horodatée** — chaque octet est
daté de son cycle 68000 (`MidiAcia::setMidiSinkTimed`), ancré sur l'heure réelle de sa trame
(`emuNext`) + 30 ms d'avance fixe, et délivré par un thread à l'heure dite.
Et l'expandeur que visaient les morceaux d'époque : **Roland MT-32 / CM-32L** via
**libmt32emu (Munt, LGPL 2.1)**, optionnel au configure (`brew install mt32emu`), ROM Roland à
déposer dans `roms/mt32/`. Rendu DANS la sortie audio de NeoST, événements datés à
l'échantillon (`Synth::playMsg(msg, timestamp)`) : l'horloge est l'audio, gigue nulle par
construction (`src/audio/Mt32Synth.*`, `Audio::produceFrame(frameCycles, frameEndCycle)`).
Menu *Machine → MIDI OUT → …* ; `neost.cfg` : `midi_out_gm=`, `midi_out_port=`, `midi_out_mt32=`,
`mt32_roms=`. Traces : `NEOST_MIDI_TRACE` (cycle ST par octet), `NEOST_MIDIOUT_TRACE` (heure hôte).

## Câble de bouclage MIDI débranché par défaut — Cubase Lite charge ses morceaux (2026-08-21)

L'ACIA MIDI rebouclait en permanence OUT→IN (câble de test du diagnostic Atari). Avec le
MIDI Thru de Cubase/MROS, chaque octet émis revenait et repartait : larsen infini, « gel » au
chargement de `JAMMER.ALL` (73 IRQ RX pour 73 TX dans le save-state du gel). La fiche devient
**optionnelle et débranchée par défaut** (`MidiAcia::setLoopback`, `--loopback` branche RS-232
ET MIDI, menu *Machine → MIDI loopback cable*, `midi_loopback=`). Cas détaillé dans
`docs/CASE_STUDIES.md`. Le test « M MIDI » du diagnostic exige donc `--loopback`.

## Fenêtre « Keyboard » : le clavier ST en photo, toutes ses touches cliquables (2026-08-21)

Menu *Windows → Keyboard* (`showKbd=` dans `neost.cfg`) : la photo `pic/Black_Keyboard_AtariST.jpeg`
(décodée par `stb_image`, nouveau `extern/stb`, domaine public) avec une zone par touche →
scancode IKBD (`Ikbd::keyEvent`) : appui tenu tant que la souris l'est, Shift/Control/
Alternate/CapsLock collants (armés d'un clic, relâchés après la touche suivante), surbrillance
et info-bulle `nom ($scancode)`. Les libellés fantaisistes de la photo sont mappés à leur
position sur un vrai ST (grande touche à gauche de Z = Shift gauche, « Splift » = Shift droit,
« Ne » = Insert, « Rel » = Clr/Home, « PgDn » = Delete, vierge sous Tab = `~, pavé
« Num Lock / × ÷ » = ( ) / *). `src/gui/KeyboardWindow.cpp` ; `pic/` est livré par
`stage_free_data.sh`.

## Ctrl+Alt+F : bascule bureau ⇄ borne au clavier (2026-08-21)

Même action que `F8`, sous forme de chord hôte (discipline de `Ctrl+Alt+G` : `F` seul va
toujours à l'IKBD, le relâchement du chord est absorbé). `onKey` dans `src/main.cpp`.

## UltraSatan + NetUSBee : le vrai couple stockage/réseau du ST (2026-08-21)

Le FujiNet virtuel est un binding de référence sans matériel ; l'écosystème ST, lui, a tranché
autrement : **UltraSatan** (SD sur ACSI) et **NetUSBee** (Ethernet + USB sur le port cartouche).
Les deux sont maintenant émulés, OFF par défaut, sans effet sur les étalons.

- **UltraSatan** (`src/io/UltraSatan.*`, hooks dans `Acsi`) : 2 slots = cibles ACSI 0-1 (ID
  réglable en headless), INQUIRY `JOOKIE  UltraSatan` (RMB, n° de slot, v1.20), slot vide =
  NOT READY / medium not present, horloge propre sur les cycles émulés, et les **paquets ICD
  `$20 'US…'`** portés du firmware v1.20 (atarijookie/ce-atari) : `CurntFW`, `RdCl`/`WrCl`
  (magie `RTC`), `RdINQRN`/`WrINQRN`, `RdSt`/`WrSt` (magie `$83 $03 $17`), `RdLog` ; `RdFW`/`WrFW`
  refusés (pas de dataflash émulée). Garde-fou : les paquets `'US'` ne sont routés que sur les
  slots — toute autre cible reste byte-identique à `hdc.c`. **EmuTOS monte C:** depuis une image
  SD générée (`tools/make_usatan_hd.py`, partition GEM FAT16) sans un octet de pilote.
- **NetUSBee** (`src/io/Isp1160.*` + `io/Ne2000` inchangé) : contrôleur hôte USB ISP1160 décodé
  aux adresses du pilote FreeMiNT (`isp116x.h`) — latch `$FA0000`, lecture `$FA8000`, données
  `$FB8000`, commande `$FBC000`, accès MOT avec effets de bord une fois par accès CPU. ID `$6120`,
  reset logiciel, registres OHCI/ISP, hub racine **vide** (2 ports), ATL achevée en
  `DeviceNotResponding`. ⚠ Fenêtre LSB partagée avec le CR de la NE2000, consigné.
- **Tests** : `--usatan-selftest` (15 checks, séquence **LongRW** exacte de `US_CONF` — la première
  version lisait le statut APRÈS la bascule R/W, que le matériel efface : le harnais avait tort,
  pas le cœur) et `--netusbee-selftest` (11 checks, primitives **raw** du pilote — idem : le
  harnais utilisait la variante swappée que le pilote n'emploie pas pour les registres), tous
  deux au palier `fast`. Verdict série **`usatan_netusbee`** : une carte SD générée (16 Mo, GEM
  FAT16) qu'EmuTOS monte en C: et dont il lance `AUTO\USTEST.PRG` — programme 68000 relogeable
  qui pilote les deux cartes comme les logiciels d'époque. Trois règles EmuTOS apprises en chemin
  (`bios/blkdev.c`, `bios/disk.c`) : disque dur présent ⇒ la disquette n'est plus amorcée ; un
  secteur racine exécutable n'est lancé que sur un disque SANS partition reconnue ; FAT12/16 par
  le nombre de clusters (> 4084 ⇒ FAT16) — une partition de 2 Mo était lue en FAT12 et la chaîne
  du PRG cassait. (Et Rwabs ne revient jamais depuis un secteur de boot : Floprd.) Save-states **v12**.
- GUI : case UltraSatan + slot 2 (page Hard Disks), case NetUSBee exclusive d'EtherNEC (page
  Network) ; `neost.cfg` : `ultrasatan=`, `sd2=`, `netusbee=`. Headless : `--ultrasatan`,
  `--ultrasatan-id N`, `--sd1/--sd2 IMG`, `--netusbee`.

## Cuddly Demos ré-activé : l'oracle Hatari n'est pas déterministe (2026-08-19)

L'étalon `cuddly_demos` était **désactivé depuis le 2026-08-01** au motif que « l'animation
est à une PHASE différente » (au mieux 16023 px d'écart, jamais 0). Ce verdict est **réfuté**,
et le coupable n'était pas NeoST.

- **NeoST rend cette démo BYTE-IDENTIQUEMENT à Hatari** : 0 px / 114766 sur **220 trames
  consécutives** (3300-3519 côté NeoST, 3361-3580 côté oracle).
- **Ce qui manquait était la bonne trame oracle.** Hatari fait `Hatari_srand(time(NULL))`
  (`sdl/main_sdl.c`) et tire avec ce RNG la **position angulaire initiale de la disquette**
  (`fdc.c`) : la durée du boot — donc la numérotation des trames de l'AVI — **change d'un run
  à l'autre**. Mesuré : la même trame NeoST tombait sur la trame Hatari **n+61** dans un run
  et **n−2** dans un autre ; deux runs lancés à quelques secondes d'intervalle, eux, sont
  identiques. Un balayage à `frame:` figé ne pouvait pas converger — il cherchait au mauvais
  endroit, pas trop court.
- **Outillage : `oracle_scan: N`.** `hatari_oracle.sh` accepte `HATARI_ORACLE_SCAN` (extrait
  la fenêtre au lieu d'une image) et `run_etalons.py --oracle` retient la trame **identique**
  à la capture NeoST — jamais la « moins pire » : installer une image simplement proche
  figerait un écart au lieu de le signaler. Aucune correspondance ⇒ échec bruyant, et c'est
  alors une vraie divergence. Les **7 étalons qui bootent un disque** en sont équipés.
  La capture NeoST passe donc AVANT l'oracle dans `run_one` (elle sert de clé de recherche).
- Résultat : `cuddly_demos` repasse **actif, `ref_kind: oracle`, `max_diff_px: 0`** — la
  trame retenue par le scan est à **+60** de la nominale et à **0 px**. Plus aucun étalon
  désactivé dans la suite ; `--tier full` vert.

## Découplage juridique de la suite d'étalons + licences dans les paquets (2026-08-19)

Le seul point 🚨 du `TODO.md` — 79 Mo de contenu sous copyright suivi par un dépôt public —
était bloqué par un **couplage technique** : 12 étalons dépendaient de deux ROM Atari, donc
les retirer « cassait mécaniquement la CI ». Ce couplage est levé, sans perdre un pixel de
couverture. Paliers `fast` et `full` verts avant comme après.

- **4 étalons migrés sur EmuTOS, à 0 px près.** `overscan_top`, `trace_odd`, `scroll_8264`
  et `scroll_8265` tournent sur `etos192fr`/`etos256us` au lieu de `tos102uk`/`tos162us`.
  Leur programme est un **secteur de boot autonome** (il pose lui-même résolution, palette,
  base écran) : le TOS ne fait que le charger. Vérifié plutôt que supposé — capture EmuTOS
  vs capture TOS propriétaire = **0 px / 114816**, références `tests/reference/` **inchangées**,
  et l'**oracle Hatari lui-même est byte-identique entre les deux ROM**.
- **ROM absente : deux cas, plus un seul.** `run_etalons.py` sépare ROM libre et ROM
  propriétaire (`rom_is_free()`) : une `etos*` manquante reste un ÉCHEC (dépôt cassé), une
  `tos*` manquante SAUTE l'étalon et le **recense** dans un bloc dédié. Vérifié bout-en-bout
  en retirant les deux ROM : suite **verte** avec 6 étalons déclarés non exécutés, au lieu de
  8 échecs. Reste alors 7 auto-tests + 5 étalons machine (ST ×2, STE ×3).
- **Ce que la confrontation à l'oracle a révélé au passage** : `scroll_8264`/`scroll_8265`
  sont à **0 px** de Hatari → leurs références sont promues `ref_kind: oracle` (PNG 832×552
  commis, `.ppm` supprimés). Mais `overscan_top` est à **194 px (0,17 %)** et `trace_odd` à
  **22 px (0,02 %)** de l'oracle, **sur les premières lignes de trame** — écarts que leurs
  références en self-capture ne pouvaient pas voir. Indépendants de la ROM (mesurés
  identiques sous les deux). Consignés en 11ᵉ passe de `docs/HATARI_DIVERGENCES.md` et dans
  `etalons.json` ; références laissées en `snapshot`, car ni les promouvoir ni les
  re-baseliner ne serait honnête tant que l'écart n'est pas expliqué.
- **Les paquets partaient sans aucune licence.** `stage_free_data.sh` copie désormais
  `licenses/GPL-3.0.txt` (NeoST), `licenses/GPL-2.0.txt` (EmuTOS) et un `THIRD-PARTY.txt`
  qui nomme chaque composant, sa licence et **l'offre de source** ; idem dans l'APK. Les
  **8 vérifications de paquet** de `release.yml`/`pi-borne.yml` échouent maintenant si une
  licence manque — c'est l'absence de cette garde qui rendait la non-conformité invisible.
- **`NEOST_PACKAGE_NO_ATARI_TOS=1`** construit un paquet 100 % libre (EmuTOS seul), gardes
  CI comprises. Le défaut est INCHANGÉ : les paquets bureau continuent d'embarquer
  `tos102uk`/`tos162uk`. Le `TODO.md` prétendait le contraire (« les paquets bureau étaient
  déjà propres ») — corrigé, la décision revient au mainteneur.
- **L'oracle Hatari n'était nulle part.** `extern/hatari` est gitignoré, n'est pas un
  sous-module, et aucun script ne le rapatrie : sur cette machine il était **absent**, alors
  que `CLAUDE.md` et `HATARI_AUTOMATION.md` le décrivaient comme « bâti dans le dépôt ».
  Cloné, bâti (v2.6.1-devel) et la recette écrite — avec les deux options macOS sans
  lesquelles le build échoue : `-DCMAKE_OSX_ARCHITECTURES=arm64` (sinon édition de liens
  x86_64 contre des bibliothèques arm64) et `-DENABLE_OSX_BUNDLE=0` (sinon `ibtool` part en
  `Abort trap: 6` et make **supprime le binaire déjà lié**).

## Passe de cohérence doc ↔ code, 3ᵉ tour (2026-08-19)

Dernier tour, sur les docs restées hors périmètre (CLOSURE_CHANTIER, MOIRA_WINUAE_CONVERGENCE,
HATARI_AUTOMATION, empaquetage Raspberry) et sur les affirmations chiffrées, qui vieillissent
sans prévenir. Palier `fast` vert.

- **La feuille de route disait encore d'attendre l'oracle.** `TODO.md` gardait une section
  « à reprendre une fois l'oracle Hatari bâti » : l'oracle EST bâti, et **cinq de ses six items
  sont faits** grâce à lui (V1, V2, S2, S3, M1). La section dit maintenant ce qui a été traité et
  ce qui reste — beam-sync par-ligne, résidus V3, D3, `UpdateTimers`, arrondi FPU.
- **Le contrôle négatif mort traînait à un deuxième endroit** : `TODO.md` affirmait aussi
  « Détection prouvée : `NEOST_ALIGN_OFF=1` → exit 1 ». Corrigé comme dans `TEST_SOFTWARE.md`.
- **Chiffres re-mesurés plutôt que recopiés** : le palier `fast` était annoncé à ~0,1 s / ~0,3 s
  dans deux docs — il fait **~3 s** aujourd'hui (il a absorbé le round-trip save-state, le
  contrôle de la disquette livrée et quatre auto-tests de plus). La liste des auto-tests P0 et
  celle des clés relues par `--from-cfg` ont été alignées sur le code au même endroit.
- **Deux sondes d'instrumentation citées comme utilisables n'existent plus** : `NEOST_EXC_DIAG`
  (NeoST) et `NEOST_HAT_IPLDIAG` (Hatari patché). `MOIRA_WINUAE_CONVERGENCE.md` le dit désormais
  en tête — les mesures restent valables, les commandes non. Les 27 autres `NEOST_*` du doc ont
  été vérifiées vivantes une par une.
- **Dernières ancres ré-ancrées** : `updateGlueState` (Shifter, +600 lignes de dérive),
  `recordSyncWrite`, `restartVideoCounter`, `dacTable`, les quatre sites `envFlag` de
  `CLOSURE_CHANTIER.md`, `lineLenOn_`, le latch de bordure gauche dans `TODO.md`. Après quoi le
  balayage automatique ne remonte plus que des faux positifs (symboles Hatari, homonymes).

## Passe de cohérence doc ↔ code, 2ᵉ tour (2026-08-19)

Suite de la passe du jour, sur ce qu'elle avait explicitement laissé de côté : le reste des
ancres `fichier:ligne`, et les docs qui n'avaient pas encore été confrontées au code (KIOSK,
FUJINET, TEST_SOFTWARE, TODO, empaquetage). Palier `fast` vert avant comme après.

- **Cinq divergences CORRIGÉES étaient encore décrites comme des défauts ouverts** dans
  l'inventaire maître — dont une **HAUTE** et deux **ÉLEVÉES**. `HATARI_DIVERGENCES.md`
  annonçait leur correction dans le chapeau de la 3ᵉ passe, mais les entrées détaillées, elles,
  n'avaient jamais été retouchées : SCU jamais réinitialisé (`Scu::reset(bool cold)` existe et
  est appelé), propagation des NaN FPU (l'opérande réel est renvoyé quiété), SNaN→SNAN
  (`flag_signaling` distinct → `EXC_SNAN`), INQUIRY ACSI `buf[4]` (valeur fixe 31), masques
  FPCR/FPSR (`&0xFFF0` / `&0x0FFFFFF8`). Idem plus bas pour **S3** (gain LMC ×2) et **S4**
  (table DAC mesurée), que le tableau des priorités donnait pourtant ✅. Toutes marquées, avec
  le *avant* conservé et l'ancre du correctif. Un inventaire qui liste comme à faire ce qui est
  fait coûte une deuxième fois le travail.
- **Le compteur `$FF8909/0B/0D` « au cycle » était porté depuis le 2026-08-06** (`liveCounter`
  ≙ `DmaSnd_GetFrameCount`) mais restait en « Reste » dans `CYCLE_ACCURACY.md` et en TODO. Seule
  la confrontation à l'oracle de la quantification HBL du refill reste ouverte — c'est ce qui est
  écrit maintenant.
- **Un contrôle négatif qui ne contrôlait plus rien** : `TEST_SOFTWARE.md` donnait
  `NEOST_ALIGN_OFF=1 … --spec512-selftest doit échouer`. La variable a disparu du code —
  vérifié : le test sort **0**. Le vrai garde-fou est la première vérification du test, qui
  ÉPINGLE `kSpec512AlignCyc` à −25 ; c'est elle qui est documentée.
- **Inventaire des étalons refait** : la doc en listait une poignée et disait Union Demo « à
  rapatrier » alors que `etalons.json` en compte **19** (7 auto-tests + 12 étalons machine,
  `union_demo` présent mais `optional`). La liste des auto-tests P0 ignorait `--msa-selftest`,
  `--fuji-selftest`, `--enec-selftest` et `neost-selftest`.
- **`--fuji-selftest` fait 17 vérifications, pas 11** (`EXTENSIONS.md`) — les cas-limites ACSI
  (`count=0` ⇒ 256, plafond MODE SENSE, reset) ont été ajoutés sans que le compte suive.
- **L'APK Android a une interface depuis le 2026-08-11** (menu décalqué de la borne,
  `src/android/AndroidMenu.cpp`) ; `CLAUDE.md` disait encore « pas d'interface ». Ce qui reste
  vrai, et qui est conservé : il n'a jamais tourné sur un appareil réel.
- **Frontends recomptés** : l'en-tête de `CMakeLists.txt` parlait de « deux frontends » et
  `IMPLEMENTED.md` de `neost` + `neost-headless` — il y en a quatre (plus `neost_net` et
  `neost-selftest`). Le sélecteur `--cpu musashi|moira` y était encore annoncé comme un choix,
  dix lignes sous le paragraphe qui explique le retrait de Musashi.
- **Reste des ancres `fichier:ligne` ré-ancrées** (Scc, Shifter, StxImage, GemdosHd, SoftFloatX80,
  MidiAcia, DmaSound, Fpu, Acsi…) : plusieurs pointaient à des centaines de lignes de leur sujet.
- Commentaire du menu borne dans `main.cpp` : « index action 0..4 » pour six actions bouclées
  modulo 6, et une liste d'actions qui s'était arrêtée à trois.

## Passe de cohérence doc ↔ code (2026-08-19)

Relecture croisée de la documentation et du code, sans changement de comportement
d'émulation. Méthode : extraction mécanique de ce que la doc AFFIRME (chemins, cibles,
options, symboles, variables d'environnement, `fichier:ligne`) puis confrontation à
l'arbre. Le palier `fast` est vert avant comme après.

- **La release livre 8 paquets, la doc en annonçait 7.** `release.yml` construit et
  attache l'APK Android depuis le 2026-08-11 (son job `publish` COMPTE 8 et échoue
  sinon), mais `README.md` et `DEV.md` étaient restés à 7 — le tableau public des paquets
  ne mentionnait même pas l'APK. Ligne ajoutée, avec sa réserve (« pas d'interface »).
- **L'arborescence `src/` de `DEV.md` datait d'avant le découpage de `main.cpp`.** Elle
  ignorait `gui/`, `util/`, `net/`, `android/`, `tests/`, et une dizaine de composants
  `io/` (Acsi, Fpu, GemdosHd, Ne2000, Scc, StxImage, MediaScan) — c'est-à-dire la carte
  qu'on donne à lire à quelqu'un qui arrive. Refaite sur les listes de sources réelles,
  `neost_net` incluse.
- **`neost-selftest` n'était listé nulle part** alors que `run_all.py --tier fast` en
  fait son PREMIER pas : la ligne de build de `CLAUDE.md` et le « pas de tests unitaires »
  de `DEV.md` le rendaient invisible.
- **Commentaires de code qui contredisaient le code.** Les cinq signalés par l'audit
  `HATARI_MAPPING` du 2026-07-08 — jamais traités depuis — sont corrigés : « préemption
  DORMANTE » (fausse dans le modèle BLOC, qui est le DÉFAUT ; dormante seulement sous
  `NEOST_SYNC_DISPATCH`), en-tête `Scheduler.hpp` « Phase 1 : 3 sources, quantum ligne »
  (une vingtaine de sources, quantum à l'événement), « le blitter est ABSENT : NeoST ne
  l'émule pas » dans `Bus.cpp` (il l'émule, la plage est dé-fautée selon
  `machineHasBlitter`), l'intro `Mfp.hpp` « strict nécessaire : Timer C » (le MFP est
  quasi 1:1 avec `mfp.c`), et le `regs_[7]=0xFF` de `YM2149.hpp` qui laissait croire
  qu'Hatari fait pareil (micro-écart désormais écrit noir sur blanc). Un commentaire faux
  coûte plus cher qu'une absence de commentaire : il fait chercher au mauvais endroit.
- **Huit options du headless étaient analysées mais absentes du `--help`** — `--mono`,
  `--shot-every`, `--shot-from`, `--keys-at`, `--joy-at`, `--joy-script`, `--mouse-at`,
  `--version` : documentées dans `DEV.md`, utilisées par l'outillage, invisibles pour qui
  lance le binaire. Ajoutées (et le commentaire de `--from-cfg`, qui listait les clés
  relues, remis d'accord avec la boucle qui les lit).
- **Renvois morts.** `disks/utils/` (c'est `disks/etalons/`), `docs/SOUND_HATARI_DIFF.md`
  cité comme existant alors qu'il a été supprimé, `NEOST_ALIGN_OFF` retiré du code,
  `DmaSound::onFrameEnd` et `kioskAreSiblings` qui n'existent pas (`fifoRefill` et
  `neost::areSiblingImages`), `gemdos/BUILD`, un lien Markdown cassé.
- **`fichier:ligne` ré-ancrés** dans `CYCLE_ACCURACY.md` et `HATARI_DIVERGENCES.md` là où
  ils tombaient sur du code sans rapport (Blitter, Bus, Cpu68k, Fdc, Mfp, YM2149,
  Machine). Ces ancres dérivent à chaque édition : `HATARI_DIVERGENCES.md` le dit
  maintenant en tête — **c'est le symbole cité qui fait foi**, pas le numéro.

## Chasse aux bugs : auto-test EtherNEC dépendant du compilateur, `--from-cfg` amnésique (2026-08-17)

Campagne de recherche de défauts. Deux angles : **ASan+UBSan** sur toute la suite
(auto-tests, étalons, **51 jeux du corpus × 900 trames**) et **fuzzing** des parseurs
d'entrée non fiable (4000 mutations de `.stx`, 120 de `.st`/`.msa`/`.dim`). Résultat côté
mémoire : **aucun défaut** — le cœur d'émulation et les parseurs durcis tiennent. Les
trois défauts trouvés sont ailleurs, tous du même genre : une règle écrite **deux fois**,
ou une expression dont le résultat dépend du compilateur.

- **Auto-test EtherNEC : verdict décidé par le compilateur.** La lecture de l'en-tête de
  paquet tenait en `rd(0x10) | (rd(0x10) << 8)` — or les opérandes de `|` ne sont **pas
  séquencés** en C++17 et chaque `rd(0x10)` fait AVANCER le Remote DMA. Les deux octets
  de longueur pouvaient donc être pris à l'envers : l'auto-test lisait `0x2400` au lieu
  de 36. Vert en Release, **ROUGE** sur la même source compilée avec sanitizers — c'est
  ainsi qu'il est sorti. Un gate dont le verdict dépend du choix du compilateur ne garde
  rien : il serait passé rouge sur le premier portage ou la première montée de toolchain.
  Une lecture par instruction.
- **`--from-cfg` perdait le lecteur B, le modem et l'EtherNEC.** Le headless a son PROPRE
  lecteur de `neost.cfg` (dette déjà notée le même jour, ci-dessous) et il ignorait
  `diskb=`, `modem=` et `ethernec=` — trois clés que le GUI écrit, les deux dernières
  juste à côté des `fujinet_*` toutes relues, elles. Rejouer une config dans le headless
  démarrait donc **sans** disquette B ni réseau, sans un mot, alors que `--diskb`,
  `--modem` et `--ethernec` existent et fonctionnent.
- **Le rognage de ligne avait divergé.** Le lecteur GUI retire `\r` **et** les blancs de
  queue (correctif CRLF de la 0.5.2) ; la recopie côté headless ne retirait que le `\r`.
  Un `machine=st ` suivi d'une espace y retombait donc en silence sur la machine par
  défaut — exactement le défaut que le rognage GUI corrige, resté vivant dans le second
  lecteur. La règle devient `appconfig::trimConfigLine`, **une** définition pour deux
  appelants, verrouillée par 8 cas dans `neost-selftest` (**84 → 92**).

Reste, inchangé : le headless garde son propre *aiguillage* de clés (il résout en plus
les chemins relatifs au dossier du cfg). Seule la règle de rognage est désormais partagée.

## Chemins hôte unifiés, logique pure testable, `main.cpp` dégrossi (2026-08-17)

Chantier d'architecture né du constat des issues #37/#38 : la discipline du projet
s'arrête à la frontière de l'émulation. Tout ce qui est *autour* — couche hôte, données
livrées, frontend — n'avait ni module, ni test, ni gate.

- **`src/util/HostPath` : UNE définition de « chemin absolu ».** Il y en avait quatre,
  toutes écrites à la main sur la règle Unix « ça commence par `/` » : `GemdosHd`
  (corrigé la veille), les deux résolveurs de `main.cpp`, et le lambda `resolve` de
  `--from-cfg` côté headless — où le défaut de #37 était **toujours vivant**, clé
  `gemdos=` comprise. Le style de chemin (`Posix` / `Windows`) est un **paramètre
  d'exécution**, pas un `#ifdef` : c'est ce qui rend la sémantique Windows exerçable
  depuis un Mac ou une CI Linux. Personne ne pouvait le faire, donc personne ne l'a fait,
  et le lecteur C: est resté mort sur tous les paquets Windows depuis la 0.5.1.
- **Nouvelle cible `neost-selftest`** (`tests/selftest_logic.cpp`, **84 cas**) pour la
  logique qui n'a besoin ni de machine ni de ROM, et que le headless ne peut donc pas
  couvrir. Câblée au palier `fast` — un test qu'aucun script n'exécute pourrit.
- **`main.cpp` : 4981 → ~4250 lignes**, en trois unités qui n'avaient rien à faire là.
  `gui/AppConfig` (structure `Config`, analyse, écriture atomique, profils) entre dans
  `neost_core` : sans dépendance GUI, il devient **testable**, d'où les nouveaux cas
  d'aller-retour `parseConfigLine` ↔ `writeConfigKeys` (une clé écrite mais jamais relue
  est un réglage muet, invisible au démarrage), de bornage des valeurs hostiles et de
  neutralisation des noms de profils. `gui/UiCommon` (pictogrammes + `IconButton`) et
  `gui/MediaPages` (pages Disquettes / Cartouche / Disque dur / Réseau) sortent côté GUI ;
  elles s'y prêtaient sans réécriture, ayant déjà la discipline « une page ne fait rien,
  elle pose des requêtes ».

Reste identifié, non fait : le headless garde **son propre parseur** de `neost.cfg`
(`--from-cfg`), deuxième lecture du même format — à faire converger sur `gui/AppConfig`.

## La CI teste enfin le PAQUET, pas seulement son binaire (2026-08-17)

Les deux seuls défauts jamais signalés sur un paquet publié (issues #37 et #38, la veille)
avaient **la même racine** : le smoke-launch de la release amorçait le binaire — `--version`,
500 trames d'EmuTOS, capture non uniforme — et s'arrêtait là. Il n'ouvrait ni la **disquette
livrée** ni le **disque dur GEMDOS**, c'est-à-dire précisément les deux données que le paquet
embarque. Un lecteur C: mort sur tout Windows et une `diskA.st` sans système de fichiers ont
donc traversé plusieurs releases sans qu'une seule ligne rouge apparaisse.

Nouveau `tools/smoke_package.sh`, appelé par les **6 jobs** qui exécutent le paquet
(`linux-bionic`, `linux-arm64`, `raspberry`, `pi400`, `macos`, `windows`) — les 15 lignes
dupliquées dans chacun disparaissent au passage. Quatre phases :

1. version annoncée = version du paquet (contrôle existant) ;
2. boot EmuTOS 500 trames + capture non uniforme (existant, via
   `tools/check_ppm_nonuniform.py`) ;
3. **disquette livrée** : structure FAT12 de la copie DU PAQUET
   (`check_disk_assets.py --image`, nouvelle option) **et** montage réel par l'émulateur
   du paquet (le FDC doit journaliser la géométrie) ;
4. **HD GEMDOS sur chemin ABSOLU au format natif de l'hôte** (`cygpath -w` sous MSYS2) :
   le montage doit aboutir en C: **et** aucun accès ne doit être refusé par le bac à sable.
   C'est exactement la forme `D:\a\…` qui échouait sous Windows.

Vérifié sur les deux régressions : avec l'ancienne `diskA.st` écrasée le smoke sort en
échec à la phase 3, avec un montage GEMDOS qui rate il sort en échec à la phase 4.


## Retours 0.5.2 : HD GEMDOS sous Windows, disquette livrée (2026-08-16)

Deux défauts signalés par Christian Zietz (EmuTOS) sur la **0.5.2 Windows** —
issues [#37](https://github.com/habib256/neost/issues/37) et
[#38](https://github.com/habib256/neost/issues/38).

- **HD GEMDOS : tout chemin Windows était traité comme RELATIF.** `makeAbsoluteName`
  (port de `File_MakeAbsoluteName`) ne connaissait que la règle Unix « absolu = commence
  par `/` ». Sous Windows un chemin absolu commence par une **lettre de lecteur**
  (`C:\Temp\atari`) ou une racine **UNC** (`\\serveur\partage`) : le dossier glissé sur
  la fenêtre était donc préfixé du répertoire courant → `C:\…\NeoST-0.5.2\C:\Temp\atari`,
  « GEMDOS folder not found » sur un dossier pourtant valide. Ajout de
  `isAbsoluteHostPath` (lettre de lecteur + UNC) et normalisation `\` → `/` des chemins
  hôte à l'entrée (`makeAbsoluteName`, et le retour de `getcwd`, lui aussi en `\`), le
  reste du fichier comparant déjà en `/` (comme `physicalCanon`). `cleanFileName` ne
  rabote plus « `C:/` » en « `C:` » (racine du lecteur ≠ dossier courant du lecteur).
  Aucun effet sur Unix/macOS (montages absolus, relatifs et `../` revérifiés).
- **`disks/diskA.st` livrée n'était plus une disquette.** Écrasée par un test d'écriture
  secteur (commit `828bc87`, juin 2026), elle partait dans **tous** les paquets avec un
  motif binaire à la place du système de fichiers : BPB absurde, aucun secteur de boot,
  inutilisable sous TOS. Regénérée par `tools/make_floppy.py` (FAT12 720 Ko, 9x2,
  `LISEZMOI.TXT` + `NEOST.TXT` + dossier `PROGS`), avec un **numéro de série** non nul
  (détection de changement de disquette par le TOS). Vérifiée de bout en bout : sur une
  copie de travail munie d'un `EMUDESK.INF` qui ouvre `A:\*.*` au boot, le bureau EmuTOS
  liste bien le contenu (« 497 bytes used in 4 items »).
  Nouveau gate `tools/check_disk_assets.py` au palier **fast** (BPB + chaînes FAT +
  égalité bit à bit avec le générateur) : l'image ne peut plus être écrasée en silence.

## Capture souris sans bouton central (2026-08-15)

Le clic molette reste la bascule principale, avec **Ctrl+Alt+G** comme raccourci de
secours dans les frontends bureau et Web pour les trackpads et souris à deux boutons.
Seul le chord **Ctrl+Alt+G** est réservé à l'hôte ; `G` seul reste transmis normalement
à l'IKBD.

## Super Hang-On : phase MFP sans dérive (2026-08-14)

Les timers MFP A/B/C/D conservent désormais leur échéance en unités de **1/256 de
cycle CPU**, comme `CYCINT_SHIFT` dans Hatari. Auparavant chaque recharge tronquait
séparément la conversion MFP→CPU (par exemple 40106 au lieu de 40106,238 cycles pour
le Timer C 200 Hz) : la phase dérivait progressivement par rapport au faisceau et aux
écritures YM, terrain commun aux rares lignes raster transitoires et aux événements
musicaux manqués de *Super Hang-On*. L'auto-test MFP couvre l'accumulation sur 25
périodes. La phase fractionnaire est sérialisée ; save-state **v11**.

Deux défauts de présentation amplifiaient les symptômes : le bureau désactivait la
**VSync**, ce qui pouvait couper une image à une ligne aléatoire (tearing hôte), et un
seul underrun audio imposait ensuite **85 ms de silence** avant de reprendre. La VSync
est réactivée avec la boucle de rattrapage à échéance absolue (elle maintient le temps
émulé même si un swap bloque), et la ré-amorce après underrun descend à environ 20 ms,
au moins la taille d'un bloc CoreAudio. Le premier amorçage conserve la latence choisie.

## Son haché et ralenti du bureau : boucle de rattrapage (avant le 2026-08-14)

*Récit de diagnostic retiré de `docs/IMPLEMENTED.md` § Audio le 2027-01-01 ; il détaille l'entrée du 2026-08-14
ci-dessus (VSync, ré-amorce à 20 ms). Depuis, `main.cpp` est devenu `gui/App.cpp` (`emuNext`).*

- **Son haché et ralenti (GUI) — RÉSOLU** par la refonte de la cadence de la boucle
  principale (`main.cpp`). Trois causes superposées, mesurées au compteur d'underruns :
  (1) le bridage FIXE à 20 ms ne suivait pas la durée émulée des trames — un écran
  60 Hz (263×508 cyc ≈ 16,66 ms, le défaut d'EmuTOS US) tournait 17 % trop lent ;
  (2) le **vsync** (`glfwSwapInterval(1)`) faisait bloquer `swapBuffers` jusqu'au
  vblank suivant → battements à ~30-37 fps sur écran 60 Hz ; (3) même corrigée, une
  itération GUI coûte ~22-25 ms réels (ImGui + GL + granularité de sommeil macOS) →
  à 1 trame émulée par itération, plafond ~40 trames/s = déficit permanent de 20 % :
  temps émulé RALENTI (tempo des musiques cadencé par les IRQ émulées) et anneau
  audio du modèle « push » affamé (son HACHÉ, bruits lecteur compris — même anneau).
  Correctif : **boucle de RATTRAPAGE** (pattern émulateur classique) — chaque
  itération GUI exécute autant de trames émulées que le temps réel l'exige (`emuNext`
  repoussé de la durée ÉMULÉE de chaque trame, géométrie 50/60/71 Hz ; garde-fou
  4 trames après une pause), l'affichage saute les trames intermédiaires. Depuis le
  2026-08-14, **VSync ON** : le sommeil vise désormais `emuNext` en absolu et ne
  s'ajoute donc plus au blocage du swap ; cela supprime le tearing horizontal sans
  ralentir le temps émulé. Sommeil plafonné à 20 ms (GUI réactif). **Mesuré : 0 underrun
  en 20 s** (contre ~6/s avant). Diagnostic pérenne : compteur d'underruns atomique +
  message stderr avec la cadence observée (`[Audio] underrun anneau … trames/s`) —
  un son haché s'auto-explique désormais dans la console. Après un underrun, la
  ré-amorce est courte (~20 ms, au moins un bloc backend) au lieu de réimposer le
  coussin complet de 85 ms qui pouvait masquer une percussion ou une note entière.

## Réseau : FujiNet + modem Hayes + EtherNEC + anneau MIDI (2026-08-12)

Première ouverture de la machine émulée sur le réseau — **quatre extensions NeoST**,
toutes **OFF par défaut**, sans équivalent Hatari (`docs/HATARI_DIVERGENCES.md` §
Extensions), **sans effet sur les étalons** (réseau jamais ouvert par `run_all.py`).
Réf. complète : [`docs/EXTENSIONS.md`](../EXTENSIONS.md). Principe : `neost_core` reste sans
socket ni thread ; une nouvelle lib **`neost_net`** (frontends) fait l'I/O (option CMake
`NEOST_WITH_NET`, forcée OFF sur WASM/Android).

- **FujiNet virtuel** sur le bus ACSI (opcode vendeur $60, devices Fuji $70 + N1:-N8:).
  Déport de protocole HTTP/TCP/JSON et **montage d'images distantes** (démarrer une
  disquette HTTP sans un octet de code ST — validé **0 px** vs montage local). Backends
  live (sockets) / rejeu (déterministe) / hors ligne. Lib 68000 + `NWGET.TOS`
  (`dev/fujinet/`). Panneau GUI **Network**, clés `neost.cfg`. Save-state **v10**.
- **Modem Hayes** RS-232 (`--modem`) → pont TCP réel pour STiK/STinG, terminaux, BBS ;
  a nécessité `Mfp::receiveByte` (injection RX cadencée, `Scheduler::SERIAL_RX`).
- **EtherNEC** : NE2000 émulée sur le port cartouche (`--ethernec`), pour les pilotes
  STinG/MiNTnet/MagiCNet historiques ; exclusive d'une cartouche montée.
- **Anneau MIDI réseau** (`--midi-net`) : MIDIMaze jouable en ligne.

Auto-tests fil déterministes ajoutés au palier `fast` : `--fuji-selftest` (11/11),
`--enec-selftest` (5/5). Tier **full vert** (pixels inchangés). Save-state v10 :
`FujiDevice` + `Ne2000` + file RX MFP sérialisés, flags d'en-tête GEMDOS/FujiNet/EtherNEC.

## 0.5.2 — la 0.5.1, mais réellement livrée (2026-08-10)

**Aucun changement fonctionnel par rapport à la 0.5.1** : mêmes 7 paquets, même cœur
d'émulation. La 0.5.1 n'a jamais reçu ses binaires — son job `wasm` échouait, donc
`publish` (qui attend les 7 paquets) restait `skipped` et le tag pointait sur une
Release vide. Cette version reprend le même contenu sur une CI verte.

Ce qui a été corrigé pour y arriver est décrit au chantier du 2026-08-10 ci-dessous :
bundle WebAssembly reconstruit (il servait encore l'ancien défaut Mega STE + TOS Atari)
et empreinte de fraîcheur rendue reproductible d'une machine à l'autre.

## 0.5.1 — Windows, et le vrai paquet Pi 400 (2026-08-10)

Deux paquets s'ajoutent aux cinq de la 0.5 ; le cœur d'émulation est inchangé.

**Windows x64.** `NeoST-<ver>-windows-x86_64.zip` : on déballe, on lance `neost.exe`,
il n'y a rien à installer. Bâti en **MinGW-w64** (MSYS2/MINGW64) et non MSVC — le code
est écrit pour GCC/Clang et Moira exige C++20, donc la chaîne se réutilise telle quelle
au lieu de porter les options et les dépendances vers vcpkg. **Tout est lié en
statique** (libgcc, libstdc++, winpthread, GLFW) : `packaging/windows/build_mingw.sh`
inspecte les imports du binaire et REFUSE le paquet s'il dépend d'une DLL non système,
parce qu'une DLL manquante est invisible en CI (MSYS2 les a dans son `PATH`) et fatale
chez l'utilisateur. Le paquet n'est **pas signé** : SmartScreen prévient au premier
lancement. Le job CI tourne sur `windows-latest` et **exécute réellement** le binaire
produit (`--version`, boot EmuTOS 500 trames, capture non uniforme).

Portage nécessaire, quatre points — aucun changement de comportement sur POSIX :
`main.cpp` résout le dossier de l'exécutable par `GetModuleFileNameW` (la variante W :
un chemin accentué ressort en mojibake avec la version ANSI, et plus rien n'est trouvé) ;
`Acsi.cpp` et `Fdc.cpp` abandonnent `<sys/stat.h>` pour `std::filesystem` (la
write-protection reste la permission d'écriture du propriétaire, ce que Windows dérive
de son attribut « lecture seule » — même sémantique qu'Hatari) ; `GemdosHd.cpp` remplace
`realpath()` par `std::filesystem::canonical` et `statvfs()` par `GetDiskFreeSpaceExW`.
⚠ La canonicalisation Windows renormalise les séparateurs en `/` : tout le fichier
compare avec `PATHSEP`, et un retour en `\` aurait fait échouer le test de préfixe du
bac à sable GEMDOS — donc rabattu chaque accès sur la racine, en silence.

**Paquet Pi 4 / Pi 400.** `NeoST-<ver>-pi400-aarch64.AppImage`, compilé
`-mcpu=cortex-a72` (~10-20 % sur Moira). Il existait déjà, mais seulement dans
`pi-borne.yml`, un workflow manuel dont les artefacts n'étaient attachés à aucune
Release. `raspberry-aarch64` reste ce qu'il a toujours été et ce qu'il doit être :
aarch64 **générique**, du Pi 3 au Pi 5. En cas de doute, c'est le générique.

La release passe donc de 5 à **7 paquets** ; le job `publish` compte 7 et échoue sinon.

## 0.5 « Newborn » — première release taguée (2026-08-10)

Premier tag du projet. « Newborn » parce que c'est la première fois que NeoST sort du
dépôt sous forme de paquets : la machine est complète et se tient debout toute seule,
mais elle vient de naître. Ce qui suit récapitule l'état livré ; le détail par
sous-système est dans les sections datées ci-dessous.

**Interface et journaux en anglais.** Toute l'UI (barre de menus, fenêtre
`Configuration` et ses onze pages, débogueur, joystick, effets CRT, mode borne, barre
d'état, infobulles, messages transitoires) et **tous les messages de journal** —
`neost-headless --help` inclus — sont désormais en anglais. Les commentaires du code et
la documentation restent en français. Les étiquettes de journal (`[FDC]`, `[headless]`,
`[Bus]`…), les noms d'options et les champs de trace sont inchangés : rien de ce qui
analyse cette sortie ne bouge. Unités normalisées `Ko/Mo` → `KB/MB`.

**Le matériel émulé.** Quatre profils — ST, Mega ST, STE, Mega STE — de 256 Ko à 4 Mo de
ST-RAM, avec le matériel optionnel présent ou absent selon le modèle (68000 8/16 MHz +
cache et socket **FPU MC68881** sur Mega STE). Cœur 68000 **Moira** cycle-exact.
Shifter + Glue (bordures, overscan, tricks de résolution, **Spectrum 512**, scroll fin
STE), MFP 68901, ACIA 6850 + IKBD, FDC WD1772 (`.st`/`.msa`/`.dim` inscriptibles, `.stx`
Pasti), DMA/ACSI, blitter, YM2149 + son DMA STE + Microwire/LMC1992, RTC.

**Ce qu'on peut en faire.** Disque dur **GEMDOS** (dossier hôte monté en C:) et image
**ACSI**, **save-states** complets (v9, empreinte de config vérifiée), **débogueur**
(breakpoints, watchpoints, symboles, pas-à-pas instruction, désassemblage, hexa,
registres), **mode borne** plein écran pilotable à la manette, **effets CRT** opt-in, et
un `neost-headless` déterministe (traces façon MAME, captures PPM, dumps RAM/audio/série)
qui sert d'outil de diagnostic et de banc de non-régression.

**Validation.** `tools/run_all.py --tier full` passe intégralement : auto-tests logique
(glue 36, spec512 15, bus 12, MFP 16, MSA 51 — 0 échec), verdicts série de la cartouche
de diagnostic, cycle-bench, provenance des références, et les étalons pixel comparés à
**0 pixel d'écart** (dont `nocooper` / `nocooper_greetings` en overscan med-res et les
diaporamas Spectrum 512, référencés sur l'**oracle Hatari**).

Deux étalons ne gardent rien, ce qui ne dit RIEN du logiciel qu'ils visent :
`union_demo` est ignoré faute de disque optionnel, et `cuddly_demos` est désactivé faute
de **référence** — il n'y a aucune image dans `tests/reference/` pour la trame 3400
(animation centrale), donc rien à comparer. **The Cuddly Demos tourne bien** en
512 Ko ST + TOS 1.02 UK (`--machine st --mem 512k roms/tos102uk.img`) : écran-titre
complet et conforme. C'est l'outillage de non-régression qui manque, pas l'émulation.

**Paquets.** Cinq artefacts à la 0.5 (sept depuis la 0.5.1), avec leurs sommes SHA-256 : AppImage Linux
x86_64 (plancher glibc 2.27), AppImage Linux aarch64, **deux** paquets Raspberry —
`raspberry-aarch64` GÉNÉRIQUE (Pi 3 → Pi 5, aucun `-mcpu`, PGO+LTO) et `pi400-aarch64`
taillé pour le Cortex-A72 du Pi 4/400 (~10-20 % sur Moira, mais il ne démarre pas sur un
cœur plus ancien) —, `.dmg` macOS Universal 2, bundle WebAssembly. Pas de paquet Windows :
les cibles sont macOS Silicon et Linux. Contenu embarqué : liste explicite tenue
par `packaging/stage_free_data.sh` (EmuTOS, `tos102uk`/`tos162uk` des profils 520 ST /
1040 STE, `diskA.st`, polices, échantillons de lecteur) — un garde-fou refuse toute
autre ROM. ⚠ `tos102uk`/`tos162uk` sont des **ROM Atari sous copyright** : leur
redistribution est un choix assumé du projet, pas une donnée libre.

## Closure : l'image rejoint l'oracle — scroll hardware STF 4 px / stab med (2026-08-12)

Suite (et fin du volet visuel) du chantier Closure : après le crash au boot
(chantier précédent), la démo tournait mais **hachée** — logo en damier à
marches, cartons texte et photo aux couleurs striées. L'enquête (dossier
[`docs/CLOSURE_CHANTIER.md`](../CLOSURE_CHANTIER.md) § Cycle 6) a exonéré une
à une toutes les données (bitmap RAM, adresses par ligne, écritures palette —
11 306/11 314 identiques à l'oracle à une constante près) grâce à deux outils
neufs : un **oracle instrumenté** (`[LADDR]` dans le Hatari du dépôt : adresse
du raster à chaque ligne, deltas invariants à l'ancrage) et le **re-rendu
modèle en boucle fermée** — un pipeline Python nourri des données d'Hatari
lui-même, qui produisait le damier là où l'image d'Hatari est lisse : preuve
que l'ingrédient manquant du modèle était aussi celui du renderer.

Cet ingrédient : **le scroll hardware 4 px du STF** (`video.c:3946-3990`, qui
cite nommément « 'Closure' demo Troed/Sync »). Le retrait de bordure gauche
par bascule hi→med→lo déplace chaque ligne de 1 à 13 px selon le cycle de la
bascule retour — le « X-DISTING » de la démo — et le matériel réalise ce
déplacement en **désalignant les plans** : l'offset d'origine en octets fait
charger les bitplanes dans les mauvais registres. Port dans `renderGlueFrame` :
table par ligne (offset source, shift effectif) relative au repère calibré —
13→(+4,+5), 9→(+2,+1), 5→(0,−3), 1→(−2,−7), stab 0→(−2,−8) — l'offset
s'applique en octets à la source (la permutation de plans émerge du décodage,
comme le chemin med l'avait établi).

Deuxième pièce : **kSnapLead** — 8 octets de garde en tête des captures
par-ligne (`lineSnap_`), pour que les offsets sources négatifs restent dans le
slot. Le premier essai (repli RAM) tuait le logo d'intro SYNC : cet écran
single-buffer dessine et efface son logo en course avec le faisceau, la RAM de
fin de trame est déjà vide — précisément l'artefact que la capture au faisceau
prévient.

Résultat : logo d'intro net, grand logo lisse (les 5 discontinuités restantes
sont mesurées à l'identique sur l'oracle : bords de lettres, résidu NUL),
cartons texte et photo impeccables — **parité visuelle**. Leçons de méthode au
dossier, dont une majeure : **Hatari est non-déterministe run-à-run sur cette
démo** (ancrage de boot) — les canaux d'animation ne se comparent JAMAIS par
VBL absolu, seulement par invariants (deltas par ligne, séries de motifs,
cohérence interne). Diag `NEOST_WATCH=hex` ajouté (watch d'écriture bus daté,
coût nul désarmé). Validation : `--tier full` 39/39 vert, menu Cuddly,
Enchanted Land, Super Hang-On et Lethal Xcess pixel-identiques. ⚠ Closure se
joue en ST + tos102uk + 1 Mo (512 Ko : refus fidèle ; chemin STE non porté —
FIXME assumé chez Hatari aussi).

## Closure (Sync) boote : datation des écritures freq/res par parité d'accès (2026-08-12)

La démo **Closure** de Sync (`disks/etalons/closure.msa`, ST 1 Mo + TOS 1.02 UK)
crashait au boot (opcode illégal `$19C0` auto-généré) là où Hatari l'exécute. Un
travail d'oracle en cinq cycles (dossier complet :
[`docs/CLOSURE_CHANTIER.md`](../CLOSURE_CHANTIER.md)) a remonté la chaîne causale
au cycle près : la démo classe le *wakestate* de la machine en mesurant le compteur
vidéo à travers des bascules 60/50 Hz beam-racées, et NeoST datait l'écriture du
retour 50 Hz de la ligne 64 à 56 (> `Line_Set_Pal` 55, Freq_match refusé) là où
Hatari mesure 54 — ligne restée à 508 cycles, grille −4, right-off de la ligne 65
manqué, 44 octets perdus, delta `$A2` au lieu de `$CE`, verdict 0, file d'épreuves
corrompue, crash.

**Le correctif** (`Shifter::recordSyncWrite`) : la datation `fcRaw + 2` constante
devient une datation par **parité de la position de l'accès dans l'instruction** —
`+2` quand `cyclesIntoInstr() ≡ 2 (mod 4)` (la classe historique `move Dn,(An)`/abs,
tout le parc calibré inchangé), `+0` quand `≡ 0` (la classe `move An,(An)` du
classificateur de Closure, que Moira place 2 cycles après WinUAE). C'est la
transposition de la loi Hatari CE (`Cycles_GetInternalCycleOnWriteAccess` :
position de l'accès + 4). ⚠ Un premier essai « début d'instruction + 4 » uniforme
cassait nocooper de 19 361 px (les `move` vers abs.w exigent start+8) — la parité
réconcilie tout. `NEOST_SYNC_MODE=0` restaure l'ancienne datation pour l'A/B.
Validation : `--tier full` 39/39 vert (nocooper oracle et les 3 diapos spec512
compris), menu Cuddly trame 3400 pixel-identique, A/B pixel-identique sur
Enchanted Land, Super Hang-On et Lethal Xcess (2600 trames chacun).

S'ajoutent, issus de la même enquête (fidélité Hatari, étalons verts à chaque pas) :

- **Timer B positionné par ligne réelle** (`Machine::onTimerB`,
  `Shifter::timerBPosForLine`/`timerBFrameCycleForLine`) : la position du tir suit
  le DE réel de la ligne (Glue live, `(DE_start|DE_end) + 24` comme
  `Video_TimerB_GetPosFromDE`) au lieu d'une position fixe ; re-check du callback
  sur l'ÉCHÉANCE planifiée (`tbScheduledAt_`, robuste au service quantifié par
  STOP). Mesuré : 580/763 tirs à la cible Glue sur le balayage per-line de Closure.
- **MFP fidèle au reset** (`Mfp.cpp`) : GPIP initialisé à `0x00` (Hatari
  `mfp.c:523`) et bits 6 (RI) / 3 (GPU idle) au repos BAS dans `gpipInput()` —
  la table d'identité machine de Closure (`$2E22F`) converge à l'octet près.
- **Diags d'enquête** (zéro coût hors env) : `NEOST_COL_DIAG` (datation des
  écritures palette, appariable au `--trace video_color` d'Hatari),
  `NEOST_NO_SNAP` (neutralise la capture par-ligne), `[GLUP]`/`[VC]`/`[render]`
  enrichis, `NEOST_WRITE_DIAG`/`NEOST_TB_TRACE`.

Reste ouvert (consigné au dossier § Cycle 5) : le logo animé de l'effet 2 est
haché chez NeoST (interférence bitmap×palette : le remplisseur de listes de
couleurs de la démo publie sa vague plus tard dans la trame que chez Hatari —
chantier d'ordonnancement CPU intra-trame, suspects Timer B fallback / latences
IRQ / e-clock, toutes les mesures archivées).

## CI verte : bundle web reconstruit, et une empreinte qui ne dépend plus de la machine (2026-08-10)

Le job `wasm` de `release.yml` bloquait la 0.5.1 : sa garde de fraîcheur refusait le
dossier `wasm/` commité, et le job `publish` (qui attend les 7 paquets) restait donc
`skipped` — **aucune Release n'était attachée au tag**.

**La garde avait raison.** Le commit « démo par défaut en ST 1 Mo / EmuTOS » avait changé
`src/web/main_web.cpp` sans reconstruire le bundle : `wasm/index.wasm` contenait encore
l'ancien défaut Mega STE + TOS Atari. Le bundle est reconstruit
(`-DNEOST_WEB_FREE_ONLY=ON`, 9,0 Mo au total) et vérifié dans un Chromium headless — la
démo boote bien sur `Atari ST · 1 MB` / `etos192us.img`, disquette A montée, sans erreur
de page.

**Mais l'empreinte, elle, avait tort aussi.** Elle ne retombait sur la même valeur qu'à
machine identique, ce qui aurait fait rougir la CI *sans* qu'aucune source bouge :
`find | sort` classe selon la **locale** (le poste macOS en `en_US.UTF-8`, le runner en
`C`, et un `/` ou un `_` suffit à départager deux chemins dans l'ordre inverse), `find`
compte les fichiers **non suivis** traînant dans `src/`, et `sha256sum` n'existe pas sur
un macOS sans coreutils. `tools/wasm_stamp.sh` liste désormais par `git ls-files` (tri
par octets, fichiers suivis seulement), recompose lui-même chaque ligne
« empreinte + chemin » et accepte `sha256sum`, `shasum` ou `openssl` — vérifié
identique entre les trois.

**Et l'artefact part avant la garde** (`if: always()`) : quand elle se déclenche, le zip
que le job vient de construire EST le bundle à recommiter, donc on le récupère depuis la
CI sans installer emsdk. Marche à suivre dans `DEV.md` § *Builds spécialisés*, qui
pointait encore le `deploy-web.yml` supprimé.

## CI : 8ᵉ paquet — l'APK Android entre dans release.yml (2026-08-11)

Nouveau job `android` dans `release.yml`, sur le modèle des sept autres : chaque
push/PR vérifie que l'APK se construit, un tag l'attache à la Release
(`NeoST-<ver>-android-arm64-debug.apk` — signé clé de DEBUG, installable tel quel ;
le projet n'a pas de clé de store et n'en aura pas dans le dépôt). Le job `publish`
compte désormais **8** paquets et ramasse aussi les `.apk`.

Le job rejoue exactement la recette locale : JDK 17 **complet** via setup-java (un
JRE n'a pas `jlink`, dont AGP a besoin — piège documenté), composants SDK épinglés
aux versions du README (NDK 27, CMake 3.22, API 34) sur le SDK préinstallé du
runner, `fetch_sdl.sh`, `build_apk.sh debug` (garde-fous bibliothèques/assets
intégrés), puis vérification STATIQUE du manifeste (`aapt dump badging` : paquet,
activité lançable, arm64-v8a) — pas d'appareil ni de KVM sur les runners ; le cœur
arm64 est validé par ailleurs (bit-exact sous qemu, cf. packaging/android/README.md).

Avant de pousser, le chemin CI a été **répété dans un clone frais** du dépôt
(checkout vierge → sous-module imgui → fetch_sdl → build_apk) : c'est ce test qui
prouve que le dépôt commité contient tout — le poste de dev, lui, avait déjà tout
sous la main.

Au passage, le job `wasm` du push précédent était tombé au rouge sur sa garde de
fraîcheur — à raison : `SOURCE_STAMP` avait été écrit AVANT le `git add` complet,
et l'empreinte (assise sur `git ls-files src/**`) a changé quand les nouveaux
fichiers Android sont entrés dans l'index. Le bundle, lui, était bon : reconstruit
pour vérifier, il ressort **identique au bit près** au commité (même md5) — emcc
est reproductible à version fixe sur la même machine. Empreinte réécrite ; leçon :
`--write` toujours APRÈS le stage complet.

## Plein écran WASM : zoom adaptatif (2026-08-11)

Le plein écran de la démo web montrait le CADRE COMPLET, bordures comprises — l'image
utile flottait, petite, au milieu des bandes. Il applique désormais le **zoom
adaptatif** du mode borne : cadré sur la ZONE ACTIVE (rectangle matériel, jamais au
pixel → zéro saccade), et **buffer entier dès qu'une démo ouvre les bordures**
(hystérésis ~0,6 s). En fenêtré, rien ne change : le « moniteur » de la page montre
les bordures, c'est son charme.

- **Calcul partagé, pas recopié** : `stContentRegion` (latches d'hystérésis compris)
  quitte `main.cpp` pour `core/Framing.cpp` — bureau, kiosk et WASM appellent la même
  fonction. C'était la prochaine copie divergente en puissance, après `AudioMix` (son)
  et `MediaScan` (ludothèque) cette même semaine.
- Le shell signale `fullscreenchange` au cœur (`neost_set_fullscreen`) — l'écouteur
  couvre aussi la sortie par Échap, que le bouton ne voit pas.
- **Piège mesuré, pas supposé** : en plein écran, le port GLFW d'Emscripten
  redimensionne LUI-MÊME le canvas à la taille de l'écran (640×400 demandés, 800×600
  imposés) — compter sur la taille intrinsèque du canvas pour le ratio aurait ÉTIRÉ
  l'image. Le letterbox est donc fait au viewport GL (recette de `drawStKiosk` et du
  frontend Android), et le canvas est rendu à Emscripten pendant le plein écran ;
  `syncCanvasSize` compare à la taille RÉELLE du canvas pour reposer le ratio fenêtré
  à la sortie.

Vérifié dans Chrome headless (Puppeteer, clic de confiance sur le vrai bouton) :
l'image plein écran mesure un ratio de **1,605** (zone active = 1,600 attendu ; le
cadre complet ferait 1,507, l'étirement écran 1,333), et la sortie de plein écran
restaure le canvas 832×552. Le repli overscan n'a pas été rejoué en navigateur : sa
logique est le code du bureau, déplacé tel quel.

## Paquet Android : premier APK qui tourne (2026-08-11)

Quatrième plateforme. `packaging/android/build_apk.sh` produit un **APK arm64-v8a**
(Android 5.0+) : la machine démarre sur EmuTOS, l'image et le son sont là, la souris se
pilote au doigt et une manette physique tient le port joystick 1.

**Le portage n'est pas celui du GUI, c'est celui du WEB** — et ce n'est pas un choix
esthétique : `src/main.cpp` rend en OpenGL mode immédiat (`glBegin`/`GL_QUADS`) et
pilote son interface avec `imgui_impl_opengl2`, deux choses qui n'existent pas sur
Android. Le frontend web, lui, rendait déjà en **GLES 2** et produisait son son au
modèle « push ». `src/android/main_android.cpp` en est la transposition : même shader,
même chaîne audio partagée (`core/AudioMix.cpp`, extraite la veille), même cadence sur
le **temps émulé** — un tour de boucle exécute 0, 1 ou 2 trames selon ce que le temps
réel réclame, jamais « une trame par image écran ».

Le cœur est repris **tel quel** : aucune ligne de `neost_core` n'a bougé. C'est le
dividende du découplage « le cœur ne dépend pas du GUI ».

- **SDL2** fournit ce que GLFW ne sait pas faire ici (fenêtre, contexte GLES, cycle de
  vie, tactile, manettes, audio). Vendorisé **non commité** dans `extern/SDL2` comme
  Hatari — `packaging/android/fetch_sdl.sh` le récupère.
- **Branche `if(ANDROID)` du CMakeLists racine**, sur le modèle exact de `if(EMSCRIPTEN)` :
  on ne construit que le cœur et le frontend de la plateforme. Gradle appelle ce
  CMakeLists — pas de définition dupliquée de `neost_core`.
- **Données embarquées : EmuTOS + `diskA.st` seulement** (~1 Mo), avec un garde-fou qui
  refuse tout autre fichier. Aucun TOS Atari, aucun jeu : le Play Store est plus strict
  que nos paquets de bureau. Déballage dans le stockage interne au 1er lancement.
- **Entrées v1** : glissé = souris relative (le bureau GEM se pilote ainsi), appui bref
  = clic gauche, deux doigts = clic droit, manette SDL → port 1.

**Validation sans appareil.** Ni `/dev/kvm` ni téléphone ici, donc l'APK est vérifié
statiquement (bibliothèques natives, assets, manifeste, classes SDL dans le dex,
`SDL_main` exporté) — et le **cœur** est validé sur l'architecture cible autrement :
compilé pour ARM64 Linux et lancé sous `qemu-aarch64`, il rend une image et un son
**identiques au bit près** au x86-64 (`cmp` sur PPM et WAV). Perf : 1000 trames ST en
7,1 s sous QEMU, qui coûte lui-même un facteur 5 à 10.

Trois pièges consignés dans `packaging/android/README.md` : `jlink` absent des JRE
headless (le plugin Android en a besoin, et le message ne le dit pas), Gradle 8.1 du
gabarit SDL2 qui refuse le JDK 21 (d'où Gradle 8.9 + AGP 8.5.2), et
`-DNEOST_ANDROID_APP=OFF` pour bâtir le cœur seul sans SDL.

**Interface : le menu borne, décalqué (même jour).** Plutôt qu'inventer une interface
mobile, on reprend la grammaire du **menu borne** — elle a été pensée pour être lue à
distance et pilotée sans clavier, ce qui est exactement la contrainte d'un téléphone :
voile sombre et machine EN PAUSE, ludothèque en rangées énormes avec le disque inséré
en vert et les **suites** du jeu en cours teintées et remontées en tête, **insérer ne
redémarre pas** (seul `RESTART` relance), et une page **clavier** ancrée en bas où la
machine continue de TOURNER — c'est ce qui permet de répondre à un « PRESS SPACE ».

Le tri de la ludothèque n'est pas recopié : `kioskScanDisks` est extrait en
**`io/MediaScan`**, partagé par la borne et Android (scan borné, détection des suites
par préfixe/suffixe communs, ordre de proximité). Vérifié : monté sur un *Blood Money*,
l'autre version du même jeu ressort en 2ᵉ position.

Deux écarts assumés avec la borne, dictés par le support : les rangées sont **tapables**
(pas seulement navigables au curseur), et les actions passent sur une **rangée
horizontale** — empilées comme sur un téléviseur, elles ne laissaient que deux jeux
visibles sur un écran de téléphone en paysage.

**`neost-menu-preview`** : le menu ne dépendant que d'ImGui et de `io/MediaScan`, une
cible de bureau (`EXCLUDE_FROM_ALL`) le dessine dans une fenêtre au format d'un
téléphone. C'est elle qui a rattrapé l'erreur du premier jet — des tailles en pixels
multipliées par l'échelle alors que la police l'était déjà : rangées deux fois trop
hautes, deux jeux visibles, actions hors cadre. Sans appareil sous la main, dessiner
une interface à l'aveugle n'est pas une option.

**Chasse aux bugs (même jour), 8 corrections** — presque toutes trouvées en comparant
mon code à ce que la borne fait DÉJÀ, la recette exacte étant à trois écrans de la
table de touches que j'avais recopiée :

- **injection touche/clic** : la borne MAINTIENT 4 trames puis relâche, et refuse
  toute nouvelle injection pendant le maintien. Mon premier jet faisait le clic
  down+up dans la même trame (ratable par un jeu qui scrute chaque VBL) et laissait
  un 2ᵉ tap rapide écraser le relâchement en attente — touche « collée » côté ST,
  le bug même que le commentaire kiosk décrit ;
- **clic fantôme** : taper le bouton MENU envoyait aussi un clic gauche au ST
  (gate `WantCaptureMouse`), et un FINGERUP avalé par l'interface désynchronisait
  le compteur de doigts (le tap suivant passait pour un clic droit à deux doigts) ;
- **boucle libre** : depuis que le menu est redessiné à chaque itération, swap
  immédiat + `Delay(1)` ≈ 50 rendus par trame émulée — vsync ON (repli si refusé),
  la cadence d'émulation restant sur le temps émulé ;
- **data race** : `g_primed` (thread audio) était écrit par le thread principal au
  retour de veille — retiré, l'anneau se gère seul ; underruns passés en atomique
  et JOURNALISÉS (~1 msg/5 s, comme le natif) ;
- **contexte EGL perdu en veille** : texture/programme/VBO recréés au retour au
  premier plan (écran noir muet sinon, sur les appareils qui ne préservent pas le
  contexte) ; troncation UTF-8 du pied de page calée sur un bord de point de code.

**Ce n'est pas fini** : pas de stick virtuel, pas d'import de disquettes (SAF), pas de
sélecteur de ROM ni de réglages, pas de sauvegarde d'état, pas d'effets CRT — et rien
n'a tourné sur un appareil réel.

## Son de la démo WASM : les samples redeviennent audibles (2026-08-11)

Symptôme rapporté : dans le navigateur, « les samples ne s'entendent presque pas ».
La mélodie passait, la batterie non.

**Cause.** La chaîne de mixage vivait en TROIS copies : `Audio::produceFrame` (GUI),
le dump `--sound-dump` du headless — dont le commentaire disait déjà « même chaîne
que » — et le frontend web. Cette troisième copie était restée sur l'ANCIENNE API :
la page TIRAIT des échantillons quand son `ScriptProcessorNode` réclamait un bloc
(~43 ms) et le cœur synthétisait alors en lisant les registres du YM **en direct**.

Or tout ce qui fait un sample sur ST module le son SOUS la trame : un digidrum écrit
le registre de volume à plusieurs kHz, le sync-buzzer réarme l'enveloppe en rafale,
les bruitages DMA durent quelques millisecondes. Échantillonner ça une fois par bloc,
c'est n'en garder qu'un point sur mille : la modulation disparaît, et il ne reste que
ce qui varie lentement — la mélodie. Le son n'était pas « trop faible », il était
**aplati**.

**Correctif.** La chaîne devient une unité du cœur, `core/AudioMix.cpp`, appelée par
les trois frontends : YM horodaté (`synthesizeFrame`), DMA STE horodaté (`mixStereo`),
HPF, gains et tonalité LMC1992, dans cet ordre — celui qui a été calé contre les WAV
oracles. Le web produit désormais le son **par trame émulée**, juste après `runFrame`,
comme le natif ; la page ne fait plus que mettre en file et sortir.

Détails qui comptent :

- **`setCycleClock` armé côté web** (PSG et son DMA). C'est la ligne sans laquelle
  rien ne marche : `synthesizeFrame` rend le jeu de registres « audio », que SEULS les
  événements horodatés mettent à jour — sans horloge, la machine est muette. Vérifié
  en le manquant : la sortie tombait à zéro absolu.
- **Sortie stéréo** (elle était mono) : le DMA STE est stéréo et le LMC1992 panoramique.
- **AudioWorklet** quand le navigateur le sait, repli automatique sur
  `ScriptProcessorNode` (déprécié) sinon. Le mixage vit alors sur le thread audio : un
  à-coup du thread principal — qui porte l'émulation ET le rendu — ne coupe plus le son.
- **File d'attente avec coussin de 90 ms**, amorçage, et **asservissement de débit** :
  la page renvoie sa profondeur de file, le cœur ajuste de ±8 échantillons par trame
  (≤ 0,8 % de hauteur, inaudible) pour absorber la dérive entre l'horloge de
  l'AudioContext et celle de la machine. Garde-fou des deux côtés : une sortie qui ne
  consomme pas (contexte suspendu avant le geste utilisateur) ne fait plus enfler la
  file de ~380 Ko/s.
- **Curseur de volume** dans la page, appliqué par le cœur en rampe anti-clic.

**Nouvel étalon : `tools/make_digidrum_test.py`.** Une disquette bootable qui joue un
digidrum — mixeur YM à $3F (ni tonalité ni bruit, seul le DAC de volume sort) et Timer A
à 7 979 Hz écrivant une table de 8 points → carré de ~997 Hz. C'est le test qui
DISCRIMINE : une synthèse « en direct » ne peut pas le rendre. Le disque `make_dmasnd_test`,
lui, joue un flux continu et sortait au même niveau AVANT comme APRÈS — il mesure le
niveau, pas la fidélité temporelle.

Mesures (Chrome headless, analyse spectrale de la sortie réelle du navigateur) :

| digidrum ~997 Hz | avant | après | référence native |
|---|---|---|---|
| raie dominante | 211 Hz (fantôme) | **1008 Hz** (1 case de FFT) | 996 Hz |
| saillance | ×6 | **×28** | ×104 |
| niveau | −19,8 dBFS | **−13,7 dBFS** (volume 80 %) | −12,7 dBFS |

Non-régression du natif prouvée au bit près : `--sound-dump` avant/après l'extraction
donne des WAV **identiques** (`cmp`), sur le test DMA STE et sur une démo ST.

## Profils de réglages nommés (2026-08-10)

`neost.cfg` **était** déjà écrit tout seul à chaque changement — mais il n'y a qu'UNE
configuration courante, et l'émulateur sert des attelages incompatibles : une démo
Spectrum 512 veut 512 Ko + TOS européen (50 Hz), un crack veut 1 Mo, une image `.stx`
veut son lecteur B. Refaire la manœuvre à chaque fois, c'est exactement ce que la barre
d'état du 2026-08-07 a montré comme source n°1 de faux rapports de bug.

**Page `Profiles`** (fenêtre Configuration, ou `Machine → Settings profiles…`) :
on nomme la configuration EN VIGUEUR, on la retrouve d'un clic. Un fichier
`profiles/<nom>.cfg` par profil, à côté de `neost.cfg` et **au même format** —
lisible, éditable, copiable d'une machine à l'autre. `Load` / `Overwrite` / `Delete`
(en deux temps : le bouton devient `Delete?` + `Cancel`).

Un profil enregistre les réglages, pas l'état de la machine : modèle, RAM, FPU, ROM,
supports montés (A, B, cartouche, GEMDOS, ACSI), moniteur, CRT, son, entrées. Il laisse
volontairement dehors l'**horloge** (`rtc=`, état machine), les **dossiers ROM de la
borne** (`kiosk_romdir=`, propre à l'installation) et la **disposition de l'interface**
(`dock=`, `showXxx=`, `uiVersion=` — cousins d'`imgui.ini`) : rappeler un profil ne doit
pas déplacer les fenêtres de l'utilisateur.

Trois points de mise en œuvre, tous conséquences de choix déjà faits dans le fichier :

- **Un seul format, deux lecteurs.** `parseConfigLine` / `writeConfigKeys` /
  `writeConfigAtomic` sont extraits de `loadConfig`/`saveConfig`. Charger un profil, c'est
  partir de la config courante et lui appliquer les lignes du fichier : ce qu'un profil
  **ne dit pas** ne change pas, sans liste de recopie champ par champ à tenir à jour.
  L'écriture atomique (tmp + rename, échec = ancien fichier intact) profite aux profils.
- **Application par les requêtes existantes.** Charger pose `reqRebuild` (`applyConfig`
  refait déjà modèle/RAM/FPU/ROM/cartouche/HD/moniteur/FDC en une reconstruction) et,
  pour les lecteurs — qu'`applyConfig` conserve délibérément —, les requêtes normales de
  montage, qui valident l'image avant d'écrire quoi que ce soit.
- **Nom de fichier assaini.** Le champ est libre : séparateurs de chemin, caractères de
  contrôle et réservés Windows sont retirés, points et espaces de bord rognés, nom vide
  refusé (`../../evil` → `evil.cfg`, dans `profiles/`). Les accents, eux, passent.

**En borne, rien ne s'écrit** : les profils restent consultables et chargeables, mais
`Save`/`Overwrite`/`Delete` sont grisés et doublés d'une garde côté boucle — l'invariant
« la borne repart identique » vaut aussi pour ce dossier.

**Au passage : le son du lecteur était un réglage sans mémoire.** La case « Floppy drive
sound » se cochait, se décochait… et repartait à ON au lancement suivant : `drivesound=`
n'existait pas. Clé ajoutée. Le câblage (brancher `DriveSound` sur l'`Audio`, armer le
sink `FdcSound`) suit désormais la **disponibilité** des échantillons et non le réglage,
sinon démarrer son coupé rendait la case sans effet pour toute la session ; et la case est
grisée si `roms/drivesound/` manque, au lieu de mentir.

La rangée de préréglages matériels en haut de la fenêtre s'appelle maintenant `Presets:`
(520 ST / 1040 STE / Mega STE) — elle ne garnit que les champs « en attente », là où un
profil est une configuration complète de l'utilisateur.

## Interface : une fenêtre « Configuration » unique + barre d'état (2026-08-07)

Réorganisation de la GUI. Le diagnostic tenait en trois points : **trois idiomes pour la
même action** (une cartouche se montait par le menu *et* par une fenêtre, un disque dur en
tapant un chemin *ou* par une fenêtre, une disquette par une fenêtre seulement), un menu
`Machine` **fourre-tout** (actions + configuration matérielle + réglage d'émulation +
Quitter), et surtout **aucun affichage de l'état courant** — or les deux « bugs » signalés
ce jour-là (démo déchirée, jeu qui plante) étaient des faits de configuration invisibles :
ROM `us` en 60 Hz NTSC, et 512 Ko là où le crack veut 1 Mo.

**Fenêtre `Configuration`** (⚙ dans la barre d'outils, `Machine → Configuration…`),
ancrable et non modale : colonne de navigation à gauche (Machine · Mémoire · ROM/TOS ·
Disquettes · Disques durs · Cartouche · Écran · Son · Entrées · Émulation · Borne), page à
droite, rangée de profils en haut (520 ST / 1040 STE / Mega STE). Elle **absorbe** six
sous-menus et les **trois fenêtres-bibliothèques** (Disk/Cart/Hard Disks, supprimées) : il
n'y a désormais qu'**une** façon de monter un support. Elle ne fait rien elle-même — tout
sort en requêtes consommées en fin de trame, la discipline des anciennes bibliothèques.
La page ROM affiche **50 Hz PAL / 60 Hz NTSC** (en orange) à côté de chaque image, d'après
le suffixe pays.

**« Appliquer et redémarrer »** : modèle, RAM, FPU et ROM ne relancent plus la machine à
chaque clic. Ils sont mis **en attente**, le pied de page les compte (« 3 réglages
matériels en attente ») et un seul bouton reconstruit une fois — avec le rattrapage TOS
≥ 2.06 du Mega STE (`pickTosForMachine`) au passage. Les **montages** restent immédiats :
monter est une action, pas un réglage.

**Barre d'état permanente** : `Mega STE | 4 Mo | tos206fr | 50 Hz PAL | A: … | B: … |
C: gemdos/ | 50,1 fps`. Chaque segment est cliquable et ouvre SA page. C'est le remède
direct aux faux rapports de bug ci-dessus.

**Lecteur B en GUI.** Le cœur le gérait depuis toujours (`Fdc::loadImage(path,1)`,
`--diskb` du headless) ; seule l'interface l'ignorait — alors que Lethal Xcess ne DÉMARRE
qu'avec son disque 2 monté. Chaque ligne de la ludothèque a maintenant deux boutons
`[A] [B]` ; mémorisé (`diskb=`).

**Glisser-déposer** sur la fenêtre : un DOSSIER se monte en C: (GEMDOS), une image
`.st/.msa/.dim/.stx` va dans le lecteur A, une image de disque dur en ACSI, un TOS devient
la ROM. `.img` étant ambigu (roms/, carts/ et hd/ en sont tous pleins), l'arbitrage se fait
sur la **taille et l'en-tête** (BRA.S `$602E` + ≤ 512 Ko = TOS ; ≤ 128 Ko = cartouche ;
au-delà = disque dur), pas sur l'extension. Ignoré en borne (config figée).

**Barre de menus ramenée à quatre entrées** — Machine (actions + états + borne + Quitter),
Affichage (moniteur, zoom, CRT, ancrage), Fenêtres (**inspection seulement** : hex, CPU,
joystick, débogueur), Aide (**liste des raccourcis**, jusqu'ici nulle part). La barre
d'outils ne porte plus que des verbes (⚙ ⟳ ⏻ ◐ + volume) : ses bascules de fenêtres
faisaient doublon avec le menu.

**Dossier `hd/`** (+ `hd/README.md`, contenu gitignoré) : un **dossier** dedans = un lecteur
GEMDOS, un **fichier** image = un disque ACSI. Le scan des images n'est pas récursif, sinon
les `.img` rangés dans un lecteur GEMDOS seraient proposés comme disques durs.

Migration : `neost.cfg` gagne `diskb=`, `showCfg=`, `uiVersion=` (les `showDisk=/showCart=/
showHd=` d'avant sont ignorés) ; `uiVersion` resème **une fois** la disposition ancrée,
sans quoi un `imgui.ini` existant garderait des nœuds pour des fenêtres disparues et
laisserait la fenêtre Configuration flotter au-dessus de l'écran ST.

Validé en GUI (captures à l'appui) : montage GEMDOS → barre d'état `C: gemdos/` ; profil
Mega STE → « 3 réglages en attente » → Appliquer → `[Bus] TOS chargé : tos206fr` et barre
d'état `Mega STE | 4 Mo | tos206fr` ; lecteur B → `B: diskA.st` ; page ROM avec ses badges
50/60 Hz ; **mode borne intact** (`--kiosk` : plein écran, aucun chrome). ⚠ Non faits, et
c'est ce que la colonne de gauche est faite pour accueillir : pause/avance rapide,
capture d'écran, protection en écriture, imprimante/RS-232, plein écran hors borne.

## Effets CRT : version GLSL choisie à l'exécution (débloque le Raspberry Pi) (2026-08-07)

Sur la borne Pi, activer les effets CRT échouait avec « **shader indisponible : GLSL 1.50
is not supported. Supported versions are: 1.10, 1.20, 1.30, 1.40, 1.00 ES, 3.00 ES** » : le
préambule `#version 150` était **codé en dur** dans `OpenGLShader.cpp` alors que le V3D des
Raspberry Pi (Mesa) plafonne à **GLSL 1.40**. Le corps des shaders CRT, lui, n'utilise que
des constructions **GLSL 1.30** (`in`/`out`, `texture()`, `fwidth()`) — il n'y avait rien à
réécrire, seulement à cesser d'exiger 1.50.

Le dialecte est maintenant déduit de `GL_SHADING_LANGUAGE_VERSION` puis essayé **en cascade
150 → 140 → 130** (`#version 300 es` si le contexte est GLES natif — Pi en KMS/Wayland,
Emscripten). La cascade est un filet et pas une coquetterie : un pilote peut annoncer une
version et la refuser dans *ce* contexte, seule la compilation réelle tranche. Les échecs
des tentatives intermédiaires sont silencieux et `errorOut` est vidé en cas de succès —
sinon le panneau afficherait « shader indisponible » alors que la pile est prête.

Diagnostic : une ligne au démarrage dit ce qui a été retenu **et** ce que le pilote annonce
— `[CRT] GLSL 140 (pilote : 1.40)`.

Validé bout en bout sous Mesa llvmpipe avec la version forcée (`MESA_GL_VERSION_OVERRIDE` /
`MESA_GLSL_VERSION_OVERRIDE` — ⚠ le pilote propriétaire NVIDIA les ignore, il faut
`LIBGL_ALWAYS_SOFTWARE=1 __GLX_VENDOR_LIBRARY_NAME=mesa`) : pilote 4.60 → 150, **1.40 → 140
(cas Pi)**, 1.30 → 130, chaque fois « pile d'effets CRT prête » et, capture de fenêtre à
l'appui en 1.30, l'image bien rendue à travers la pile. ⚠ **Pas encore rejoué sur le Pi
lui-même** ; la ligne `[CRT] GLSL …` le confirmera. Une pile limitée à GLSL 1.20/ES 1.00
échouerait encore (il faudrait repasser en `attribute`/`varying`/`texture2D`/
`gl_FragColor`) — ce n'est pas le cas du Pi 4. Le reste de la pile (FBO `GL_RGBA8`, VAO)
passe sans retouche sur V3D.

## IACK MFP +4 cyc (raster Super Hang-On verrouillé à l'oracle) + chaîne son STE fidèle (2026-08-06/07)

**IACK MFP vectorisé : 12 → 16 cycles** (`Cpu68k.cpp`, `g_iackMfp`). Mesuré à l'oracle
Hatari **instrumenté** sur Super Hang-On EN JEU (banc souris déterministe + `--trace
video_color` + diag `[HEXC]` étendu à la position vidéo) : la chaîne fixe « exception
Timer B → handler → `stop #$2100` → HBL pendante prise au stop » fait 144 cycles chez
Hatari, 140 chez NeoST — le `CPU_IACK_CYCLES_MFP_CE=12` d'Hatari (« not measured ») ne
compte pas le cycle bus d'IACK lui-même. Après correction, l'histogramme des écritures
palette du raster in-game est **verrouillé à ±1 point** sur ~2 500 trames (1re écriture
de paire {104..128}, réveil STOP 40/40/20 inchangé et déjà exact). C'était la cause des
« lignes transitoires » de SHO — aucun des candidats de la 5ᵉ passe. Nouveaux outils :
`NEOST_PAL_TRACE_ALL` (trace palette cumulative par trame), `NEOST_RAISE_DIAG`/
`NEOST_RAISE_WINDOW` (fenêtre de différé ipl_fetch, opt-in — mesuré : les frontières de
prise d'IRQ d'Hatari CE correspondent au commit SANS différé), événements fifo
`leftdown`/`leftup` ajoutés à l'oracle. Étalon `nocooper` recalé d'une trame (méthode de
sa note, 0 px bit-identique). Détail complet → `docs/HATARI_DIVERGENCES.md` § 10ᵉ passe.

**Son STE — chaîne de sortie alignée sur Hatari** : signe DMA **×−1** (le LMC1992 inverse
le canal DMA — phase relative YM↔DMA) ; **HPF sous-sonique déplacé sur le MIX YM+DMA** en
STE (le YM entre brut dans le mix, comme sound.c/dmaSnd.c — DC du DMA filtré), GUI +
`--sound-dump` + WASM ; correcteur LMC1992 en **plateaux 1er ordre Savinkoff**
(118.2763/8438.756 Hz, port exact — remplace le RBJ 2e ordre 200/8000) ; horloge YM
**250 663 Hz** réels (MCLK/128 — l'ancien 250 000 jouait ~4,6 cents bas). Validation :
selftests + tier full verts, étalon `make_dmasnd_test` (fetch au faisceau) inchangé.

**Événements échus dispatchés au point d'IACK** (`NEOST_IACK_SYNC`, défaut ON) — port du
`CycInt_Process()` que Hatari appelle juste avant la séquence d'IACK (newcpu.c:2938-2946) :
un timer expirant dans la fenêtre « frontière d'instruction → IACK » n'avait pas posé son
bit IPR quand le vecteur MFP était élu. Mesuré : un événement est échu à **5,7-7 % des
IACK**. Le dispatch **rebase le quantum** au préalable (`Cpu68k::rebaseQuantumAndSync`),
comme le saut STOP : sans ce rebase le temps est compté deux fois et tout le raster glisse
de ~16 cycles — régression attrapée par le banc SHO avant commit.

**Bug hunt (workflow 6 chasseurs + vérification adversariale) — 12 correctifs**, dont :
niveau DMA STE **−6 dB** (le ÷4 d'Hatari pré-compense AUSSI le ×2 des gains LMC —
`kDmaGain` −0.1875) ; `reconfigure` à chaud qui perdait le placement du HPF (STE↔ST) ;
chaîne LMC non gatée et `adjustMachineForTos` absent côté **WASM** (YM +6 dB sur ST,
TOS incompatible = écran figé) ; **scroll fin STE par ligne** dans le re-rendu fenêtré
(`renderGlueFrame` appliquait la valeur de fin de trame à tout l'écran → save-state
**v9**, capture `lineScrollSnap_`) ; bit `LOOPING` forgeable dans un save-state
(pointeur-membre nul en Release) ; $FFFA31-3F void (0xFF, sans wait-state) au lieu de
RAM cachée ; $FF8900/8920 fidèles ; `--load-state` qui écrasait `--joy` ; défauts de
config annoncés. Détail → `docs/HATARI_DIVERGENCES.md` § 10ᵉ passe (bug hunt).

## Audit Hatari, 10ᵉ passe : le banc Super Hang-On, la chaîne son STE et sa chasse, en détail (2026-08-06/07)

*Récit déplacé de `docs/HATARI_DIVERGENCES.md` le 2026-11-12, quand l'inventaire a été rangé
par sous-système. Les statuts et les `fichier:ligne` sont ceux de l'époque ; l'état courant de
chaque écart est dans l'inventaire.* Résumé : entrée précédente.

**Chantier « lignes transitoires Super Hang-On » — ✅ CAUSE TROUVÉE ET CORRIGÉE**

**Cause racine : l'IACK MFP vectorisé était 4 cycles trop court** (`g_iackMfp` 12 → **16**,
`Cpu68k.cpp`). Aucun des candidats classés de la 5ᵉ passe (seuil spec512, attribution ligne
376+carry, HBL coalescé, troncature MFP) n'était la cause.

**Banc forgé (réutilisable)** : repro in-game SHO headless — script souris daté (`--mouse-at
1300`, clics titre, tenue accélérateur 700 trames/pas de classe, nitro = token `3` = 2 boutons,
SPACE ×4 pour « no music », accélérateur tenu en course) → course AFRICA déterministe,
~2 500 trames tracées `NEOST_PAL_TRACE_ALL=1` (nouveau : mode cumulatif « frame N » de
NEOST_PAL_TRACE, `Shifter.cpp`). Oracle : `--cmd-fifo` temps réel + événements **`leftdown`/
`leftup` AJOUTÉS à `control.c`** + `--trace video_color` en course + **[HEXC] étendu**
(position vidéo `hbl=`/`lc=` + `pc=`, vecteurs MFP inclus — `newcpu.c`, gate
`NEOST_HAT_IPLDIAG`). Diff : `compare.py` (scratchpad) — activations (paires idx 2+3, pc 1b30)
par ordinal.

**Mécanique élucidée (jeu, per-HBL)** : Timer B (fin de DE, ligne n−1) interrompt la boucle
principale à lc 404-416 → handler `$1ad6` : push ×3, `clr.b $fffffa1b`, lit `$FF8244.l`
(pc 1ae2), **`stop #$2100`** ($1ae8) → l'HBL de la ligne n, PENDANTE depuis lc 0 (masquée
IPL 6 pendant le handler), est prise À LA FRONTIÈRE DU STOP (cas niveau-sensible, pc0=$1aec)
→ handler HBL `$1b30` écrit couleurs 2+3 (1re écriture de paire, lc ~104-124) ; le stop
suivant ($1b10) est réveillé par l'HBL de la ligne n+1 à lc 0 (2e écriture, lc 68-76).

**Mesures (oracle instrumenté, 2 runs in-game ~20 000 exceptions)** :
- réveil STOP : **EXACT avant comme après** — écritures {68 : 40 %, 72 : 40 %, 76 : 20 %}
  identiques au point près des deux côtés ; exceptions à lc 0 pile.
- frontières d'entrée Timer B : identiques (lc {404, 408, 412, 416} aux mêmes poids) → le
  modèle « raise+commit à la frontière, sans différé ipl_fetch » est CONFIRMÉ fidèle
  (`NEOST_RAISE_WINDOW`, nouveau mécanisme opt-in de différé, mesuré : K>0 SUR-diffère —
  défaut 0).
- chaîne FIXE « exception TB → handler → stop → prise HBL » : **Hatari 144 cyc, NeoST 140**
  → +4 sur l'IACK (le `CPU_IACK_CYCLES_MFP_CE=12` d'Hatari — « not measured » — ne couvre
  pas le cycle bus d'IACK lui-même).
- après correction : histogramme 1re écriture {104 : 16,7/16,0 ; 108 : 24,5/25,9 ;
  112 : 23,9/23,8 ; 116 : 18,8/17,7 ; 120 : 10,4/10,8 ; 124 : 2,4/1,8} (NeoST/Hatari) —
  **verrouillé à ±1 pt partout** sur du code in-game vivant.

Effet de bord assumé : le boot glisse d'une trame (Timer C ×milliers d'IACK) → étalon
`nocooper` RECALÉ 6801→6802 par la méthode documentée dans sa note (0 px bit-identique à
l'oracle à la trame voisine, rendu intact). Étalons full tier verts.

**Son STE — restes [basses] portés (chaîne de sortie, ✅)**

1. **Signe DMA ×−1** (`kDmaGain = −0.375`) : le LMC1992 inverse le canal DMA
   (dmaSnd.c:520-535) — phase relative YM↔DMA désormais fidèle.
2. **HPF sous-sonique déplacé sur le MIX en STE** : ST = HPF dans la chaîne YM
   (sound.c:1744) ; STE = YM **brut** dans le mix (`YM2149::setHpfBypass`), HPF appliqué au
   mélange YM+DMA (DC du DMA compris) dans `DmaSound::applyHpfStereo/Mono`
   (≙ dmaSnd.c:699,706), branché GUI + `--sound-dump` + WASM. États non sérialisés
   (format save-state inchangé).
3. **Correcteur LMC1992 en plateaux 1er ordre Savinkoff** : port exact de
   `DmaSnd_Bass_Shelf`/`DmaSnd_Treble_Shelf` (dmaSnd.c:1366-1404), coupures mesurées
   **118.2763 / 8438.756 Hz** — remplace le modèle RBJ 2e ordre 200/8000 Hz (audible dès que
   basses/aigus ≠ 0 dB). À 0 dB : identité exacte (bypass conservé).
4. **Horloge YM réelle 250 663 Hz** (`YM_250_HZ`) = MCLK 32084988 ÷2÷2÷4÷8 — Hatari utilise
   le MÊME MCLK sur ST et STE (clocks_timings.c ; l'ancien « 250 332 STE » de la 5ᵉ passe
   était erroné). L'ancien 250 000 rond jouait ~4,6 cents trop bas partout.

Validation : selftests 39/15/12/16/51, tier full vert, étalon `make_dmasnd_test` : fenêtre B
mid-trame toujours capturée (l'écrêtage sur ce signal synthétique extrême est FIDÈLE — Hatari
écrête pareil après son HPF de mix, dmaSnd.c:700-711). B10 ($FF8922) reste consignée ouverte.

**Bug hunt de la 10ᵉ passe (workflow 6 chasseurs + vérif adversariale, 2026-08-07)**

16 trouvailles brutes (3 doublons inter-chasseurs), **12 corrigées le jour même** :

- **[MOYENNE] `kDmaGain` −0.375 → −0.1875** : le ÷4 d'Hatari (dmaSnd.c:520-535) couvre la
  demi-table STE **ET** la pré-compensation du ×2 `kLmcMakeup` — appliqué ensuite au mix
  ENTIER, DMA compris. L'ancien module ne retranchait que la demi-table : **canal DMA +6 dB
  vs Hatari** (0.744 fs au lieu de 0.372 à 0 dB LMC), écrêtage accru sur mix riche. La
  « validation S3 ratio DMA 0.75 » de la 5ᵉ passe mesurait NeoST contre sa propre lecture
  (erronée) du commentaire « 3/4 level », pas contre un WAV oracle.
  *Complément rapatrié de `docs/HATARI_DIVERGENCES.md` § 5 (entrée refermée « Niveau et signe du canal DMA »,
  moyenne) le 2027-01-01 :* `kDmaGain = −0.1875` jusqu'au 2026-12-27. L'étape du 2026-07-07 (0,375, « 3/4 level »)
  laissait le DMA +6 dB au-dessus d'Hatari. Le signe
  ×−1 (les amplis op du STE mettent YM et DMA en opposition, [B] schéma f. 5) date du 2026-08-07. Le même schéma donne un DMA 5 à 8 dB plus faible
  que ce ¾ : écart voulu depuis le 2026-12-27, voir « Niveau du son DMA ».
- **[MOYENNE] `Machine::reconfigure` ne reposait pas `setHpfBypass`** : bascule STE→ST à
  chaud = YM sans recentrage DC (offset permanent, clics) ; ST→STE = YM filtré deux fois.
- **[MOYENNE] WASM : chaîne LMC non gatée par la machine** (le fix natif « gate LMC/ST »
  n'avait pas été porté au web) : sur `?machine=st`, gain ×2 sur un YM déjà pleine échelle
  → +6 dB + écrêtage. Gate `machineHasDmaSound` posé (HPF + gains + tonalité).
- **[MOYENNE] WASM : `adjustMachineForTos` absent** (boot ET menu ROM du shell) : un TOS
  ≤ 1.04 sur STE/MegaSTE haltait le CPU, écran figé sans message. Garde posée aux deux
  endroits (reconfigure du profil comme GUI/headless).
- **[MOYENNE] save-state : bit `LOOPING` de Moira forgeable** → `(this->*loop[ird])` sur
  pointeur-membre NUL en Release (l'assert saute). `ar.check` ajouté (jamais posé sur 68000).
- **[MOYENNE] `renderGlueFrame` appliquait le scroll fin STE de FIN de trame à toutes les
  lignes** (échantillonné une fois) : un split $FF8264/65 mi-trame + une seule écriture
  palette (seuil spec512 = 1) re-rendait la moitié haute avec le mauvais décalage. Corrigé
  par capture PAR LIGNE (`lineScrollSnap_`, même datation que `lineSnap_`) → **save-state v9**.
- **[BASSE] $FFFA31-$FFFA3F (impairs)** : void chez Hatari (ioMemTabST.c:143-150) — NeoST
  en faisait 8 octets de RAM relisible AVEC wait-state 4 cyc. Lecture 0xFF, écriture
  absorbée, sans wait (le dernier registre câblé est l'UDR $FFFA2F).
- ✅ **MMIO requalifié (2026-10-19)** : pairs MFP fautifs en byte, filler $FF
  en mot/long partiel et impairs $31–$3F void déjà traités dans le Bus. Ombres
  PSG impaires byte/movep déjà actives, impairs mot/long ignorés. Les anciens
  candidats 23/26 reposaient sur une lecture de la puce sans son routage Bus.
- ✅ **Snapshot scratch DMA son (2026-10-19)** : $FF8920 désormais sérialisé
  en v42 ; un état non nul retrouve sa valeur dans la même instance ou une
  instance neuve. Reset composant chaud/froid conserve l’octet, comme avant.
- **[BASSE] $FF8900 octet pair lit 0x00** (registre MOT, ioMemTabSTE.c:142) — l'ancien 0xFF
  figé faisait échouer un `move.w $FF8900,d0` de diagnostic.
- **[BASSE, volontaire 2026-11-12] $FF8920 octet pair relu 0x00, écriture ignorée** — Hatari
  (`ioMemTabSTE.c:162 @ f0736b24`, non intercepté) en fait un octet scratch relisible, que NeoST
  suivait depuis le 2026-10-19. [B] *Atari TT030 Hardware Reference Manual*, page « DMA SOUND
  SUBSYSTEM » (p. 26 du PDF, sha256 `93c17bee`) : « 8920 RW 0000 0000 a000 00bb », zéros explicites
  là où les registres voisins portent « ---- ---- » ; [D] MiSTery `gstshifter.v:96,125 @ 4a6db7c`
  ne pose que l'octet bas. ⚠ Page du TT, bloc son DMA identique au STE ; tranché pour le STE par
  une lecture de $FF8920 sur le fer. Le champ v42 reste dans le flux de save-state, inerte.
- **[BASSE] `NEOST_PAL_TRACE(_ALL)` : 1re ouverture du run en "w"** — un fichier survivant
  concaténait les sessions (« frame 0.. » dupliqués, diff désynchronisé).
- **[BASSE] headless : `--load-state` écrasait `--joy`** (hostJoy_/stePads restaurés) —
  le joystick est re-posé après restauration, avec log.
- **[BASSE] `parseMachine`/`parseRamBytes` : valeur inconnue → défaut ANNONCÉ** sur stderr
  (« mega-ste » silencieusement remplacé par STE faisait diffier contre le mauvais profil).

- **[BASSE→MOYENNE] ✅ Dispatch des événements échus AU point d'IACK** (`NEOST_IACK_SYNC`,
  défaut ON) — port du « `CycInt_Process()` + `MFP_UpdateIRQ_All` juste avant la séquence
  d'IACK » d'Hatari (newcpu.c:2938-2946 branche MFP, :2998-3003 branche vidéo). En mode bloc,
  les SYNC de l'entrée d'exception ne dispatchaient rien : un timer dont l'échéance tombait
  dans la fenêtre « frontière d'instruction → IACK » (~10-26 cyc) n'avait pas posé son bit IPR
  quand `Mfp::iack` élisait le vecteur. **Mesuré : un événement est réellement échu à 5,7-7 %
  des IACK** (banc SHO in-game, `NEOST_IACK_DISP=1`) — deux ordres de grandeur au-dessus de
  l'estimation « ~26/40106 » du rapport de chasse, qui ne considérait que le Timer C.
  ⚠ **PIÈGE (régression attrapée par le banc)** : le `syncTo` doit être précédé du **rebase du
  quantum** (`Cpu68k::rebaseQuantumAndSync`), exactement comme le saut d'attente STOP — sinon
  le temps couru depuis le début du quantum est facturé une DEUXIÈME fois par le
  `runTo(now + ran)` de `Machine`, et tout le raster glisse de ~16 cycles (mesuré : écritures
  palette {104..128} → {120..156}, réveil STOP {68,72,76} → {80..96}). C'est le troisième
  incident de cette classe : **tout dispatch déclenché depuis un hook Moira doit rebaser**.
  Validation : banc SHO inchangé (±0,1 pt vs oracle, réveil STOP 40/40/20), A/B `NEOST_IACK_SYNC`
  = comportement bien modifié (un handler démarre une ligne plus tôt), tier full vert.

**Vérifiés/écartés** : rien d'autre — 0 réfutation sur 13 uniques, taux inhabituel signalant
des chasseurs bien ciblés (code frais de la session) plus que des vérificateurs laxistes :
chaque correctif ci-dessus a été RE-vérifié à la main contre les sources Hatari avant d'être
appliqué.

## Audit Hatari, 7ᵉ à 9ᵉ passes : chasses après le gain de performance (2026-08-06)

*Récit déplacé de `docs/HATARI_DIVERGENCES.md` le 2026-11-12, quand l'inventaire a été rangé
par sous-système. Les statuts et les `fichier:ligne` sont ceux de l'époque ; l'état courant de
chaque écart est dans l'inventaire.*

**7ᵉ passe — bug hunt post-perf (2026-08-06, 4 agents parallèles)**

Chasse déclenchée après le commit de performance `65b1bb9` (chemins chauds inlinés + caches
MMU/Scheduler) et le port `MSA_WriteDisk` (`0d404cc`). Quatre agents : commit perf
(Bus/Scheduler/Shifter), FDC/STX/MSA, CPU/MFP/reset/save-state, Ikbd/DmaSound/YM/Shifter-rendu.
**Corrigés dans la foulée** (tous validés : selftests glue 36 / spec512 15 / bus 12 / mfp 16 /
msa 51, boots ST/STE/MegaSTE pixel-identiques, save-state déterministe) :

- **[MOYENNE] `Bus::read16` chemin rapide ROM — OOB hôte** : `off + 1 < rom.size()` débordait
  à `addr == romBase-1` (`off = 0xFFFFFFFF` → `off+1 = 0`, `0 < rom.size()` vrai → `rom[0xFFFFFFFF]`,
  lecture hôte ~4 Go hors tampon). Atteignable par un programme invité : `GemdosHd::trap` lit
  `read16` à une adresse prise dans la USP. Garde `off < rom.size()` ajoutée avant l'addition.
- **[MOYENNE] `Shifter` save-state — OOB pile scroll STE** : `hwScrollCount`/`newHwScrollCount_`
  restaurés sans borne (les 2 seuls champs oubliés par la campagne de durcissement). Compteur
  4 bits servant d'offset `idx[c + scroll]` dans `renderLine` (tampon 660 o) → un `.state` forgé
  (CRC valide) à `hwScrollCount=255` lit ~234 o hors pile. Gardes `ar.check` ajoutées.
- **[MOYENNE-BASSE] `Fdc::encodeMsa` — `.msa` 87 pistes non persistée** : borne `tracks > 86`
  asymétrique de `decodeMsa` (piste de fin ≤ 86, 0-based → 87 pistes). Une `.msa` de 87 pistes se
  montait inscriptible mais aucune sauvegarde n'était persistée (perdue au remontage). Borne
  rendue symétrique (`> 87`) + cas 87 pistes ajouté au `msa-selftest`.
- **[BASSE] `DmaSound::liveCounter`** : `fifoRefill()` de trop (≙ `DmaSnd_GetFrameCount` n'appelle
  que `Sound_Update`) → poll serré du compteur $FF8909 voyait le fetch avancer en continu au lieu
  de sauts HBL. **[BASSE] `DmaSound::startNewFrame`** : `phase_`/`haveCur_` remis à chaque relatch
  repeat au lieu du seul front PLAY 0→1 (≙ `DmaInitSample`) → click/dérive mono. **[BASSE]
  `Shifter::videoCounter`** : extrapolation créditant `line-offset+prefetch` aux lignes NO_DE,
  incohérente avec le commit `endVideoLine` (`bpl>0`) → compteur reculant entre 2 lectures $8205.
- **[BASSE] Écritures secteur `.st`/`.dim`** : `fstream::write` jamais vérifié (disque plein →
  secteur déchiré silencieux). Avertissement ajouté (le `.msa` est déjà atomique).
- **[BASSE, latents durcis] `Bus` cache MMU** : `machine` ajouté à la clé de revalidation (le
  décodage banque 1 en dépend). **`Scheduler`** : `schedule(kInactive)` traité comme cancel (ne
  corrompt plus `nextDue_`) ; `nextDue_` recalculé au chargement de save-state (comme `armed_`).

**Vérifiés FIDÈLES sans régression** : `MFP_Reset_All` (d410048), instruction RESET (7af3a7f),
STOP/liveNow + double-faute de bus (f755c76/6d45a5f), chemins DMA FDC/ACSI, parseur STX (OOB
« latent » fermé, cf. ligne ~180), Ikbd (table commandes + souris + handlers 6301 = port 1:1),
YM2149 (générateurs + table DAC mesurée), et les chemins rapides read8/write8/busFaultN du commit
perf (whitelist bus-error préservée, `write8` rapide ≡ lent sur le préfixe identité).

**8ᵉ passe — workflow (6 chasseurs + vérif adversariale, 2026-08-06)**

Orchestration multi-agents : 6 agents chasseurs (GEMDOS/sécurité, Bus/MMIO, Blitter, FPU, série
ACIA/SCC, CPU/save-state) → dédup → **réfutation adversariale** de chaque finding par un second
agent. 7 findings uniques, 5 CONFIRMÉS (2 faux positifs écartés : Bus/MMIO et un doublon).
**Corrigés** (mêmes validations que la 7ᵉ passe + montage GEMDOS symlinké/direct) :

- **[MOYENNE] GEMDOS montage symlinké** — `hdEmuDir` restait LEXICAL (`makeAbsoluteName`) alors
  que tout `host` produit par `clampToSandbox` est `physicalCanon()` (realpath, liens résolus).
  Sur un montage traversant un lien symbolique (macOS `/tmp→/private/tmp`, `~`/`​/var` sous Linux)
  les deux espaces de noms divergeaient : `gemChDir` (`:861`) rejetait TOUT `Dsetpath` en EPTHNF ;
  `gemSFirst("C:\")` (`:1221`) calculait `rootLen` sur la longueur brute → scan du dossier PARENT
  du bac à sable. Fix racine : `physicalCanon(hdEmuDir)` une fois au montage (`initDrives`, dossier
  confirmé existant) → toutes les comparaisons `host↔hdEmuDir` partagent l'espace canonique.
  Idempotent ; montage normal inchangé.
- **[BASSE, save-state — trous résiduels de durcissement] `VideoGlue::lineStart`** : restauré
  sans check de taille, indexé sans garde de lecture dans `liveGlueCatchUp` (ex-`advanceGlueLive`, `VideoGlue.cpp:116`, `:123`, `:160`) → lecture hors-tas d'un `int64_t` (invariant `== glueLines_.size()` ajouté).
  **`Machine::curLineLen_`** : consommé par `advanceLine` (`lineCarry_ += cpl_ - curLineLen_`) →
  forgé, désancre `lineCarry_` après son propre check (borné `]0,4096]`). **`CpuState::cpuMul`** (il s'appelait g_cpuMul avant le regroupement d'état d'A33) :
  multiplie l'horloge Moira (`addBusWaitCycles`) → forgé énorme = bond d'horloge (validé ∈ {1,2}).

**Vérifiés FIDÈLES (adversarial)** : Bus/MMIO whitelist bus-error, Blitter (données + arbitration),
FPU (NaN/exceptions/décodage), ACIA/SCC série.

**9ᵉ passe — workflow zones peu couvertes (2026-08-06)**

6 chasseurs sur les zones les moins auditées (balayage save-state exhaustif, Shifter tricks/
spec512, STX en angle image malformée, IKBD 6301, audio/WASM lock-free, config/E-S fichier) +
réfutation adversariale. 6 findings uniques, **2 CONFIRMÉS** (tous deux save-state), 4 faux
positifs écartés. **Corrigés** :

- **[BASSE] Enums IKBD `joyMode_`/`customRead_`/`customWrite_`** : sérialisés par `ar()` brut →
  un `.state` forgé les matérialise hors domaine → UB (comparaisons/switch de dispatch, UBSan
  enum). Même classe que `mouseMode_` déjà durci. `customWrite_` avait un `ar.check` mais qui
  lisait l'enum déjà hors-domaine. Fix : transit par `std::underlying_type_t` + validation avant
  cast (Ikbd.hpp). Format de save-state inchangé.
- **[BASSE] `Bus::cart` save-state** : `ar.vec(cart)` sans le plafond 128 Ko de `loadCart`.
  `read8Slow` décode la cartouche avant le MMIO (`Bus.cpp:369`, cartouche `:435-436`) → un cart forgé > 128 Ko
  masque les registres `$FF8xxx`. Garde `ar.check(cart.size() <= CART_END-CART_BASE)` ajoutée.

**Vérifiés FIDÈLES (adversarial, 4 faux positifs)** : Shifter tricks/spec512 (rendu multi-rés,
palette roulante), parseur STX (chemins malformés — OOB « simple tronqué » toujours fermé),
audio lock-free/WASM (ring, points d'entrée JS), config/E-S fichier (parsing .cfg/ROM/disque).

**Bilan des 3 passes de la session (7ᵉ-9ᵉ)** : 17 correctifs — 3 moyens à impact réel (OOB hôte
`read16`, OOB pile save-state Shifter, franchissement/blocage GEMDOS symlink), 1 perte de données
(`.msa` 87 pistes), le reste en fidélité et durcissement save-state (9 champs/enums bornés au
total). Aucune valeur émulée ne change sur les chemins normaux ; selftests + boots pixel-identiques
à chaque étape. Le terrain save-state a été balayé exhaustivement ; les faux positifs en hausse
(4/6 à la 9ᵉ passe) signalent un rendement décroissant — la fidélité est très élevée.

## Performance du cœur : ~2,4× sur la même machine, à sortie octet-identique (2026-08-02)

Campagne menée **au callgrind**, sur un profil de boot TOS et un profil en jeu (les deux
ont la même forme : les points chauds du cœur ne dépendent pas du logiciel émulé).
Méthode, mesures ligne à ligne, fausses pistes et pièges → **[`docs/PERFORMANCE.md`](../PERFORMANCE.md)**.
**Aucune valeur émulée ne change** : les 15 étalons pixel-exacts sont restés à 0 pixel
d'écart après chaque étape, et les variantes de compilation ont été vérifiées
octet-identiques sur des captures de 6801 et 29500 trames.

**Bus — le décodage MMU était refait à chaque octet.** `mmuTranslate()` relisait la
config `$FF8001`, retraversait deux `switch` de taille de banque, divisait pour obtenir
la taille de RAM posée, puis rejouait le remappage RAS/CAS : 12,8 M d'appels pour
300 trames de boot, ~39 instructions pièce, ~20 % du programme avec ses appelants. Le
résultat ne dépend pourtant que de deux entrées (l'octet de config, la taille de `ram[]`)
— il est désormais mémorisé et *revalidé par comparaison de ces deux entrées*, ce qui
rend impossible l'oubli d'un site d'invalidation. Le cache ne retient qu'une chose : la
longueur du préfixe où la traduction est l'**identité** (le cas dès qu'une banque est
annoncée à sa taille réelle, ce que fait tout TOS après son sizing) — démonstration en
commentaire dans `Bus::rebuildMmuCache`, plus un contrôle en debug contre le décodage
complet. `read8`/`read16`/`write8` passent dans l'en-tête et s'inlinent chez l'appelant.
⚠ La première version ne couvrait que la RAM et ne rendait que −4,4 % : **le code du TOS
s'exécute depuis la ROM**, donc chaque mot d'opcode repassait par le chemin lent. La
fenêtre ROM ajoutée au chemin rapide a porté le gain à −20 %.

**Ordonnanceur — le balayage chaud n'était pas celui qu'on croyait.** Le profil
l'attribuait à `Machine::runFrame` : l'appelant est `sched.nextDue()`, une fois par bloc
CPU. Plutôt que d'accélérer le balayage, on l'a supprimé — `runTo` calcule le minimum des
échéances *pendant* sa passe de dispatch (qui parcourt déjà les mêmes sources), et
`schedule()` tient `nextDue_` **exact** au lieu de simplement minorant, si bien que
`nextDue()` répond en O(1). Un `assert` compare le cache au balayage complet en debug.
Une variante intermédiaire — minimum sans branche sur tableau plein — a été **essayée
puis retirée** : elle coûtait +1,4 % d'instructions (parcourir 19 entrées coûte plus que
d'en sauter 5).

**Shifter — deux tables au lieu de deux boucles.** Le dé-entrelacement des bitplanes se
faisait bit à bit (4 décalages + 4 masques par pixel) : remplacé par une table de 256
entrées qui éclate un octet de plan en 8 octets, les quatre plans se composant en **une
opération 64 bits**, 8 pixels d'un coup (indépendant du boutisme : chaque octet valant 0
ou 1, les décalages de 1-3 restent confinés). Et `stColorToArgb` était appelée pour
*chacun* des 320 à 640 pixels d'une ligne alors que la palette ne peut pas changer
pendant l'émission — 16 conversions par ligne désormais.

**Deux appels gratuits sur le chemin chaud** : `busFaultN` court-circuite la RAM ordinaire
et la lecture en ROM, qui ne fautent jamais ; et `busDiag`, diagnostic éteint, franchissait
la garde d'un statique local **et** évaluait `getClock()` à chaque accès bus.

**Compilation guidée par profil (PGO) + LTO — le plus gros gain unitaire, sans toucher au
code.** La boucle chaude est l'interpréteur Moira : un branchement indirect sur l'opcode
puis beaucoup de branches rarement prises. Avec le profil, GCC range les blocs pour que le
cas fréquent tombe en séquence — ce qui compte double sur un Cortex-A72 (32 Ko de L1i).
`build_native_pi.sh --pgo`, `pgo_train.sh` (parcours volontairement large : ST et STE,
50 et 60 Hz, mono, un jeu, une démo à retraits de bordure, les auto-tests — un profil
étroit fait déclarer « froid » du code qui ne l'est pas) et la CI `pi-borne.yml`, qui
entraîne sur le runner ARM64 pour que le Pi n'en paie rien. ⚠ **Piège qui coûte tout le
gain en silence** : GCC nomme les `.gcda` d'après le chemin absolu de l'objet, donc
instrumenter dans un répertoire et relire depuis un autre ne trouve **aucun** profil — et
`-Wno-missing-profile`, indispensable pour les objets du GUI non entraînés, rend l'échec
totalement muet. Une première mesure annonçait ainsi « PGO = −4 % », qui n'était que du
bruit. Les deux passes partagent désormais le même répertoire, et les scripts **échouent**
si aucun profil n'a été collecté pour `Cpu68k`, `Bus`, `Shifter` et `Moira`.

## Borne Raspberry Pi : démarrage direct + latence audio réglable (2026-08-02)

**`--audio-latency MS`** (persisté `audio_latency_ms=` dans `neost.cfg`) : le coussin
d'amorçage de l'anneau audio était figé à 85 ms dans `Audio::start`. Il est maintenant
réglable et borné à `[20, 250]` ms par `Audio::setLatencyMs` — au-delà, le coussin
s'approcherait de la capacité de `SampleRing{32768}` (341 ms à 48 kHz stéréo) et le
producteur jetterait des échantillons à chaque trame. Vérifié bout en bout : `--audio-latency
130` → `coussin 6240 frames` = 48000 × 130/1000, et `latence ~130 ms` au démarrage.

**`packaging/raspberry/`** — déploiement d'une borne qui démarre *directement* sur
l'émulateur, sans bureau. `install_kiosk.sh` (idempotent, `--uninstall`) monte un X **nu**
(ni gestionnaire de fenêtres ni compositeur) sur le VT 1 via une unité systemd modèle,
purge les serveurs de son (miniaudio → ALSA en direct), passe le gouverneur en
`performance`, épingle les IRQ sur le cœur 0, coupe Wi-Fi/BT/swap et le boot bavard.
`build_native_pi.sh` compile avec le `-mcpu` du cœur réel (l'AppImage livrée est aarch64
générique), et `pi-borne.yml` fait le même travail en CI sur runner ARM64 natif dans un
conteneur bookworm (plancher glibc ≤ 2.36 vérifié) pour éviter les 20-40 min de
compilation sur le Pi.

**Son : HDMI ou Bluetooth — le Pi 400 n'a pas de jack.** Par défaut, aucun serveur de
son et détection de la sortie HDMI *réellement branchée* via l'ELD (le Pi 400 a deux
ports). `--bluetooth-audio` installe PipeWire, seul chemin vers l'A2DP : miniaudio ne
sait pas parler Bluetooth. Ce qui rend le mode possible **sans toucher au code**, c'est
que miniaudio classe PulseAudio AVANT ALSA (`ma_backend` est ordonné par priorité) —
NeoST se branche donc sur `pipewire-pulse`, qui déplace le flux vers l'enceinte quand
elle se connecte, même en pleine partie ; sans cela `Audio::start` ouvre UN périphérique
au démarrage et n'en change jamais. Réglé pour ne pas coûter cher : 48 kHz verrouillé
(NeoST sort déjà en 48 kHz → aucun rééchantillonnage), quantum 1024, et profils HSP/HFP
coupés (une enceinte qui bascule en HSP passe en 8 kHz mono avec le micro ouvert —
la panne Bluetooth la plus fréquente). `neost-bt.sh` + un timer de 30 s rattrapent
l'enceinte allumée APRÈS la borne. ⚠ l'A2DP ajoute 150-250 ms irréductibles : pour
jouer, l'HDMI reste très supérieur.

Deux pièges refermés dans le script plutôt que dans un ticket : miniaudio
demande `SCHED_FIFO` pour son thread ALSA et **échoue silencieusement** sans
`LimitRTPRIO=` (le thread audio reste préemptible → underruns), et le `libglfw3` de
bookworm est **X11 uniquement**, ce qui exclut un kiosk Wayland (`cage`) sans recompiler
GLFW. ⚠ Scripts **non encore exécutés sur un Pi réel** — cf. leur README.

## Relecture adversariale pré-release (2026-08-01)

Cinq audits parallèles (zone chaude des 8 derniers commits, sécurité des entrées non
fiables, mémoire/UB, fidélité vs Hatari, préparation de release), chaque constat
re-vérifié dans le code avant correction. Suite `--tier full` verte avant ET après
(14 étalons, étalons pixel byte-identiques) ; 51 images disque corrompues et
**240 save-states forgés à CRC valide** rejoués sous ASan/UBSan.

**Save-states — 5 corruptions mémoire refermées.** Le chargement d'un `.state` forgé
restait une frontière de confiance trouée :
- `Shifter::liveGlueLine_` n'était pas borné et sert d'index à `startHBL` : le
  `borderMask |= …` devenait un read-modify-write à un offset **négatif arbitraire** du
  tas, répété sur toute la plage rattrapée. Garde de bornes dans `startHBL` + invariant.
- `Shifter::colorWrites_[].index` (registre palette) alimente `pal[index] = …` sur un
  `array<uint16_t,16>` **de pile** : jusqu'à 510 octets écrits au-delà, offset ET valeur
  choisis. Borné à la relecture comme `YM2149::RegEvent::reg`, et re-testé à l'écriture.
- `Fdc::lsnOffset` calculait l'offset image en **uint32 qui rebouclait** : un secteur 0
  donnait `$FFFFFE00`, et la garde « `off + 512 <= image.size()` » se calculant elle aussi
  en uint32 valait `0 <= size` — elle PASSAIT, et l'accès indexait ~4 Go plus loin (en
  lecture *et* en écriture, `writeBack` allant jusqu'à `seekp` dans le `.st` de
  l'utilisateur). Passé en 64 bits de bout en bout.
- `Fdc::bufferReadByte/Timing/BytePos` déréférençaient `buf_[bufPos_]` sans borne ; un
  état forgé entre directement dans un `TRANSFER_LOOP` sans passer par le `TRANSFER_START`
  qui teste le tampon vide (`buf_` vide → déréférencement nul).
- Gels à 100 % de CPU : `vcLineY_` et `renderLine_/tbLine_/hblLine_` n'étaient bornés
  qu'en bas (ou pas du tout) alors qu'ils pilotent des boucles de rattrapage.

**Comportements indéfinis (trouvés par fuzzing sous UBSan).** Un `bool` restauré à 63 et
une énumération `MouseMode` à 173 : dans les deux cas le chargement lui-même est un UB (un
`bool` non-0/1 peut rendre `if (b)` et `if (!b)` vrais tous les deux). Les booléens sont
désormais **normalisés dans `StateArchive`** — donc pour tous les composants d'un coup — et
`mouseMode_` transite par son type sous-jacent. Format de fichier **inchangé**.
`StateArchive::check()` prend en outre une étiquette : un état refusé dit maintenant PAR
QUOI (sans elle, une garde trop stricte est indiscernable d'un fichier corrompu — c'est ce
qui a permis de rattraper une des gardes de cette passe, qui refusait l'overscan légitime).

**GUI.** La bascule F8 vers le mode borne persistait les préférences de la séance, puis
n'importe quel `saveConfig(force)` ultérieur de la borne les écrasait avec la config du
LANCEMENT (`g_cfgPristine` figé au démarrage) — y compris sur simple auto-purge d'un
dossier ROM disparu. `drawCartLibrary` a reçu les deux durcissements de son jumeau
`drawDiskLibrary` : retour anticipé sur `Begin()` faux, et itération manuelle du dossier
(le range-for lève `filesystem_error` non rattrapée → `std::terminate`).

**CI de release — le chemin de publication ne pouvait pas aboutir.** Le job `linux-arm64`
compilait sans `-DNEOST_VERSION_STR` (les trois autres le posent), donc son binaire
annonçait le `project(VERSION)` figé `0.1.0` tandis que la garde exigeait la version du
paquet : job rouge à tous les coups, et `publish` en dépendant, **aucune release n'aurait
pu sortir**. `ffmpeg`, dépendance non déclarée de `compare_screenshot.py`, est désormais
installé par les deux jobs Linux (sans lui les 5 étalons à référence PNG échouent).

**Le garde-fou de vacuité des références échouait « en mode ça passe »** : sans ffmpeg il
imprimait un simple ⚠ et sortait 0, laissant 6 références non contrôlées — dont les trois
oracles spec512, précisément l'étalon dont la référence a été noire deux fois. Un contrôle
non concluant est maintenant un ÉCHEC.

**Diffusion.** Le workflow GitHub Pages construisait le bundle WASM avec
`NEOST_WEB_FREE_ONLY=OFF`, c'est-à-dire tout `roms/` et `disks/` embarqués — sous une
condition écrite dans ce même fichier (« dépôt à garder privé ») qui **n'est pas remplie**.
Basculé sur `ON` (EmuTOS + `diskA.st`). ⚠ Le dépôt lui-même suit toujours ce contenu :
cf. `TODO.md`.

**`.MSA`/`.DIM` inscriptibles — port de `MSA_WriteDisk`/`DIM_WriteDisk`.** Ces images
étaient montées en lecture seule, et le drapeau ne bloquait pas que la recopie hôte : il
pilotait le **bit WPRT du WD1772** vu par le programme. Sauvegardes en jeu, high-scores,
écritures depuis le bureau TOS et protections « écrit puis relit » échouaient donc
« disque protégé » sur toute `.msa`/`.dim`, alors que la même disquette en `.st`
fonctionnait. Hatari, lui, ne dérive WPRT que du réglage et de `stat()` — jamais du
format (`floppy.c:205-225`). `writeProtect` ne vient plus que de `stat()` ; `writeBack`
dispatche désormais sur le conteneur (`FloppyDisk::imgFormat`) : écriture partielle in
situ pour le `.ST`, idem décalée de 32 o pour le `.DIM` (en-tête préservé, comme
`dim.c:134-149`), et ré-encodage RLE complet **atomique** (tmp + rename) pour le `.MSA` —
reconstruire tout le fichier, une coupure en cours laisserait sinon une disquette
illisible. Le refus d'écrire ne subsiste que là où l'on ne SAIT PAS ré-encoder (STX, ou
en-tête `.msa`/`.dim` reconnu mais indécodable) : y écrire détruirait le fichier.
Nouvel auto-test `neost-headless --msa-selftest` (étalon `msa_selftest`, palier *fast*) :
44 cas — aller-retour byte-exact sur 6 géométries × 7 motifs (dont `$E5` isolé, qui doit
être échappé même seul, et un motif incompressible qui force la branche « piste stockée
brute »), plus deux cas de bout en bout montage → écriture → remontage sur fichiers `.msa`
et `.dim` réels. Vérifié aussi qu'aucun disque d'étalon suivi par git n'est modifié par
un run complet, et que les `.msa` tronquées restent en lecture seule.

**Documentation.** `HATARI_DIVERGENCES.md` affirmait que `.MSA`/`.DIM` étaient « conformes
(vérifiés ligne à ligne) » : c'est faux et cela masquait un écart réel (montage en lecture
seule + bit WPRT présenté au programme, là où Hatari ne dérive WPRT que de `stat()`) —
consigné en D0. L'écart `$FFFA01` GPIP bits 3/6 vs Hatari est consigné, attendu, et à
connaître avant toute chasse différentielle.

*Complément rapatrié de `docs/HATARI_DIVERGENCES.md` § 3 (entrée refermée [D0] « `.MSA`/`.DIM` montées en lecture
seule, WPRT présenté au programme », moyenne, 2026-08-01) le 2027-01-01 :* côté Hatari, la fonction est
`Floppy_IsWriteProtected` (`floppy.c:205-225`) ; chez NeoST le drapeau pilotait le statut du WD1772 dans
`Fdc::updateWriteSectors`, `Fdc::updateWriteTrack` et les commandes de type I ; le dispatch par format est dans
`Fdc::writeBack` (`Fdc.cpp`). Les 44 cas de `--msa-selftest` comptent aussi des runs longs.

## Bug hunt passes 1-3 + CI de release (2026-07-31)

**Sécurité / crashs.** Le pont GEMDOS laissait s'ÉCHAPPER du dossier monté : `/` n'était
pas reconnu comme séparateur Atari (seul `\` l'était), donc un `.TOS` hostile lisait,
écrivait et listait hors du bac à sable avec les droits de l'utilisateur (Hatari a le même
trou — durcissement assumé). Le blitter pouvait faire PLANTER l'émulateur : un blit visant
son propre registre de contrôle se relançait à l'infini (SIGSEGV). Les deux sont prouvés
par repro et re-testés fermés.

**Le filet de test lui-même était troué** — `run_selftests.py` rendait VERT un émulateur
qui segfaute (code de retour ignoré + dump série périmé relu) ; `--only <ID inconnu>`
exécutait zéro test en annonçant « TOUS OK » ; une référence absente comptait comme une
réussite. La CI de release ne lançait AUCUN palier de validation : elle lance désormais
`run_all.py --tier fast`.

**Émulation.** FPU : `normalizeSubnormal` portait la branche x87 au lieu de la branche
68881 → tout opérande dénormal ressortait ×2 ; FSGLMUL/FSGLDIV rabattaient à tort la plage
d'exposant et tronquaient avant les cas spéciaux (fuzz différentiel contre `softfloat.c` :
0 écart). L'instruction 68000 **RESET** ne réinitialisait aucune puce (port de
`customreset()` : IKBD, Glue, PSG, FDC + IRQ latchées ; `MFP_Reset_All` reste à faire).
`Machine::liveNow()` comptait le temps DEUX FOIS pendant le dispatch du saut STOP (1208
dispatches sur 15780, δ ≤ 112 cyc → 0). Save-states **v6 → v7** (empreinte GEMDOS +
cartouche, `bus.cart` sérialisée). STX : les écritures faites après un formatage de piste
étaient perdues au remontage.

**Paquets.** CI de release : 5 artefacts (AppImage x86_64 glibc 2.27, AppImage aarch64,
AppImage Raspberry Pi, `.dmg` macOS Universal 2, bundle WebAssembly) + sommes SHA-256.

## Bug hunt multi-agents (2026-07-29)

Chasse à 6 lentilles parallèles (diff non commité, cœur CPU/Bus/état, vidéo, I/O disque,
périphériques, audio & concurrence), chaque lot passé à un sceptique mandaté pour RÉFUTER :
26 findings bruts → **22 confirmés, 4 réfutés**, tous corrigés. Étalons `--tier full` verts
avant/après (Cuddly & Enchanted Land 0 px), build ASan/UBSan sans rapport.

- **Sécurité mémoire — 3 critiques, toutes reproduites puis refermées :**
  - *Save-state / framebuffer* : `curW_`/`curH_` étaient restaurés sans invariant les liant à
    la taille de `frame_`, et le court-circuit « même w/h » de `resizeFor()` empêchait la
    réallocation → écriture hors du tas dès le 1ᵉʳ `renderLine` (repro : *stack smashing* +
    core dump). Invariants `ar.check` posés APRÈS `podVec(frame_)` (géométrie, mode, aires
    actives) + taille du tampon intégrée au test de `resizeFor`. `Shifter.hpp/.cpp`.
  - *Parseur STX* : `TrackImageSize` (16 bits venus du fichier) n'était jamais confronté à la
    fin du tampon → `readTrackStx` lisait jusqu'à ~64 Ko hors du tas sur une `.stx` tronquée
    (mesuré : 65535 annoncés pour 6 octets disponibles). Plafonné sur le reste réel, dans
    l'esprit du clamp de `msa.c:205`. `StxImage.cpp`.
  - *Save-state PSG* : `RegEvent::reg` relu brut (0..255) indexait `audioRegs_[16]` → écrasait
    les pointeurs de `events_` et les `std::function` voisines. `ar.check(reg < 14)` (borne de
    `write8`) + masque par événement. `YM2149.hpp/.cpp`.
- **Autres invariants de save-state** (même classe, tous « fichier forgé passé le CRC ») :
  `envPos_ < 96` (table d'enveloppes), `fifoPos_ < 8 && fifoNb_ <= 8` + masque dans `fifoPull`
  (FIFO DMA son), `mwSteps_ ∈ [0,16]` (compteur de décalage Microwire), et la borne FDC
  `fifoSize_ <= 16` corrigée en `< 16` — `fifoPush` écrit `fifo_[fifoSize_]`, donc 16 était la
  seule valeur toxique que l'invariant laissait passer.
- **`.msa` illisible ne détruit plus l'image source** : une longueur de run RLE non plafonnée
  (cas nommément prévu par `msa.c:205-210`) faisait échouer tout le décodage, et le repli
  montait les octets COMPRESSÉS comme `.st` **brut et inscriptible** — le premier `write sector`
  de l'invité écrasait le `.msa` de l'utilisateur. Clamp porté + repli en LECTURE SEULE dès que
  l'en-tête ressemble vraiment à une `.msa` (`looksLikeMsaHeader`). `Fdc.cpp`.
- **Vidéo — trois consommateurs manquants, alignés sur `video.c` :**
  - `V_OVERSCAN_NO_DE` était détecté fidèlement mais consommé NULLE PART : une trame dont le DE
    vertical n'est jamais activé s'affichait normalement au lieu de sortir à l'index couleur 0,
    et le compteur vidéo avançait à tort. Branché sur ses trois consommateurs Hatari — rendu
    (`video.c:3988`), stride du compteur (raster non avancé) et Timer B en event-count
    (`video.c:3649`) — avec un cas d'auto-test Glue dédié (détection + contre-épreuve).
  - `videoCounter()` ignorait `BORDERMASK_LEFT_OFF_2_STE`/`_MED` (+20 o, `video.c:1514-1517`) :
    la ligne valait 180 o pour l'accumulation inter-lignes mais 160 pour l'offset intra-ligne,
    et le gel de fin de ligne tombait 40 cycles trop tôt.
  - Fenêtre verticale plus COURTE que `curAH_` (`VO_BOTTOM_SHORT_50`, −29 lignes) : le compteur
    avançait sur les lignes non affichées. Borné dans `glueLineBytes` plutôt que dans la boucle
    de commit, pour ne pas toucher à la cadence de capture `lineSnap_`.
- **Verrou `NEOST_LINELEN` à sémantique inversée** : `Machine` lit la VALEUR (défaut ON, `0` =
  OFF), les 3 sites `Shifter` testaient la seule PRÉSENCE de la variable — `NEOST_LINELEN=0`
  désactivait donc une moitié et ACTIVAIT l'autre, et l'A/B documenté mesurait un hybride
  jamais validé. Lecture unifiée (`envFlag`), défaut de chaque site INCHANGÉ (c'est l'hybride
  validé au pixel), docs corrigées.
- **FPU (68881)** : infini GÉNÉRÉ empaqueté avec la mantisse `$8000…` au lieu de la forme
  canonique 0 (`floatx80_default_infinity_low`) → deux motifs binaires différents pour +∞ selon
  qu'il est chargé ou calculé (`INF_SIG` séparé d'`INF_LOW`) ; `FGETEXP` d'un NaN rendait
  l'opérande BRUT, sans quiéter le SNaN ni lever `FPSR.SNAN` (délégué à `propagateNaN1`, comme
  `FGETMAN`) ; `FMOD` empruntait le court-circuit de `FREM` sur `expDiff < 0`, sautant arrondi
  de précision et `UNFL` (`softfloat.c:3048` vs `2941`).
- **Blitter** : les accès bus CPU étaient datés dans l'horloge du CŒUR alors que les fenêtres
  du blitter sont armées dans celle de l'ORDONNANCEUR — 40 cycles d'écart (les cycles de
  `Moira::reset()` avant l'ancrage de la 1ʳᵉ trame), donc fenêtre PRE_START ratée et tranche
  reprogrammée trop tard. Datation unifiée sur `Scheduler::liveNow()`.
- **Kiosk (travail en cours de `main.cpp`)** : le gel de la configuration était définitivement
  rompu par un aller-retour F8 (la borne réécrivait `neost.cfg` avec la session du visiteur) —
  `g_kioskLaunched` distingue désormais l'invariant de DÉPLOIEMENT de l'état courant ;
  l'émulation joystick-clavier restait armée en revenant au bureau depuis une session lancée en
  `--kiosk` (capture de lambda évaluée après `g_kbdJoy = g_kiosk`), avalant flèches et Ctrl
  droit sans rien afficher ; la fenêtre était replacée en (0,0) faute de géométrie fenêtrée
  jamais observée (drapeau `g_winGeomValid` + centrage sur la zone de travail du moniteur).
- **MIDI** : la file de bouclage OUT→IN croissait sans borne (~11 Mo/heure pour un séquenceur
  qui n'a aucune raison de lire MIDI IN, recopiée dans chaque save-state, `RDRF` collé donc IRQ
  ACIA permanente sous RIE). Bornée à la profondeur physique d'un 6850 (RDR + registre à
  décalage), ce qui modélise en prime l'overrun.
- **UB** : `mwData_ << 16` débordait un `int` signé dès que le bit 15 de `$FF8922` était posé
  (atteignable par du code invité, sans save-state) → arithmétique non signée.

## Audit Hatari, 6ᵉ passe : chasse avant release (2026-07-12)

*Récit déplacé de `docs/HATARI_DIVERGENCES.md` le 2026-11-12, quand l'inventaire a été rangé
par sous-système. Les statuts et les `fichier:ligne` sont ceux de l'époque ; l'état courant de
chaque écart est dans l'inventaire.*

Audit ciblé des composants MODIFIÉS depuis la 5ᵉ passe (Ikbd, Mfp, DmaSound, ACSI,
MidiAcia, Fpu, Shifter) contre `extern/hatari/src`. **Corrigés dans la foulée** :

- **ACSI statut DMA inversé dans `writeAcsi`** (jumeau du bug d'`acsiDmaTransfer` corrigé
  au hunt précédent) : bit0 de $FF8606 rapportait « erreur » après chaque octet de
  commande accepté, y compris juste après un transfert réussi → `Fdc.cpp` (H1).
- **IKBD $0D** : le feu du joystick 1 compte désormais comme bouton droit quand la souris
  est active (même ligne physique, cf. `IKBD_DuplicateMouseFireButtons`) → `Ikbd.cpp` (M1).
- **FSCALE** : n extrait de l'étendu, exact jusqu'à ±131071 puis saturation −$6001/$E000
  (port exact de `floatx80_scale` ; l'ancien clamp ±32768 faussait la bande étroite
  |n| ∈ (32768, 131071]) → `Fpu.cpp` (M2).
- **±inf décodé S/D** : mantisse 0 (`floatx80_default_infinity_low`, forme canonique
  68881) au lieu de bit 63 posé → `Fpu.cpp` (M4).

**Ouvertes (basses, consignées sans correction)** :

⚠ Numérotation par **SÉVÉRITÉ** (`M` moyenne, `B` basse), indépendante des identifiants par
sous-système du tableau des priorités — cf. l'avertissement en tête de celui-ci. Le `B4`
ci-dessous est un point **Ikbd** ; le `BL4` du tableau des priorités est le Blitter.

| # | Où | Divergence |
|---|----|------------|
| M3 ✅ | `SoftFloatX80.hpp:189-197` | **CORRIGÉ 2026-07-31 (`7a9e03b`)** — `normalizeSubnormal` passé en convention 68881 (`−sc`, bit entier EXPLICITE) : c'est la branche `#ifdef SOFTFLOAT_68K` de `softfloat.c:1061-1065` qu'il fallait porter, pas celle du x87. Supprime le ×2 systématique sur FADD/FSUB/FMUL/FDIV/FSQRT/FREM/FMOD/FGETEXP/FGETMAN/FSCALE. Vérifié par fuzz différentiel contre `softfloat.c` d'Hatari : **0 écart** (plusieurs milliers avant). |
| B1 | `Ikbd.cpp` flush $80,$01 | avale l'octet « en vol » (Hatari : l'octet tiré vers TDR/TSR survit). |
| B2 | `Ikbd.cpp` bootRom | ne remet pas `mDeltaX_/Y_` (Hatari : Delta remis à 0). |
| B4 | `Ikbd.cpp` master reset TIE | Hatari force SR=TDRE immédiatement ; NeoST à l'échéance TX. |
| B6 ✅ | `Fdc.cpp` DMA ACSI hors plage | Statut READ ERROR et drapeau DMA corrigés sans modifier le sense disque. Clause ROM WRITE non applicable aux configurations supportées : RAM ≤4 Mo, masque DMA $3FFFFE. Sonde MMIO ST/STE/MegaSTE : 12 contrôles ASan/UBSan. |
| B7 | `Acsi.cpp` `dmaWrite_` | remis à false à chaque commande ; Hatari le fait persister jusqu'au transfert (refus de sens contradictoire). |
| B8 | `Fdc.cpp`/`Acsi.cpp` | sans image ACSI, Hatari ignore l'octet ($FF8604=0) ; NeoST pose status=2 (probe TOS identique). |
| B9 ✅ | `MidiAcia.hpp:84-101` | **CORRIGÉ 2026-07-31 (`e499eba`)** — `MidiAcia::reset()` ajouté et appelé par les resets CHAUD et FROID de `Machine`, comme `reset.c:111` (`ACIA_Reset`) + `:124` (`Midi_Reset`). |
| B10 | `DmaSound.cpp` $FF8922 | octet compagnon : Hatari lit 0 (réécrit à chaque shift) ; NeoST combine avec le dernier mot latché. |
| B11 | `Fpu.cpp` SNaN double | NeoST livre SNAN (plus fidèle au 68881 réel) ; Hatari lève OPERR à la conversion — assumé façon SC2. |
| B14 | `Shifter.cpp` | capture `lineSnap_`/comptage palette actifs en mono (Hatari : skip hi-res) — surcoût pur, rendu inchangé. |
| B15 ✅ | `Shifter.hpp` (`kVideoAddrMask`), `VideoCounter.cpp`, `Shifter.cpp` | **CORRIGÉ 2026-10-20** — compteur vidéo replié sur 22 bits (`kVideoAddrMask` = $3FFFFF, ST/Mega ST/STE/Mega STE, = `Video_GetAddrMask`/`DMA_MaskAddressHigh` $3F d'Hatari) à l'avance de ligne (`endVideoLine`), au restart, en lecture/écriture `$FF8205/07/09`, à la capture par ligne et sur chaque mot fetché (`decodeLineIndices`/`decodeWindowIndices`). glue-selftest « b15 ». |

Divergences **assumées** confirmées cette passe : symlinks suivis dans un montage GEMDOS
(même modèle de confiance que Hatari) ; VME/FPU MegaSTE « not found » correct.

## Chasses aux bugs avant release, trois passes (2026-07-12)

*Trois récits retirés de `docs/IMPLEMENTED.md` « Passes d'audit et chasses aux bugs » le 2027-01-01 (section
supprimée : histoire datée). La 6ᵉ passe ci-dessus n'en porte que l'ACSI, l'IKBD `$0D`, FSCALE et ±inf. Trois
passages périmés n'ont pas été repris : le contenu propriétaire « en attente », les « bloquants juridiques »
(LICENSE posée, médias privés hors dépôt) et les « différés (TODO § FPU) » (décimal empaqueté fait le 2026-10-18).
Texte d'origine, de la plus récente à la plus ancienne.*

- **Bug hunt pré-release, 3ᵉ passe (2026-07-12, 5 agents parallèles) — suite complète verte** :
  - **Chargeurs de fichiers (P0, 5 crashs reproduits puis corrigés)** : sous Linux,
    `tellg()` sur un RÉPERTOIRE renvoie 2⁶³−1 (pas −1) → la garde `n <= 0` de
    `loadTos`/`loadImage`/`loadStateFile` laissait passer un `resize` de ~9 Eo
    (`bad_alloc` → abort). Bornes hautes ajoutées (ROM 1 Mo = fenêtre $E00000,
    disquette 8 Mo, état 64 Mo, sur le modèle de `loadCart` déjà correct) ;
    `--frames` négatif clampé (le `reserve` de `--sound-dump` explosait). Les
    parseurs de CONTENU (STX/MSA/DIM/ST, cfg, CLI) re-fuzzés : 130+ cas, zéro crash.
  - **Save-states v5 (P0/P1)** : **CRC32 du payload** dans l'en-tête, vérifié AVANT
    toute mutation (la seule troncature était couverte — un fichier corrompu de la
    bonne longueur mutait la machine sans rollback) ; rollback aussi sur EXCEPTION
    (`bad_alloc` à mi-restauration) ; **invariants vérifiés au load** (`ar.check`) :
    `fifoSize_`∈[0,16], `driveSel_`∈{−1,0,1}, `bufPos_ ≤ buf_ == bufTiming_`,
    `byteCount_`/`dataLen_`/`target_` ACSI, anneau `cap_` = kCapSize, `lineSnap_` ==
    `lineSnapLen_`×256 — un `.state` forgé déclenchait des écritures hors tas
    contrôlées (Shifter/DmaSound/FDC/ACSI). Message explicite sur version d'état
    obsolète.
  - **Déterminisme byte-exact restauré** : `podVec` sérialisait le PADDING non
    initialisé des structs `SyncWrite`/`GlueLine`/`ColorWrite`/`DmaEvent`/`RegEvent`
    (2-5 octets/élément, `--save-state-test` divergait sur des octets morts) →
    nouveau `StateArchive::objVec` champ-par-champ ; diagnostic `NEOST_STATE_MAP=1`
    (offset de chaque puce dans le flux) et offset de divergence du test relatif au
    payload.
  - **ACSI (P1)** : statut DMA INVERSÉ dans `writeAcsi` (jumeau du bug corrigé en
    2ᵉ passe dans `acsiDmaTransfer`) — bit0 de $FF8606 rapportait « erreur » après
    chaque octet de commande accepté, écrasant le statut correct juste après un
    transfert réussi.
  - **IKBD** : l'interrogation `$0D` compte le feu du joystick 1 comme bouton droit
    quand la souris est active (`IKBD_DuplicateMouseFireButtons`, jeux Big Run…).
  - **FPU 68881** : FSCALE extrait n de l'ÉTENDU (exact jusqu'à ±131071 puis
    saturation −$6001/$E000, port exact `floatx80_scale` — le clamp ±32768 faussait
    la bande étroite au-delà) ; ±inf décodé S/D avec mantisse 0 (forme canonique).
  - **Hygiène** : `*.state` ignoré (F5 écrit à la racine), `a.out` dé-traqué.
    Divergences basses restantes consignées → `docs/HATARI_DIVERGENCES.md`, numéros suffixés « (6ᵉ p.) ».
  - **Release** : **LICENSE GPLv3** à la racine (texte canonique gnu.org, choix
    utilisateur — compatible avec le portage Hatari GPLv2+) + section Licence/crédits
    dans le README (Moira MIT, imgui, miniaudio, EmuTOS) ; `extern/capsimg`
    (licence SPS non-commerciale, non compilé) dé-traqué et ignoré ;
    `deploy-web.yml` réparé (étape Musashi fantôme retirée — le job échouait à
    chaque push depuis le retrait du cœur Musashi).
- **Bug hunt pré-release, 2ᵉ passe (2026-07-12, 5 agents + sanitizers) — 24 correctifs, suite verte** :
  - **Validation dynamique** : build ASan+UBSan (`build-asan/`) — selftests, boots ST/STE/MegaSTE,
    nocooper 6800 trames, déterminisme save-state et **72 mutants de fuzz** des chargeurs
    d'images (byte-flips/troncatures/en-têtes saturés, seed fixe) : **zéro rapport sanitizer**.
  - **Audio hôte (P1)** : la chaîne DMA/LMC1992 est GATÉE sur le modèle courant
    (`Audio::setDmaGate`) — sur ST/Mega ST le gain de rattrapage LMC (×2, compensation du
    ½-YM STE) doublait le YM (clipping) et l'état microwire d'une session STE colorait le ST
    après reconfigure (aussi corrigé : `dmasnd.reset(cold)` dans `reconfigure`). Le headless
    avait déjà la garde → GUI et `--sound-dump` de nouveau représentatifs l'un de l'autre.
    P2 : sink DriveSound armé seulement si la sortie audio existe (sinon accumulation non
    bornée de sons miniaudio jamais drainés), volume maître en RAMPE par bloc (clic au mute),
    reprise auto d'un périphérique audio arrêté (~1 tentative/s).
  - **GEMDOS HD (P1)** : `Fsfirst("C:\")` scannait le dossier hôte PARENT du montage (sortie
    du bac à sable + entrée DTA fantôme) — port de `fsfirst_dirname` (racine → EFILNF comme
    TOS). P2 : `Dfree` lit l'espace RÉEL du disque hôte (statvfs, bornes TOS conservées) ;
    `{`/`}` ne sont plus mutilés par host2atari (fichier listé mais inouvrable) ; `Fwrite`
    taille négative → ERANGE ; plafond DTA aligné (16 384).
  - **IKBD (P1)** : Δ souris LATCHÉ au VBL pour les handlers 6301 custom (Froggies,
    Dragonnels — l'accumulation en cours était lue puis effacée : menu souris mou/mort selon
    la phase d'injection hôte). P2 : `$0A` pas 0 stocké brut (== 6301), `$0D` rapporte l'état
    de bouton VIVANT, reset logiciel `$80,$01` ne purge plus le RDR de l'ACIA (côté 6301
    seul, comme IKBD_Boot_ROM), drain relatif borné 256 (16 tronquait les gros Δ).
  - **FPU 68881** : FSCALE ré-écrit (l'`int(trunc(±1e12))` était de l'UB et le clamp ±16383
    perdait les résultats dénormalisables — port de l'arithmétique d'exposant de
    `floatx80_scale`) ; FCMP/FTST portent `floatx80_cmp` (Z **et** N pour −0/−∞, SNaN →
    FPSR.SNAN) ; FMOVE/FABS/FNEG quiètent un NaN (propagateNaNOneArg) ; formats S/D décodés
    BIT À BIT (l'hôte quiétait les SNaN et perdait le payload) ; FMOVEM contrôle masque
    vide = FPIAR (quirk 68881) ; exceptions d'encodeFmt livrables en fin de drain CIR.
  - **Release-readiness** : `--version` (GUI + headless, version CMake), titre de fenêtre
    versionné, README corrigé (Moira vendorisé ≠ sous-module, builds EmuTOS 256 Ko
    documentés), `.gitignore` couvre `build-*/` et `a.out`, gating audio GUI == headless.
- **Bug hunt pré-release (2026-07-12, 5 agents d'audit) — 27 correctifs, tous étalons verts** :
  - **Save-states durcis (P0/P1)** : bornes `vec`/`podVec` vérifiées AVANT `resize` (un préfixe
    corrompu 0xFFFFFFFF allouait 4 Go → terminate) ; en-tête **v4** avec empreinte
    machine/RAM/TOS et REFUS du chargement croisé (ST↔STE = machine hybride) ; **rollback**
    sur fichier tronqué (l'état de session est figé puis rejoué — plus de machine à moitié
    restaurée) ; écriture **atomique** (tmp+rename) ; champs manquants sérialisés : `cpuBias`
    (bascule 8/16 MHz Mega STE — sans lui le domaine d'horloge bus divergeait au load),
    `vblPending`/`hblPending` + broches IPL opt-in, `Glue::memConfig_` ($FF8001, lu en live
    par le MMU), densité FDC recalculée au load, carte de bus-errors invalidée (`fpu.present`
    restauré contournait `setFpuPresent`). Déterminisme re-validé STE **et** Mega STE.
  - **Crashs (P0)** : débordement de pile `idx[960]` de `renderGlueFrame` (ligne med à
    DE_end=512 → 1040 octets ; buffer 1072 + clamp) ; `mons[-1]` sur `--kiosk-monitor` négatif ;
    `filesystem_error` non rattrapée des scans disquettes récursifs (dossier illisible —
    `skip_permission_denied` + `increment(ec)`, le scan fenêtré tournait à CHAQUE frame) ;
    overlay `.wd1772` plus court que son secteur STX (lecture heap hors bornes livrée au
    guest) ; gardes `tellg()<=0` (loadImage/loadTos) ; table timing STX rév. 0 débordée
    (secteur 1024 o) ; READ ADDRESS/RNF et READ TRACK sur tampon vide (UB vector) ; division
    par zéro `cyclesPerRev` (STX malformée) ; hex viewer sans clamp haut.
  - **Comportement (P1)** : **inversion `dmaError_` ACSI** — une erreur DMA était rapportée
    après chaque transfert RÉUSSI (`!acsi_.dmaError()` ; bit0 $8606 = parité
    `FDC_SetDMAStatus`) + contrôle de plage RAM porté (hdc.c) ; reset DMA (bit 8 $8606) purge
    le STATUT ACSI seul, le paquet en vol continue (`HDC_ResetCommandStatus`) ; base vidéo
    **$FF8201 masquée 0x3F** comme le compteur (Hatari video.c:5116-5117, `DMA_MaskAddressHigh` — le rendu pouvait
    dispatcher la MMIO : consommation UDR MFP/INTRQ FDC, bus error déclenchée HORS CPU) ;
    **capture par-ligne au faisceau étendue aux trames « palette seule »** (`spec512Active_`,
    cf. seuil 1) → **ferme le résidu V2 assumé de No Cooper écran principal : 891 px → 0 px
    vs oracle** (référence de l'étalon promue `ref_kind: hatari`) ; touches hôte F5/F7 (+F9/F10
    kiosk) ne fuient plus vers l'IKBD (le jeu recevait F5 pendant que l'état était écrasé) ;
    `stepInstruction` dispatche les événements en mode bloc (le pas-à-pas ne servait JAMAIS
    HBL/VBL/timers) ; `Scheduler::runTo` déclenche en ordre **chronologique** (l'énum ne sert
    plus que de tie-break — un HBL dû 200 cyc avant Timer A partait après) ; `setCore` no-op si
    cœur inchangé (les breakpoints du débogueur survivaient pas au reconfigure) ; garde-fou
    `onFdcEvent` reprogramme à `REFRESH_INDEX` (livelock) ; MSA bornes Hatari (spt ≤ 56).
  - **Mineur (P2)** : resets complétés (biquads gauche DmaSound, `serialBaud_` MFP) ; RDR MIDI
    amorcé à 1 (midi.c:116) ; montage disquette/ROM échoué non persisté dans `neost.cfg` (une
    image corrompue était retentée à chaque boot) ; `exeDir` résolu via `/proc/self/exe` /
    `_NSGetExecutablePath` (lancé via PATH, la config s'écrivait dans `../` du cwd) ; sorties
    headless bruyantes en échec (`--screenshot`/`--dump-at`/`--sound-dump`… → stderr + exit≠0) ;
    SR restauré après `--bus-selftest`.
  - Consigné sans correction (divergences volontaires / hors périmètre) : SCC RR9 (NeoST suit
    la datasheet, Hatari rend WR9), $FF8E07 (bug copier-coller Hatari), purge des pendings SCU
    à l'accès des masques (modèle « sources vivantes »). Les handles GEMDOS HD
    sont inclus depuis v48 (2026-10-19).

## Étalon V2 « nocooper » rapatrié et intégré (2026-07-08)

*Entrée retirée de `docs/IMPLEMENTED.md` « Frontend & outillage » le 2027-01-01 : l'écart V2 de 891 px est fermé
(0 px, référence promue `ref_kind: hatari`, cf. la chasse du 2026-07-12 ci-dessus) et la suite ne compte plus
« 9 + selftest ». Texte d'origine.*

- **Étalon V2 « nocooper » rapatrié et intégré (2026-07-08)** : No Cooper (1984, freeware —
  archive Fujiology) dans `disks/etalons/nocooper.msa`, entrée `etalons.json` avec fetch auto
  (ZIP membre) et **pilotage daté** (`keys_at` : espace tenue vbl 900 — support ajouté à
  `run_etalons.py`). L'écran principal (~trame 6800) ouvre les bordures G/D en **MED-RES**
  (cas d'école `Video_WriteToGlueRes`, chantier V2) : la CIBLE oracle est archivée
  (`tests/reference/nocooper_oracle.png`, Hatari WS3, alignement frame 6788 ↔ NeoST 6800) ;
  la référence courante (`--update-ref`) capture l'état NeoST = non-régression, écart V2
  assumé **891 px** (crop actif — chiffre de départ du chantier). Suite étalons : 9 + selftest,
  TOUS OK.

## Audit Hatari, 5ᵉ passe : statuts remis en phase, chantiers Super Hang-On et Rick Dangerous (2026-07-07, complétée le 2026-07-08)

*Récit déplacé de `docs/HATARI_DIVERGENCES.md` le 2026-11-12, quand l'inventaire a été rangé
par sous-système. Les statuts et les `fichier:ligne` sont ceux de l'époque ; l'état courant de
chaque écart est dans l'inventaire.*

**⟳ Rafraîchissement (5ᵉ passe, 2026-07-07, 4 agents — § en fin de document).** Beaucoup de
statuts ci-dessous ont bougé depuis : le commit `bc15a67` (2026-07-03, titre trompeur « STOP
handling ») contient l'INTÉGRALITÉ du bug hunt 39-findings — **M1 (fronts GPIP), Timer B evt=0,
$FF8264, VoidRead 0x00, read32 void, trou MMU STF, bruit ≥/250 kHz, `mode_ &0x8f` sont CORRIGÉS** ;
**D4, BL-MST, cartouche 0xFF, bits SR MIDI sont des FAUX POSITIFS** (Hatari fait pareil) ; V3 est
**partiellement résolu** (restart compteur porté ; CLOS le 2026-09-01). Nouvelles entrées : **S4 table DAC YM**
(défaut Hatari = table mesurée, NeoST = modèle — corrigé le 2026-07-07), **hybride WS1/WS3**
(tranché WS3 le 2026-07-08, `VideoGlue.hpp:65-147`) et, à l'époque,
troncature MFP→CPU sans reste (**portée depuis le 2026-08-14**). La 5ᵉ passe fait foi en cas
de contradiction avec les sections historiques.

**5ᵉ passe — rafraîchissement complet des statuts (2026-07-07, 4 agents)**

**Contexte.** Passe déclenchée après l'audit blitter du même jour : (1) mettre tous les statuts
en phase avec le code réel (le commit `bc15a67` du 2026-07-03, au titre trompeur « fix(cpu):
improve STOP handling », contient EN RÉALITÉ l'intégralité du bug hunt 39-findings : 23 fichiers,
+750/−193 — `seedResetVectors`, `gpipSetLine`, Timer B evt=0, `Fdc::reset(bool)`, `Shifter::reset`,
`Ikbd::bootRom`, `$FFFC01/03` void, `peek8/16`, `busFaultN` par banque, DmaSound wrap 2²⁴,
etc.) ; (2) préparer les deux chantiers suivants : **lignes raster transitoires de Super Hang-On**
(in-game) et **son YM « différent » en STE** (Rick Dangerous). 4 agents : vidéo/raster (priorité),
MFP, périphériques (FDC/son-statuts/bus/SCC/ACIA), son approfondi (cœur YM + chemin de rendu).

**Statuts corrigés par cette passe (le détail ↑ dans les sections historiques est PÉRIMÉ)**

**Passés à ✅ corrigé (tous dans `bc15a67` sauf mention) :**
- **M1 fronts GPIP** — `gpipSetLine`/`gpipUpdateInterrupt` (`Mfp.hpp:547-560`, `Mfp.cpp:1101-1116`)
  = port exact de `MFP_GPIP_Set_Line_Input`/`_Update_Interrupt` (mfp.c:1143-1219) : DDR=entrée,
  GPIP^AER, front actif si `GPIP_new == AER`. Appelants convertis : Ikbd.cpp:1226-1227, MidiAcia.cpp:248-249
  (wire-OR ACIA ≙ `MFP_Main_Compute_GPIP_LINE_ACIA`), Fdc.cpp:1100, Blitter.cpp:285/415.
  L'écriture AER re-déclenche les fronts (Mfp.cpp:426-429 ≙ mfp.c:2787-2790).
  *Complément rapatrié de `docs/HATARI_DIVERGENCES.md` § 1 (entrée refermée [M1] « Fronts des lignes GPIP »,
  moyenne, `bc15a67`, 2026-07-03) le 2027-01-01 :* tous les appelants passent par cette machine de fronts
  centralisée — IKBD et MIDI en OU câblé, FDC (`Mfp::setFdcLine`), blitter. GPIP0 BUSY y passe depuis le
  2026-10-19 (`Mfp::setBusyLine`) ; XSINT respecte DDR7 ; GPIP7 composé (XSINT et bouton Multiface) détecte son
  front après le calcul complet du niveau (2026-10-19, plus d'IRQ parasite sous un bouton tenu).
- **Timer B event-count** — wrap uint8 0→255, garde `tbCounter_==0` supprimée (`Mfp.cpp:834-850`
  = `MFP_TimerB_EventCount` mfp.c:1297-1320), antidatage `firingDue()`.
- **FDC INTRQ** — plus de `raise(SRC_FDC)` doublé : `setFdcLine` seul (Fdc.cpp:1100).
- **$FF8264 STE** — relit la valeur brute écrite (`Shifter.cpp:1305` en lecture, `:1397-1399` à l'écriture ≙
  `Video_HorScroll_Read_8264`).
- **VoidRead 0x00 vs 0xFF** — l'entrée était mal cadrée : Hatari n'utilise `VoidRead_00` QUE sur
  `$FF820B/$FF8262-63/$FF8266-7F` STE (ioMemTabSTE.c:98,121,124) ; NeoST rend 0x00 exactement là
  (`Shifter.cpp:1317-1320`), 0xFF ailleurs — couverture exacte (commit 88ec84a).
- **read32/zone RAM void** — mécanisme `cpuDb` (`Bus.cpp:385-387`) ≙ `VoidMem_wget/lget` (la zone
  vide rend la dernière valeur du bus), latch `Cpu68k.cpp:496-499`.
- **Trou MMU STF bank 128K/2048K** — ⚠ l'entrée précédente (« commit 6df9432 ») était
  FAUSSE : ce hash n'existe pas et aucune révision de `Bus.cpp` n'a jamais porté le trou —
  seuls `mmuXlatSTF/STE` + `ConfToBank` l'étaient. RÉELLEMENT porté le 2026-08-13 (3ᵉ
  passe de bug hunt) : `mmuTranslate` rend void `$40000-$7FFFF` quand bank0 = 128 Ko et
  bank1 = 2 Mo (≙ `memory_map_Standard_RAM`, cpu/memory.c — quirk mesuré sur STF).
- **Son : bruit ≥/250 kHz** (incrément 125 kHz, comparaison 250 kHz, plancher per=1 retiré —
  `YM2149.cpp:187-190,248-258` = sound.c:1050-1058) et `mode_ &= 0x8F` (`DmaSound.cpp:589`, remplacé le 2026-11-11 par `0x83`, grade B, cf. § Son).
- **Filtre « écriture redondante » freq/res** — PRÉSENT (`recordSyncWrite`, `VideoGlue.cpp:278-361`,
  persistant inter-trames ≙ `ShifterFrame.Freq/Res`) — l'entrée « absent » de la 2ᵉ passe est fausse.
- **V3 partiel : restart du compteur vidéo PORTÉ** (2026-07-02) — `restartVideoCounter`
  (`VideoCounter.cpp:177-180`, consommé au `beginFrame` `Shifter.cpp:302-304`) + événement `VC_RESTART`
  (`Machine.cpp:385-389,454-461`, ligne 310/260 cycle 56 STF / 60 STE, check freq live) ≙
  `Video_RestartVideoCounter` + HBL intermédiaire video.c:3262-3286.

**Reclassés FAUX POSITIFS (Hatari fait pareil — NE PAS « corriger ») :**
- **D4 6268/6250** — le `FDC_TRACK_BYTES_STANDARD` actif d'Hatari vaut 6268 (formule 6250 commentée).
- **BL-MST** — `IoMem_FixVoidAccessForMegaST` (ioMem.c:172-196) dé-faute `$FF8A3E/3F` sur Mega ST
  AUSSI : la carte de fautes NeoST est identique. Le résidu valeur/latch est **résolu** : `$3E/$3F`
  lisent 0xFF (`Blitter.cpp:134`) et les écritures y sont ignorées (`Blitter.cpp:159`), comme
  `IoMem_VoidRead`/`IoMem_VoidWrite`.
- **Cartouche vide 0xFF** — Hatari `memset 0xFF` (cart.c:117) = NeoST.
- **MIDI bits SR (OVRN/DCD/CTS/FE/PE)** — midi.c:39-41 ne les modélise pas non plus : parité exacte
  avec l'oracle.

**Divergences OUVERTES à jour (par sous-système, sévérité décroissante)**

**Vidéo/Glue** — cœur STF = très élevée (glue-selftest 19/0, datations read −6 / write +2 / align
−25 actives par défaut et validées Cuddly 250/250, EL 40/40, spec512 10/10) :
- **[moyenne, systémique] Hybride WS1/WS3 ✅ TRANCHÉ : WS3 complet (2026-07-08)** — NeoST adopte
  le wakestate par défaut de l'oracle (`VIDEO_TIMING_DEFAULT = WS3`, video.c:624), qui partage
  avec le STE l'IRQ HBL à cpl. Implémentation (cf. `glue::` dans `VideoGlue.hpp`) : positions
  horizontales Glue **+1** (`kWsInc`, fenêtres de tricks + DE stockés + Remove*_Pos 503 + HSync
  −49/−9 + canal Hbl_Pos 512/508/224), **IRQ HBL à cpl** (`kHblOff` défaut 0), VBL 64 (déjà bon).
  Séparation clef découverte dans le code Hatari : `Video_CalculateAddress` (compteur $FF8205+),
  `spec512.c` et la copie écran utilisent les constantes **FIXES** `LINE_START/END_CYCLE_*`
  (video.h:91-95), HORS table wakestate — les ancres de rendu NeoST (56/376) restent donc fixes,
  les DE stockés (table WS) sont re-normalisés −inc au rendu, et les datations read −6 / write +2 /
  spec512 −25 sont **inchangées** (fidèles-théoriques, WS-indépendantes — aucune recalibration
  nécessaire). Idem Timer B par défaut (`Video_TimerB_GetDefaultPos` = constantes fixes → 400).
  `NEOST_WS=1..4` pour A/B (WS1 remet HBL cpl−4 + VBL 60). **Validé** : glue-selftest 19/19
  (stimulus LEFT_OFF ajusté @8 — l'ancien @6, 4 cyc d'écart impossible sur HW, retombait
  fidèlement dans la fenêtre de restauration WS3), étalons TOUS OK, boot STF 50 Hz tos102fr
  **0 px** vs oracle, menu Cuddly **pixel-identique à la baseline HEAD** (190/250 trames à 0 px
  vs oracle sur les mêmes trames — les 60 restantes = phase d'animation des drapeaux due à la
  latence de la touche fifo côté oracle, identique baseline), flicker spec512 inchangé (résidu
  838→839 préexistant, invariant WS), son STE : cloche bit-identique, fetch FIFO déplacé de
  +4 cyc avec le HBL (0,003 % de l'étalon DMA — voulu). Le terrain est prêt pour V1/V2 (les
  valeurs de la branche STE d'Hatari se porteront telles quelles).
- **[moyenne] V1 branche STE Glue ✅ PORTÉ (2026-07-08)** — table STE dans `glue::Timing`
  (Preload_Start 0/36/40 : le GST MCU teste les positions de PRELOAD du MMU ; Line_Set_Pal 56,
  HSync −52/−12, Remove 500, HBL à cpl, inc=0 — pas de wakestate) + phase 1 STE de
  `updateGlueState` (video.c:2444-2651) : fenêtres preload, restauration LEFT_OFF stricte `<` 4
  avec variante **LEFT_OFF_2_STE** pile à 4 (+20 octets, DE_start 16, écran −8 px,
  `BORDERBYTES_LEFT_2_STE`), ligne NO_DE freq dans (36,40], latch res **sans** le −1 STF
  (video.c:2224 « not the case for the STE GST MCU »). Phases 2/3 communes (elles lisent la
  table machine). **Validé** : selftest 22/22 sur STE (3 cas LEFT_OFF_2_STE ajoutés), étalons
  TOUS OK, chemin ST strictement inchangé (Cuddly-ST 0 px vs oracle) ; le menu Cuddly sur
  NeoST-STE **casse désormais comme le vrai STE** — couleurs faussées/hachures/scroller
  corrompu, **196/250 trames pixel-identiques à l'oracle Hatari-STE** (Δ=−10, zone mur+robot ;
  le reste = glissements de phase du clignotement bistable de la casse, sensible au cycle exact
  de la touche fifo — la « contrepartie » documentée du 2026-07-03 est résorbée : NeoST-STE
  n'est plus « trop propre »).
  **[moyenne] V2 tricks résolution ✅ PORTÉ (cœur, 2026-07-08)** — `updateGlueRes`
  (`VideoGlue.cpp`) = port de `Video_WriteToGlueRes` (video.c:1637-1753) : **overscan MED-RES**
  (LEFT_OFF + med@20/28/36 → `OVERSCAN_MED_RES` + champ décalage source bits 20-23 ; hi→med ≤20
  → `LEFT_OFF_MED` +26 o ; variante STE `LEFT_OFF_2_STE_MED` +20 o/−16 px), **stab med**
  (hi/med/lo@16 → retrait gauche low propre) et **scrolls « hardware » droite 13/9/5/1 px**
  (les deux familles de fenêtres, lo ≤32 après hi/med et lo ≤40 après hi/lo/med). Rendu
  **multi-résolution PAR LIGNE** (port `Video_StoreResolution`) : lignes med décodées en
  2 plans (2 px/cyc) au sein d'une trame basse rés, base de décodage décalée de (2−champ)
  OCTETS (⚠ pas en pixels : stride 186 ≢ 0 mod 4 → l'appariement des mots de plans dépend de
  l'origine octet), émission = MOYENNE des 2 px med par colonne (même réduction que l'oracle
  2×, les DEUX phases vérifiées), calage émission −4 px med (1er mot med 2 cyc après DE_start).
  **VALIDÉ : écran greetings No Cooper 0 px vs oracle Hatari** (étalon `nocooper_greetings`,
  RÉFÉRENCÉ SUR L'ORACLE, max_diff 0 — chaque ligne : hi@0/lo@12/med@20 + 60/50@376/384 + stab
  hi/lo@444/456) ; selftest +4 scénarios V2 (31 ST / 34 STE) ; étalons TOUS OK, spectrum/Cuddly
  inchangés. L'écran principal (`nocooper`) : nappe/logo/bordures déjà 0 px, texte scrollé 2 px/
  trame à phase de touche près — l'« écart 891 px » d'hier était un artefact de phase (mesuré :
  0 px à sa phase). **Restent hors périmètre, documentés** : hardscroll 4 px plein écran de
  Paulo Simoes (med@84 → lo@92-104, ajuste le pointeur vidéo par ligne — étalon requis), hacks
  « TEMP » Closure/DOLB (reniflage PC/opcode chez Hatari — non portables tels quels), ~~alias
  $FF8261~~ (porté le 2026-10-20), rendu med 640 natif en trame mixte (buffer 416 : réduction ×2 documentée).
- **[basse→moyenne] Rendu par-ligne daté à la frontière d'instruction** : `renderLine(y)` part
  APRÈS l'instruction qui enjambe DE_end (376) — une écriture palette dans `[376, 376+carry)` est
  vue par la ligne y (Hatari : y+1). Intermittent par nature (cf. candidats SHO).
- **[basse] ✅ corrigé le 2026-07-12** — ~~Seuil spec512 `kSpec512Threshold=512`~~ : seuil
  ramené à 1 comme Hatari (`Shifter.cpp:108`, test `Shifter.cpp:662` ≙ spec512.c:140-143) ;
  plus de bascule de CHEMIN de rendu trame à trame.
- **[basse] `lineSnap_` seulement sur trames à écritures freq/res** — une trame sans trick mais
  en course avec le faisceau est relue en fin de trame (Hatari copie TOUJOURS par-ligne).
- **[basses]** ~~$FF8260 lu sans `|0xFC` sur ST (video.c:5281-5298)~~ ✅ 2026-07-09 (`Shifter::read8`) ; quirks E605/Tekila
  $FF8205/07/09 pendant DE : exceptions par opcodes FIXME/partielles d’Hatari,
  pas un défaut matériel démontré dans NeoST (audit 2026-10-19), port différé
  jusqu’à reproduction E605/Tekila. VBlank et remise à ON au VSYNC
  portés le 2026-10-18 (video.c:3443-3487) ; ~~attribution replayGlue à longueur fixe hors
  `NEOST_LINELEN_ATTR`~~ ✅ **verrou ON par défaut depuis le 2026-09-01** (V3 clos,
  `ShifterInternal.hpp:31` ; historique : verrou dédié OFF depuis A16 le 2026-08-27, segfault
  `--glue-selftest` corrigé le 2026-08-28) ;
  ~~CyclesPerVBL±4 si la dernière ligne change de freq~~ **RETIRÉ le 2026-08-25, faux positif
  prouvé** (cf. V3) ;
  STOP réveil granularité 2 cyc (Moira) vs quantum 4 (Hatari) → phase E-clock d'IACK mod 4.

**MFP** — chaîne IRQ/timers/GPIP quasi 1:1 (NeoST fait même le spurious $60 que Hatari laisse en
TODO) :
- **[✅ PORTÉ le 2026-09-02 — et l'entrée qui disait « RÉFUTÉ » était FAUSSE, cf. ⚠ ci-dessous]
  `MFP_UpdateTimers` avant tout accès registre du MFP.**
  ⚠ **CORRECTION D'UN VERDICT.** Une première rédaction de cette entrée, le matin même,
  concluait « correctif prescrit RÉFUTÉ À LA MESURE, ne pas re-tenter » : le port faisait
  passer l'étalon `mfp_poll` de 80 à 88 px contre l'oracle. **Ce verdict était un artefact** :
  il était mesuré AVANT la correction de l'échéance arrondie de `readTimerData` (le vrai
  défaut de cet étalon, corrigé le même jour). Une fois cette base saine, le port est
  **neutre sur `mfp_poll` — 0 px contre l'oracle** — et il n'y avait donc jamais eu de
  raison de le rejeter. Leçon : juger un correctif contre une référence elle-même fausse
  produit un verdict faux, et un verdict faux écrit dans l'inventaire coûte plus cher
  qu'une case vide.
  **Ce que le port corrige, et Hatari le nomme** (mfp.c:135, entrée du 2022/01/27) :
  « *fix the game Super Hang On, where `bclr #0,$fffffa0f` to clear Timer B ISR sometimes
  happens at the same time that Timer C expires, which used the wrong ISR value and gave
  **flickering raster colors*** ». Sans le dispatch, l'écriture qui acquitte l'ISR travaille
  sur un ISR qui n'inclut pas encore l'expiration concurrente : l'acquittement porte sur la
  mauvaise valeur, une interruption raster est perdue ou rejouée, et la ligne sort avec la
  palette de sa voisine — des bandes de couleur pleine largeur, à hauteur arbitraire, par
  intermittence. C'est le symptôme rapporté par l'utilisateur sur ce jeu.
  **Portée mesurée** : 125 890 accès registre sur 1,4 M (≈ 9 %) trouvent effectivement un
  timer échu à servir — le chemin travaille en permanence, seule sa conséquence visible est
  rare. Verrou d'A/B : `NEOST_MFP_UPDTIMERS=0`.
  **Ce qui reste vrai de l'ancienne rédaction** : le dispatch doit être CIBLÉ sur les
  sources `TIMER_*` et surtout pas un `syncTo` nu, qui réactiverait le modèle sync-driven
  réfuté (deadlock Enchanted Land).

- **Les DEUX autres pistes « Super Hang-On » d'Hatari, instruites le 2026-09-02.** Le nom
  du jeu apparaît QUATRE fois dans les sources d'Hatari ; après `MFP_UpdateTimers`, les
  trois restantes ont été lues et confrontées à NeoST :
  - ✅ **Délai de 4 cycles sur la montée d'IRQ** (mfp.c:107, 2013/03/01, « fix […] Super
    Hang On, Super Monaco GP, Bolo ») — **DÉJÀ PORTÉ** : `kIrqDelayToCpu`, `irqTime_` et
    la source `Scheduler::MFP_IRQ` armée à `irqTime_ + 4`, avec le cas « délai déjà
    écoulé » (≙ `MFP_ProcessIRQ`, verrou `NEOST_MFP_EXACT` bit1).
  - ✅ **Bit pending posé DEUX FOIS avant l'IACK** (video.c:320, 2013/05/03, « correct fix
    for Super Monaco GP, Super Hang On […] ») — **DÉJÀ CORRECT PAR CONSTRUCTION** : NeoST
    modélise HBL/VBL par des BOOLÉENS (`hblPending`/`vblPending`, `Cpu68k.cpp:58-59`,
    commentés « ≙ pendingInterrupts = 0 »), effacés à l'acquittement et lus comme un
    NIVEAU pour l'IPL. Poser le bit deux fois s'y confond donc naturellement en une seule
    interruption — ce qu'Hatari obtient par un code dédié.
  - ✅ **Cycles d'écriture dans `MFP_IRQ_Time`** (mfp.c:113, 2013/03/14, « properly fix
    Super Hang On ») — **MANQUAIT, porté le 2026-09-02**. Hatari date une écriture MMIO à
    `currcycle + 4` (`Cycles_GetInternalCycleOnWriteAccess`), « the number of cycles when
    the write will be **completed** ». NeoST datait ses IRQ nées d'une écriture registre à
    `liveNow()`, or sa propre convention veut que la fin d'accès soit à **+2** (Moira a
    déjà facturé le SYNC de tête — cf. `Cpu68k::cyclesIntoInstr`, convention que le
    Shifter applique déjà à ses écritures palette). Les IRQ étaient donc antidatées de
    2 cycles, et comme la visibilité CPU court depuis cet instant (`irqTime_ + 4`),
    l'exception partait 2 cycles trop tôt. Corrigé (`Mfp::writeEventTime`, 9 sites).
    ⚠ **Aucun effet pixel DÉMONTRÉ à la valeur juste** : sur Super Hang-On en jeu, `+0` et
    `+2` rendent la même image. Ce qui EST démontré, c'est que le chemin pilote bien
    l'émulation — `NEOST_MFP_WRITE_END=40` déplace 24 773 px sur la même trame. C'est donc
    un port de FIDÉLITÉ, adopté sur la lettre d'Hatari et non sur une image, et c'est dit
    ainsi. ⚠ `mfp_poll` ne peut pas juger ce point : son programme masque les IRQ
    (`SR=$2700`), il est donc insensible même à un décalage de 40 cycles.

- **[historique] ~~L'écart de latence IPR/ISR~~** Ce qui était écrit
  ici depuis le 2026-08-25 (« un timer expirant PENDANT l'instruction qui polle est vu en retard,
  jusqu'à 157 cycles ») décrivait un état dépassé. Confronté à l'oracle sur l'étalon `mfp_poll`,
  bâti exprès pour l'exhiber : **IPRA est IDENTIQUE à Hatari sur les 100 lignes**. Le modèle BLOC
  préempte déjà le timeslice CPU à chaque échéance de timer (`Scheduler::schedule` → `endSlice_`),
  et BL4/D3 ont fermé le reste ; il ne restait plus rien à rattraper.
  ⚠ **Caduc — le port est EN PLACE** (cf. l'entrée ✅ ci-dessus, `Mfp.cpp:63-70, 324, 418`) ;
  la consigne qui suit est conservée comme trace du verdict erroné du matin du 2026-09-02.
  ~~**Ne pas re-tenter le port.**~~ `MFP_UpdateTimers` (dispatch ciblé des sources `TIMER_*` en tête
  de `Mfp::read8`/`write8`, à l'horloge live) a été ÉCRIT et MESURÉ le 2026-09-02 : il ne ferme
  rien et **dégrade l'étalon de 80 à 88 px** (il fait recharger le timer avant la lecture de TADR,
  ajoutant une ligne divergente). Balayage de l'instant de dispatch sur ±12 cycles : aucun offset
  n'atteint 0 px, et le meilleur (−12) ne fait que reproduire l'image NON corrigée. Le patch a été
  retiré. La borne de 157 cycles reste vraie comme MÉTRIQUE de `Scheduler::timerMaxLate` (elle est
  un maximum sur toute la trace, boot compris), mais elle ne mesure aucun écart de rendu.
- **[moyenne ✅ corrigé le 2026-09-02] Compteur vivant des timers lu sur l'échéance ARRONDIE** —
  le VRAI résidu de cet étalon, et il n'était écrit nulle part. `readTimerData` reconstruisait le
  compteur depuis l'échéance vue par le `Scheduler`, qui n'en est que le **plafond entier**
  (`scheduleTimerAt` : `next = (nextSub + 255) >> 8`) : le reste était surestimé de presque un
  cycle CPU, et comme le compte est un `ceil` (≙ `MFP_CYCLE_TO_REG`, mfp.c:393), TADR sortait **un
  cran trop haut** chaque fois que le reste tombait sur un multiple du prescaler. Mesuré : 6 lignes
  sur 100 (période 19), **toutes NeoST = Hatari+1**, 80 px / 114816. Hatari ne peut pas avoir le
  défaut — son `InterruptHandlers[].Cycles` EST la valeur fractionnaire (unités internes CPU<<8,
  `CYCINT_SHIFT`) et `CycInt_FindCyclesRemaining` la soustrait telle quelle de l'horloge live.
  **Correctif** : partir de l'échéance SOUS-CYCLIQUE que NeoST tenait déjà (`Mfp::timerDueSub_`,
  8 bits de fraction, au save-state depuis v11) et ne lâcher la fraction qu'à la conversion
  CPU→MFP. Résultat : **0 px contre l'oracle**, les 100 octets IPRA ET les 100 octets TADR
  identiques ; `mfp_poll` promu `ref_kind: snapshot` → **`hatari`** (le corpus oracle de la CI
  passe de 7 à 8). Garde vérifiée par mutation : revenir au plafond entier rend 80 px.
  ⚠ `storeStoppedCounter` a reçu le MÊME changement par cohérence (chez Hatari les deux chemins
  sont le seul `MFP_ReadTimer_AB/CD`, avec `TimerIsStopping`) — mais **aucun test ne le couvre** :
  le muter seul laisse l'étalon vert. C'est un port raisonné, pas une correction mesurée.
- **[moyenne-basse] ✅ corrigé (2026-08-14)** — conversion MFP→CPU et grille périodique
  conservées en unités ×256 comme `cycInt` : Timer C 200 Hz = 40106,238 cycles sans
  perdre la fraction à chaque recharge. Échéances `timerDueSub_` incluses au save-state v11.
- ✅ **AER bit3 mid-ligne corrigé (2026-10-19)** : anciens fronts échus servis
  avant mutation, puis recalage immédiat sur le prochain front strictement futur
  de la ligne courante, sinon suivante (`Video_AddInterruptTimerB`). Grille Glue,
  masquage vertical et dates IRQ conservés. Vérifié par banc synthétique 50/60/mono ;
  cela ne vaut pas validation du jeu Seven Gates of Jambala.
- **[basses]** GPIP0 BUSY est désormais corrigé via `gpipSetLine`
  (2026-10-19) ; XSINT respecte déjà DDR7 dans le périmètre revérifié. RS232 CTS/DCD/RI
  `raise()` direct (volontaire, fixture) ; ✅ **élection chronologique par lot (`MFP_UpdateNeeded`) — portée le 2026-09-02, lot
  inter-callbacks fermé le 2026-09-03 (A42).** La règle d'Hatari : une ENTRÉE d'interruption ne déclenche pas l'élection,
  elle pose son bit et sa date et marque « à faire » ; l'élection a lieu plus tard, une
  fois toutes les entrées reçues, pour « choisir la date de la PLUS ANCIENNE »
  (mfp.c:1084-1087). C'est ce qui rend opérante la règle `Pending_Time <= Pending_Time_Min`
  de `MFP_InterruptRequest` — sans elle, une entrée plus RÉCENTE mais plus prioritaire
  l'emporte, là où le 68901 sert la plus ancienne (Hatari 2013/04/21, « fix Fuzion CD
  Menus 77, 78, 84 »). NeoST élisait immédiatement à CHAQUE entrée : `pendingTimeMin_`
  était donc consommé avant l'arrivée de la suivante et ne pouvait jamais départager.
  **Ce qui est porté** : `Mfp::raiseAt` ne fait plus qu'armer `irqUpdateNeeded_` ;
  l'élection est faite par `flushIrqUpdate()`, appelé au calcul d'IPL
  (`neostUpdateIpl`) et en fin de `Mfp::updateTimers` (≙ mfp.c:689). Les paires d'entrées
  d'une MÊME fonction — `TXERR`→`TXEMPTY`, `RXERR`→`RXFULL` — sont désormais départagées
  correctement. Verrou d'A/B : `NEOST_MFP_BATCH=0`.
  **2026-11-10 :** l'élection suit désormais la priorité fixe de la fiche ; le lot ne sert
  plus qu'à dater le front de la plus ancienne requête (§ *Élection MFP par priorité fixe*).
  ✅ **Fermé le 2026-09-03 (A42)** : `Scheduler::setDispatchHooks` borne le lot ; `Machine`
  suspend l'élection pendant le dispatch (`Mfp::setInDispatch`, garde `Mfp.cpp:1154`) et la
  tranche une fois en fin de lot avant de relire l'IPL (`Machine.cpp:250-262`, verrou
  `NEOST_IPL_BATCH=0`). Mesuré : 123 entrées groupées sur 1 000 123 (Super Hang-On).
  *Historique :* ~~CE QUI RESTE~~ : chez Hatari le flush est PAR INSTRUCTION (boucle
  CPU, newcpu.c:3005/5509) ; chez NeoST il est par CALLBACK, parce que `Machine` fait
  suivre chaque callback d'ordonnanceur d'un `cpu.updateIpl()` (18 sites). Deux timers MFP
  échus dans le MÊME `runTo` sont donc encore élus SÉPARÉMENT. Mesuré sur Super Hang-On :
  **0 groupement sur 1 000 000 d'entrées** — la fenêtre se referme aussitôt. Le port
  actuel ne change donc AUCUNE image (A/B à 0 px sur Super Hang-On, `mfp_poll`,
  `blitter_timer`, `trace_odd`) ; il rend la règle opérante là où elle peut l'être, sans
  prétendre couvrir le cas inter-callbacks. Le fermer demande de sortir `updateIpl()` des
  callbacks pour un unique appel en fin de dispatch — une refonte du pilotage de l'IPL,
  à faire séparément et avec son propre filet. **[volontaires]** jitter Lethal Xcess (hack PC codé en dur, résolu
  par le vrai beam-sync) et « PATCH TIMER D » (hack de performance inutile ici) non portés.

**Son** — générateurs YM = port exact (tons/bruit LFSR 17 bits/enveloppes/mixeur/masques/
read-latch/PWM/LPF C10/HPF/resampler 16.16 : tous vérifiés 1:1 contre sound.c/psg.c) :
- **[moyenne, audible] S3 gain LMC ×2 manquant ✅ corrigé (2026-07-07 soir)** — `kLmcMakeup = 2.0`
  appliqué aux gains LMC (`DmaSound.cpp:442-464`, ≙ ×2 de `left/right_gain` dmaSnd.c:1152-1153,
  1460-1461) et `kDmaGain` passé de 0,7 à 0,375 (= ¾ × ½). *Avant :* `outScale_=0.5` STE ×
  gains plafonnés à 1,0 → **YM STE −6 dB** vs Hatari-STE et vs NeoST-ST, ratio YM:DMA décalé
  (candidat n°1 « Rick Dangerous »). Validé : cloche GEM ST vs STE, ratio RMS **1.000**.
- **[moyenne] S4 table DAC ✅ corrigé (2026-07-07 soir)** — la table MESURÉE est le DÉFAUT, comme
  le `YM_TABLE_MIXING` d'Hatari (configuration.c:807) : mesures Paulo Simoes 16³ vendorisées
  (`ym2149_fixed_vol.h`) et interpolées en 32³ (port de `interpolate_volumetable`,
  sound.c:505-543), cf. `YM2149.cpp:89-159` (`dacTable`, interpolation `:113`). *Avant :* seul le modèle circuit
  (≙ `YM2149_BuildModelVolumeTable`, qu'Hatari ne prend qu'avec `--ym-mixing model`) → timbre et
  balance différents sur accords 2-3 voies, ST ET STE. Le modèle reste accessible par
  `NEOST_YM_MIXING=model` (A/B).
- **[moyenne] S2 FIFO 8 octets + avance HBL DMA ✅ corrigé (2026-07-07 soir)** — port complet du
  modèle Hatari : FIFO anneau 8 octets fetchée par MOTS (`fifoRefill` ≙ dmaSnd.c:342), entretenue
  à chaque HBL (`DmaSound::onHbl` appelé de `Machine::onHbl` ≙ `DmaSnd_STE_HBL_Update`
  video.c:3322), consommation DAC datée au reste fractionnaire (`updateDac` ≙ Sound_Update +
  frameCounter_float) qui **capture les octets au fetch** dans un anneau fixe consommé par le
  rendu audio (mixSegment/mix ne relisent PLUS la RAM en fin de trame — un programme qui modifie
  le tampon pendant la lecture est maintenant fidèle : cas Mental Hangover / Power Up Plus). Fin
  de trame détectée **au fetch** (XSINT/Timer A en avance ≤ 8 octets, quantifiée HBL, ≙ vrai HW) ;
  `Scheduler::DMASND` n'est plus armé. Compteur $FF8909+ = adresse de FETCH après synchronisation
  (≙ `DmaSnd_GetFrameCount`). Réalignement mono→stéréo (`fifoSetStereo` ≙ dmaSnd.c:419) + événement
  MODE daté pour la cadence du rendu. Piège débusqué au passage : la dette de rééchantillonnage du
  rendu hôte doit être PLAFONNÉE à 1 octet en sous-alimentation, sinon le rattrapage saute des
  octets en rafale (l'étalon montrait 21 % d'octets B au lieu de 33 %). **Validation** : étalon
  dédié `tools/make_dmasnd_test.py` (tampon modifié mid-trame par le handler VBL, fenêtre B
  transitoire jamais visible à la frontière de trame) → NeoST capture 33,3 % de mots B, oracle
  Hatari (bâti DANS ce conteneur, SDL2 2.30 présent — AVI + trace `--trace dmasound`) 33,2 % ;
  `NEOST_DMASND_TRACE=1` émet le refill au format Hatari pour diff direct. Étalons 19/0 + 8 OK,
  WAV cloche GEM / Rick Dangerous II bit-identiques (YM intact).
- **[basses]** ~~Horloge YM figée 250 000 Hz~~ **✅ 10ᵉ passe : 250 663 Hz** (= MCLK/2/2/4/8,
  MÊME MCLK ST et STE chez Hatari — le « 250 332 STE » de cette liste était erroné) ;
  ~~écritures YM rejouées au grain ~48 kHz vs frontière 250 kHz~~ ✅ **CORRIGÉ le
  2026-09-02, et ce n'était PAS un « jitter »** : `synthesizeFrame` datait chaque écriture
  registre en ÉCHANTILLONS HÔTE, donc toutes celles tombant dans le même échantillon
  étaient ÉCRASÉES sauf la dernière. Sur un flux lent c'est bien le jitter ≤ 21 µs décrit
  ici ; sur un DIGIDRUM c'est une **DÉCIMATION**. Mesuré sur Super Hang-On (rapport
  utilisateur « le PSG grésille ») : **897 instants sonores par trame — 44,9 kHz — dont
  350 seulement résolus par la grille hôte, soit 61 % du flux perdu**, d'où le repliement
  entendu. Les écritures sont désormais posées sur la grille **250 kHz**, comme Hatari
  (`Sound_Update` avant `Sound_WriteReg`, psg.c:346) : 561 instants résolus, et le
  rééchantillonneur pondéré filtre au lieu de décimer.
  **Vérifié à l'oracle** (spectre sur la même fenêtre de 4 s, AVI audio d'Hatari) :
  | | <1k | 1-3k | 3-6k | 6-10k | 10-16k |
  |---|---|---|---|---|---|
  | NeoST avant | 92,5 % | 3,1 % | 2,3 % | 1,4 % | **0,5 %** |
  | NeoST après | 93,5 % | 2,8 % | 2,0 % | 1,2 % | **0,3 %** |
  | Hatari | 93,8 % | 2,5 % | 2,0 % | 1,2 % | **0,3 %** |
  NeoST rejoint l'oracle exactement dans les bandes où tombait le repliement.
  Instrument conservé : `NEOST_YMEV_DIAG=1`. ⚠ Les 37,5 % d'écritures qui tombent encore
  dans un pas déjà occupé sont R9 et R10, du MÊME instant que le R8 qui les précède de 8 et
  28 cycles : les séparer synthétiserait des transitoires de 1-3,5 µs qui ne sont pas du
  signal mais l'ordre d'écriture du 68000 — et que le passe-bas C10 du STF efface. Ce n'est
  donc pas un reliquat à corriger ; ~~HPF appliqué au YM seul vs
  au MIX YM+DMA en STE~~ **✅ 10ᵉ passe : HPF déplacé sur le mix** (`applyHpfStereo/Mono`) ;
  `mixing≠1`+DMA arrêté ne mute pas le YM (volontaire, `DmaSound.hpp:59-60`) ;
  ~~signe DMA non inversé~~ **✅ 10ᵉ passe : `kDmaGain=−0.375`** ; garde
  `nAudioFrequency≥40000` du LPF STF non portée (sans effet à 48 kHz).

**FDC/DMA (actualisé le 2026-10-18)** — stall FIFO et ancrage anti-dérive
étaient déjà portés. Wait states ajoutés selon Hatari : 4 cycles CPU à l’écriture
$8604/$8606 et à la lecture $8604 hors SCREG ; aucune attente sur lecture $8606,
adresses. Le registre de densité Mega STE facture aussi 4 cycles CPU
(approximation Hatari restant à mesurer sur matériel). Accès octet fautif rejeté avant attente ; observation hors
exécution CPU sans effet d’horloge. La conversion Mega STE 16 MHz suit la source
Hatari (2 cycles bus), sans nouvelle mesure physique. Push PSG, reset FIFO et
UpdateAll sont portés ; restent notamment les choix STX D1/D2.

**Bus (actualisé le 2026-10-18)** — $FF860E/0F : densité active sur Mega STE
uniquement ; les accès autorisés sur les autres profils lisent FF et ignorent les
écritures. $FF8A3E/3F étaient déjà void FF ; régression ajoutée.

**Blitter** — à jour au 2026-07-07 (audit + port mid-word + fenêtre CPU 64 accès réels, § dédié
plus haut). ~~Exécution CPU parallèle pendant la tranche~~ ✅ 2026-10-19 (`Cpu68k.cpp:577-621`) ;
~~cache MegaSTE 16 MHz compté comme accès bus~~ faux positif (Hatari idem) ; RMW/TAS atomique
dans le modèle courant (BL5).

**ACIA/IKBD (actualisé le 2026-10-18)** — délais des interrogations horloge,
joystick, souris absolue, rapports de configuration et réponse Froggies portés.
L’attente est globale comme `SCI_TX_Delay`, quantifiée à 1024 cycles par bit ; les
plages aléatoires Hatari sont remplacées par leur valeur centrale pour conserver
le déterminisme. Une réponse en attente remplace le délai ; l’octet déjà en vol
termine sa transmission. Pause, tampon plein et état sauvegardé sont couverts.
La phase sous-octet du SCI n’est pas simulée ; reset $F1, autosend VBL, taux $17
et transit CPU→IKBD restent hors de ce lot.
~~[NOUVEAU, basse] MIDI : TDRE ne tombe jamais sans TIE (vs midi.c:271,188 —
un poll du SR MIDI voit un émetteur infiniment rapide)~~ ✅ corrigé le 2026-10-18 : TDR et TSR distincts, TDRE tombe à l'écriture TDR et remonte au chargement du TSR, indépendamment de TIE (`MidiAcia.cpp:134-143`).

**SCC** — inchangé depuis 2026-06-15 (SC1/SC1b tranchés).

**Chantier « lignes transitoires Super Hang-On » — candidats classés (agent vidéo + MFP)**

> **✅ RÉSOLU (10ᵉ passe, 2026-08-06)** : aucun des candidats ci-dessous — la cause était
> l'**IACK MFP vectorisé 4 cyc trop court** (12 → 16, mesuré à l'oracle instrumenté).
> Cf. § 10ᵉ passe. La section est conservée pour l'historique de la méthode.

Contexte : per-HBL, handler « Timer B → table → `stop #$2100` → HBL écrit couleurs 2+3 » ;
bande d'horizon fixe déjà corrigée (STOP niveau-sensible). Les lignes brèves à position
aléatoire demandent soit un changement de chemin de rendu, soit une écriture attribuée à la
mauvaise ligne, soit un handler très en retard :
1. **Bascule du seuil spec512 trame à trame** (`kSpec512Threshold=512` ; SHO ≈ 420 accès
   palette/trame, juste sous le seuil) → le rendu ALTERNE par-ligne ↔ spec512 (palette roulante
   + relecture RAM). *Test : logguer `paletteAccesses_`/`spec512Active_` par trame pendant
   l'artefact ; forcer le seuil très haut et voir si ça disparaît.*
2. **Écriture palette dans `[376, 376+carry)`** (handler retardé par préemption Timer C/IKBD) →
   ligne y chez NeoST, y+1 chez Hatari. *Test : `NEOST_PAL_TRACE`, chercher cyc ∈ [340..512],
   corréler avec la position de l'artefact ; oracle `--trace video_color`.*
3. **HBL coalescé** (handler+préemption > 1 ligne → `hblPending` absorbe un HBL → le dégradé
   glisse d'une ligne jusqu'à la resynchro Timer B). Hatari a le même latch mais le LOGGE
   (video.c:3292-3305). *Test : compteur « pending déjà levé » dans raiseHbl vs log Hatari.*
4. **Amplificateurs** : phase de réveil STOP mod 2 vs mod 4 (E-clock IACK mod 10) ; HBL à 508
   (WS1) vs oracle 512 (WS3) — *A/B `NEOST_HBL_OFF=0` sur la repro in-game* ; dérive de
   troncature MFP→CPU (si un timer en mode délai est impliqué).
5. *(écartés)* : Timer B position/fenêtre (convergents), V2/LINELEN (SHO ne change pas de freq
   in-game — vérifier `syncWrites_` vide), MFP UpdateTimers (l'IRQ n'est pas affectée).

Oracle : repro in-game headless (DESKTOP.INF #Z + `--keys-at`/`--mouse-at`, cf. mémoire),
`NEOST_PAL_TRACE` par trame, `hatari --trace video_color,video_hbl` fastfdc des deux côtés,
diff des (ligne, cyc) des écritures couleurs 2/3 sur ~200 trames.

**Chantier « Rick Dangerous sonne différent en STE » — candidats classés (agent son)**

**✅ RÉSOLU (2026-07-07 soir)** — les deux candidats principaux sont CORRIGÉS :
1. **S3** : `kLmcMakeup=2.0` (port du ×2 de dmaSnd.c:1152) + `kDmaGain` 0.7→0.375 — le YM STE
   ressort à pleine amplitude comme le ST (cloche GEM : ratio RMS STE/ST = **1.000** mesuré) et
   le DMA à ¾ exactement comme Hatari. 2. **S4** : table DAC mesurée par défaut
   (`src/core/ym2149_fixed_vol.h` vendorisé, port exact d'`interpolate_volumetable`), l'ancien
   modèle reste sous `NEOST_YM_MIXING=model` pour A/B. Outillage créé : **`--sound-dump F.wav`**
   headless (48 kHz stéréo s16, chaîne GUI complète YM+DMA+LMC) — validé keyclick/cloche GEM +
   musique Rick Dangerous II STE (profil RMS par seconde, pas d'écrêtage). Reste à comparer À
   L'OREILLE contre le vrai Hatari (machine STE des deux côtés !) — les [basses] (pitch −2,3
   cents, jitter 21 µs, HPF mix) sont documentées si un écart subsiste.

**État des mécanismes CPU « gated » (Cpu68k.cpp, référence rapide)**

ON par défaut : `NEOST_LINELEN` (par-ligne, 2026-07-08), `NEOST_IACK` + `NEOST_IACK_AT` (E-clock + bloc au point d'IACK réel ≙
iack_cycle), **`NEOST_IACK_SYNC`** (dispatch des événements échus AU point d'IACK ≙ CycInt_Process,
2026-08-07 — rebase de quantum inclus), `NEOST_IACK_MFP=16` (bloc IACK MFP mesuré à l'oracle),
`NEOST_RAM_SLOT` (créneau bus RAM 4 cyc ≙ wait_cpu_cycle_*), `NEOST_RAISE_COMMIT=3`
(commit IPL au dispatch HBL+VBL), dispatch BLOC. OFF par défaut : `NEOST_RAISE_WINDOW`
(différé ipl_fetch à la frontière — mesuré : Hatari CE committe sans différé), `NEOST_ECLOCK_ON` (legacy),
`NEOST_IPLDELAY` (crude), `NEOST_IPLFETCH` (fidèle ipl_fetch_next dans Moira — candidat de
refonte non validé in-game), `NEOST_PIN_ARM` (réfuté), `NEOST_VC_WAIT` (redondant avec
RAM_SLOT), `NEOST_LINELEN=0` (désactive le canal par-ligne, **ON par défaut** depuis 2026-07-08),
`NEOST_V2` (ne gate plus que le raccourcissement HBL, `Machine.cpp:158-163`), `NEOST_SYNC_DISPATCH` (réfuté).
*Ajout 2026-10-20 (hors Cpu68k, ON par défaut)* : `NEOST_LINELEN_ATTR` (`ShifterInternal.hpp:31`,
depuis 2026-09-01), `NEOST_MFP_UPDTIMERS` (`Mfp.cpp:28`), `NEOST_MFP_BATCH` (`Mfp.cpp:60`),
`NEOST_IPL_BATCH` (`Machine.cpp:256`).

Sondes (pas des bascules — inertes si la variable n'est pas posée) : `NEOST_IACK_DISP=1`
(fréquence des IACK où un événement était réellement échu) et **`NEOST_QDELTA_DIAG=<seuil>`**
(sonde de non-régression de **BL3** : imprime, à chaque entrée de `Cpu68k::run`, l'écart
`busOfClock(horloge CPU) − sched.now()` s'il atteint `<seuil>`, plus un récap tous les
100000 runs). ⚠ Ce delta vaut **40** en régime normal — décalage de RESET (`Moira::reset`
lit SSP/PC avant que l'ordonnanceur ne démarre), CONSTANT, absorbé au 1ᵉʳ IACK, **sans
rapport avec le blitter**. Ce qu'on traque est un **escalier** (136, 272, … 1088 avant le
correctif BL3) : `=1` montre tout ce qui est non nul, `=100` ne montre que les blits.

**Bilan 5ᵉ passe** : sur 26 entrées re-vérifiées — 9 corrigées (5 par bc15a67), 4 faux positifs,
11 ouvertes (majorité basses), 2 assumées. Fidélité « très élevée » partout ; les deux fronts
utiles sont désormais **ciblés et testables** : raster SHO (candidats 1-3 + traces) et son STE
(S3/S4 + oracle WAV).

## Blitter : partage du bus et GPIP3, couches de mise au point (2026-06-15 au 2026-07-07)

*Cinq entrées retirées de `docs/IMPLEMENTED.md` « Blitter » le 2027-01-01, remplacées là-bas par un état courant
par sujet (2 cycles de fenêtre depuis le 2026-11-04, GPIP3 = BUSY depuis le 2026-10-22). Texte d'origine, dans
l'ordre du document.*

- **Blitter — partage de bus (hog ET non-hog)** (port du modèle non-CE d'Hatari,
  blitter.c:860-946) : le transfert n'est plus instantané. **HOG** (bit6) : le blitter
  garde le bus jusqu'à `y_count=0`, le CPU est arrêté toute la durée (4 cycles par
  accès bus réellement effectué, facturés via `addBusWaitCycles` — Moira). **Non-hog** :
  TRANCHES de 64 accès bus (256 cycles, CPU arrêté) alternées avec 64 accès CPU
  (256 cycles), via `Scheduler::BLITTER` — l'alternance 64/64 du vrai matériel. Le
  moteur de données est devenu REPRENABLE (état de reprise dans les registres
  relisibles + `xReset_/haveFxsr_/nfsrInt_`) : **BUSY et compteurs/adresses sont
  lisibles EN COURS de blit** (progression par tranche), et effacer BUSY pendant le
  transfert met le blitter en PAUSE (reprise au prochain BUSY=1), comme le « CPU can
  stop the blitter » d'Hatari. Limites documentées : découpe à la frontière de mot
  (±3 accès). Étalons
  byte-identiques (bureau EmuTOS STE dessiné au blitter).
- **Blitter — cycles d'arbitration + bug « 63 accès »** (port `Blitter_BusArbitration`
  + `Blitter_HOG_CPU_mem_access_before`, blitter.c:69-79, 395-421 et 1574-1593) : prendre le bus
  coûte **4 cycles (8 sur Mega STE**, avec flush du cache externe — déjà fait), le
  rendre au CPU **4 cycles** — facturés dans le stall de chaque tranche/blit. En
  non-hog, chaque prise de bus est précédée d'une fenêtre **PRE_START de 4 cycles**
  (BUSY posé, bus pas encore pris — la 1re tranche est désormais DATÉE à +4, le CPU
  finit son instruction) pendant laquelle le blitter compte déjà les accès : un accès
  bus CPU qui tombe dans la fenêtre (signalé par les callbacks mémoire de Moira via
  `Bus::blitterWinStart/End`, daté à l'horloge bus absolue) lui **vole un accès** →
  tranche de **63** au lieu de 64 (cf. la calibration de « Relapse » citée par
  Hatari). Étalons byte-identiques, diags blitter Pass (G/Y/Z).
- **Blitter — ligne GPU_DONE (GPIP3) ré-armée à chaque blit** (port `Blitter_Start`) : la ligne est
  dé-assertée (« pas fini ») au (re)démarrage de chaque blit et rabaissée à l'achèvement, au lieu de
  rester « fini » dès le 1ᵉʳ blit → un programme qui scrute GPIP3 / son IRQ pour la fin de blit voit
  désormais un front correct à chaque blit. Cf. `docs/HATARI_DIVERGENCES.md` § 8 (BL-GPIP3).
- **Blitter — audit de correspondance ligne à ligne vs `blitter.c` (2026-07-07)** : cœur de
  données, restart/pause, 0→65536, GPIP3, arbitration, bug « 63 accès » confirmés fidèles.
  Trois résidus corrigés : **accès bus = modèle DMA** (`Blitter::readWord/writeWord` porte
  `STMemory_DMA_ReadWord/WriteWord` : zone fautive → lecture `0x0000`/écriture absorbée, et
  vecteurs `$0-$7` protégés en écriture comme `SysMem_wput`) ; **masques matériels à l'écriture**
  des incréments (`&0xFFFE`) et adresses src/dst (`&0x00FFFFFE`) via `regWriteMask` ;
  **`busCountError_` remis à zéro** à chaque entrée en PRE_START (blitter.c:1457).
  Étalons `run_etalons.py` TOUS OK. Cf. `docs/HATARI_DIVERGENCES.md` § 8.
- **Blitter — partage de bus non-hog cycle-exact (2ᵉ passe, 2026-07-07 soir)** : les deux
  dernières divergences de timing portées depuis le modèle CE d'Hatari (celui de l'oracle).
  **Suspension MID-WORD** (`BLITTER_CONTINUE_LATER_IF_MAX_BUS_REACHED`) : la tranche rend le
  bus exactement au 64ᵉ (ou 63ᵉ) accès, même entre la lecture et l'écriture d'un même mot —
  l'état du mot en cours (`haveSrc_/haveDst_/fetchSrc_/dstWord_` ≙ `BlitterState` d'Hatari)
  persiste entre tranches. ⚠ Piège corrigé pendant la mise au point : ces drapeaux doivent être
  SAUVEGARDÉS en fin de tranche, sinon la reprise refait la lecture source (double `srcShift` →
  pipeline skew corrompu → mots perdus au bord des icônes GEM). **Part CPU = 64 accès bus CPU
  RÉELS** (port `BLITTER_PHASE_COUNT_CPU_BUS`) : comptés par les callbacks mémoire de Moira
  (`Blitter::noteCpuBusAccess` via `Bus::blitterCountCpu`), le 64ᵉ accès arme la fenêtre
  PRE_START et date la tranche suivante à +4 cycles — remplace le forfait de 256 cycles (un CPU
  qui ne touche pas le bus, cycles internes ou STOP, retarde désormais le blitter comme sur le
  vrai matériel). Diag `NEOST_BLIT_TRACE=1` ajouté (un état des lieux par blit, pendant du
  `--trace blitter` d'Hatari). Validation : étalons TOUS OK ; scénario blitter-intensif
  `--walk-mouse` tos106fr STE (132 blits, redraws d'icônes FXSR/NFSR/skew) **byte-identique**
  à l'ancien modèle ; Enchanted Land et Super Hang-On inchangés (SHO n'utilise pas le blitter :
  0 blit mesuré jusqu'au menu). Reste documenté : pas d'exécution CPU parallèle pendant la
  tranche (hooks par-cycle Moira requis), cf. `docs/HATARI_DIVERGENCES.md`.

*Texte d'origine de l'entrée refermée « Suspension au milieu d'un mot » de `docs/HATARI_DIVERGENCES.md` § 8,
rapatrié le 2027-01-01 (même fait que la 2ᵉ passe ci-dessus, avec le symptôme chiffré) :*

- **Suspension au milieu d'un mot** · basse · 2026-07-07 — la tranche non-hog rend le bus au
  64ᵉ accès même entre deux accès d'un mot (≙ `BLITTER_CONTINUE_LATER_IF_MAX_BUS_REACHED`),
  état du mot (`haveSrc_`/`haveDst_`/`fetchSrc_`/`dstWord_` ≙ `BlitterState`) persistant entre
  tranches. Sans sauver les drapeaux, la reprise refaisait la
  lecture source (6 px verts au bord des icônes GEM, `--walk-mouse` tos106fr STE).

## Audit Hatari, passes 1 à 4 : l'inventaire et ses premiers correctifs (2026-06-15)

*Récit déplacé de `docs/HATARI_DIVERGENCES.md` le 2026-11-12, quand l'inventaire a été rangé
par sous-système. Les statuts et les `fichier:ligne` sont ceux de l'époque ; l'état courant de
chaque écart est dans l'inventaire.*

**1ʳᵉ passe.** Comparaison ligne à ligne du code NeoST (`src/`) au source C d'Hatari
(`extern/hatari/src`, commit `c9906f1`), par un workflow de 7 sous-agents, un par
sous-système ; cible ST / Mega ST / STE / Mega STE, 68000 Moira cycle-exact. Bilan : fidélité
élevée à très élevée partout ; aucune divergence ne casse un boot EmuTOS ni un boot `.ST`
normal ; restent surtout des cas-limites, des tricks de démos « hardcore » et quelques branches
STE/STF non câblées.

**Statut des corrections (passe du 2026-06-15).** Les écarts **bornés et vérifiables** ont été
corrigés (✅ ci-dessous) : BL1 (Blitter 65536), BL2 (rejet accès octet aux registres mot),
S1 (filtre LPF STF câblé), BU1 (miroir PSG), MIDI (master reset sans purge + RDR persistant).
Validés : `glue-selftest` 19/0, boots ST/STE/MegaSTE **pixel-identiques** à avant. Les chantiers
**cycle-exacts** (V1-V3 vidéo, S2 FIFO son, D3 stall FIFO) restent **différés** : leur
validation exige l'oracle Hatari headless, désormais **BÂTI** (`extern/hatari/build/src/hatari`,
v2.6.1) → ces chantiers sont validables, cf. `docs/HATARI_AUTOMATION.md`. Les
points « choix de comportement » **tranchés** (SC1 loopback SCC honoré = datasheet, D1/D2 WRITE
TRACK STX, NeoST plus correct en HD/ED — tous « NE PAS corriger ») et les marginaux (`$FF8264`,
F1, M1) sont laissés documentés pour suivi.

**2ᵉ passe d'audit approfondi (2026-06-15, workflow 7 agents)**

Objectif : creuser **plus profond** que la 1ʳᵉ passe (lecture ligne-à-ligne des fonctions clés)
et **vérifier les 4 correctifs mergés**. Verdict global : fidélité **confirmée**, **aucune nouvelle
divergence HAUTE**, les 4 correctifs sont CORRECTS. La passe remonte surtout des cas-limites
**basses**, quelques **moyennes** nouvelles, et **2 bugs nets actionnables**.

**Vérification des correctifs mergés**
- ✅ **BL1** (Blitter 65536) — CORRECT : X (bouclage 16 bits) et Y (`int 0→65536`) = 65536 exact, readback 16 bits fidèle, pas de débordement.
  *Texte d'origine de l'entrée refermée [BL1] de `docs/HATARI_DIVERGENCES.md` § 8, rapatrié le 2027-01-01 :*
- **[BL1] Compteur X/Y écrit à 0 = 65 536** · haute · 2026-06-15, en deux passes — X par
  bouclage 16 bits, Y par `yLatch_` converti à l'écriture de `$FF8A38` (≙
  `Blitter_LinesPerBitblock_WriteWord`, `blitter.c:1356`). La première passe (0 → 65 536 relu
  dans `runSlice`) relançait un blit de 65 536 lignes au redémarrage du pilote TOS (`bset #7`
  sur un compte Y résiduel nul) : bureau TOS 1.06 STE brouillé. Modèle complet (`c96311c`) :
  démarrage avec résiduel 0 → BUSY et HOG effacés, aucun blit (`Blitter_Control_WriteByte`,
  `blitter.c:1433-1437`) ; écrire 0 puis démarrer → 65 536 lignes.
- ✅ **BL2** (rejet accès octet) — CORRECT en **écriture** (liste `$3A-$3D` exacte vs `Blitter_CheckAccess_Byte`) ; **lecture complétée le 2026-10-18** : miroir brut MMIO séparé (BL-R).
- ✅ **S1** (filtre LPF STF) — CORRECT (`applyLpfStf250` = `LowPassFilter`, activation `!STE` = `Config_IsMachineST`). Réserve : condition `nAudioFrequency≥40000` d'Hatari ignorée (sans impact à 48 kHz).
- ✅ **BU1** (miroir PSG) — CORRECT : décodage `addr&3`, plage close à `$FF88FF` (pas de chevauchement `$FF8900`), wait-states inclus.
- ✅ **MIDI** (no-purge + RDR persistant) — CORRECT, mais effet de bord **M-MIDI** (ci-dessous).

**Nouveaux — BUGS NETS actionnables — ✅ CORRIGÉS**
- **BUS-LEAK ✅ corrigé** *(basse-moyenne, bug réel)* — `Bus::write16`/`write32` branche blitter
  faisaient `return` **sans restaurer `ioAccessWidth_`** → après le 1ᵉʳ blit mot, les bus-errors
  d'accès **octet** ($FF9200/lightpen/FDC) restaient désarmées en permanence. **Fix :**
  `ioAccessWidth_ = saved` ajouté avant le `return` des deux branches blitter (`Bus.cpp`).
- **BL-GPIP3 ✅ corrigé** *(moyenne, bug réel)* — la ligne GPU_DONE (GPIP3) était posée à
  `finishTransfer` mais **jamais ré-armée haute** → blit-done « toujours vrai » dès le 2ᵉ blit.
  **Fix :** `start()` dé-asserte la ligne (`setBlitterLine(false)`) au (re)démarrage de chaque blit
  (`Blitter.cpp`), comme Hatari `Blitter_Start` (blitter.c:895) ; `finishTransfer` la rabaisse.

**Nouveaux — MOYENNES (fidélité)**
- **Timer B événementiel corrigé (2026-11-04)** : les accès MFP servent désormais le front DE déjà échu avant de lire le compteur. L’exclusion de `TIMER_B` dans `runMfpTimersTo` pouvait rendre la valeur précédente pendant une instruction. Le flux des 25 491 instructions du délai vidéo initial de TOS 2.06 concorde avec Hatari ; la collision de pile ultérieure reste ouverte. Références et limites : `CASE_STUDIES.md`, cas TOS 2.06.
- **Origine VBL du témoin Hatari — ne pas porter (2026-11-04)** : `video.c:4984-4993 @ f0736b24` soustrait un dépassement mesuré sur l'horloge immédiate à l'horloge globale sans les cycles internes CPU. Les traces TOS 2.06 montrent des périodes PAL raccourcies de 12 cycles sans changement de mode. Une contre-épreuve dans une copie temporaire d'Hatari restaure les origines et périodes de NeoST. À phases d'index imposées identiques, il reste 60 cycles d'écart à AUTO ; la collision NeoST n'est pas fermée. Sources, limites et recettes dans `CASE_STUDIES.md`.
- **MFP ✅ porté (2026-09-02)** — ~~pas de dispatch des timers échus (`MFP_UpdateTimers`) avant
  lecture des registres d'IRQ~~ : `Mfp::updateTimers` → `Scheduler::runMfpTimersTo` en tête de
  `Mfp::read8`/`write8` (`Mfp.cpp:63-70, 324, 418`), `NEOST_MFP_UPDTIMERS` ON par défaut ;
  détail → l'entrée MFP de l'inventaire ci-dessous.
- **SON S3 ✅ corrigé (2026-07-07)** — gain LMC ½-amplitude : table DAC pleine + `outScale_=0.5` **sans le ×2** que Hatari
  met dans `left/right_gain` → le YM STE ressort **~6 dB trop bas** relativement quand le LMC est à
  plein volume ; ratio YM:DMA aussi décalé.
- **FDC ✅ porté (2026-08-25, `D-PSG`)** — ~~changement lecteur/face « **pull** » au lieu de
  « push »~~ : `Machine::setPortASink` appelle `Fdc::refreshDriveSide()` à chaque écriture du
  port A du PSG (`Machine.cpp:211-225` ≙ `psg.c:419-420` → `FDC_SetDriveSide`).
- **MIDI M-MIDI ✅ corrigé** — l'ACIA MIDI a désormais un `rdrf_` **distinct** de `!rx_.empty()`
  (`MidiAcia.cpp/.hpp`) : le master reset l'efface (SR → TDRE seul, conforme `ACIA_MasterReset`)
  **sans purger la file** → l'octet reste relisible via RDR, et RDRF retombe correctement. Le
  bouclage « M MIDI » reste fonctionnel (file vide au reset du diagnostic) — mais il faut
  désormais **brancher la fiche** (`--loopback`) : depuis le 2026-08-21 le câble OUT→IN est
  débranché par défaut, comme chez Hatari et sur un vrai ST (cf. CASE_STUDIES § Cubase Lite).

**Nouveaux — BASSES (cas-limites/cosmétiques)**
- **Vidéo** : filtre « écriture redondante » absent (freq/res rejouées même inchangées) ;
  ~~`$FF8260` bits 2-7 non forcés à 1 sur ST~~ ✅ **corrigé (2026-07-09)** + ~~alias shifter `$FF8261`
  non géré~~ ✅ **corrigé** (lecture) : `$FF8260`/`$FF8261` = port de `Video_Res_ReadByte`
  (video.c:5281) — STF/Mega ST forcent bits 2-7 à 1, STE à 0 ; `$8261` renvoyait 0xFF (void) → mode
  (`Shifter.cpp` read8). ✅ **Écriture `$8261` portée le 2026-10-20** (`Shifter::writeShifterRes`,
  port de `Video_WriteToShifterRes` video.c:1888-2006) : un `move.b` vers `$FF8261` change la
  résolution du SHIFTER seul (ni timings ni bordures Glue, ioMemTabST.c:71 / ioMemTabSTE.c:120) ;
  un `move.w` vers `$FF8260` donne l'octet haut aux deux, l'octet bas est ignoré (le Shifter ne
  lit que D8-D9) ; les lectures `$FF8260/61` rendent la valeur Shifter. **res 3** = Shifter arrêté :
  stop posé au cycle-ligne ≥ 64 (DE actif), retour ≥ 72 et ≤ 32 cycles après → lignes suivantes
  décalées de 0/4/8/12 px, compteur −0/−2/−4/−6 octets en fin de ligne (`vc_.stopInc`) ; ligne
  dont toute la fenêtre DE est couverte par un arrêt = aire active noire, bordures intactes
  (extension NeoST, cf. § *Vidéo* ; avant le 2026-10-20 : ligne arrêtée au commit, ce qui
  noircissait la ligne précédente). glue-selftest +36 vérifs ;
  aucun logiciel réel connu ne l'exerce. ⚠ Incertitudes (commentaires du code) : noir franc vs
  couleur 0, lecture OCTET de `$FF8261` (alias complet conservé), trick sur STE (modèle STF
  appliqué, comme Hatari), persistance du décalage aux trames suivantes (TODO video.c:1915 —
  NeoST garde la trame courante, comme Hatari). Non modélisés : pixels noirs pendant un stop
  bref, résolution Shifter ≠ Glue (0/1/2) au rendu, géométrie de trame à res 3 via `$FF8260` ;
  chemin `PrevSize` partiel ; quirks démos `$FF8205/07/09` (E605/Tekila).
- **FDC** : `dmaResetFifo` ne remet pas `bufPos_`/`dmaBytesToTransfer_` ; recalcul densité superflu
  à chaque lecture statut ; borne parseur STX (chemin secteurs complet) ; pas d'`indexCheckUpdate`
  avant la commande.
- **Son** : ~~compteur bruit testé `>=` dans la garde 125 kHz (vs 250)~~ ✅ (5ᵉ passe, bc15a67) ;
  ~~pas de HPF sous-sonique sur le canal DMA~~ ✅ 2026-08-07 (HPF sur le MIX STE,
  `DmaSound::applyHpfStereo`, appelé `AudioMix.cpp:38`) ; ~~`mode_` non masqué `&0x8f` (relecture)~~ **déjà fait** (masqué à l'écriture,
  `DmaSound.cpp:589` → relecture masquée) ; ~~masque adresse DMA `$3fffff` non appliqué~~ ✅ déjà
  porté pour les profils RAM ≤4 Mo (`v & 0x3F` sur l'octet haut, `DmaSound.cpp:574, 577` ≙
  `DMA_MaskAddressHigh`).
- **Blitter** : ~~**BL-R**~~ ✅ (2026-10-18, miroir brut `ioRaw_`) read8 ne rejetait pas l'accès octet aux registres mot (rend la valeur vive
  vs IoMem rance) ; **BL-MST** ✖ faux positif (5ᵉ passe) `$FF8A3E/3F` dé-fauté sur Mega ST (void seulement sur STE — carte
  de bus-faults, non touchée).
- **Bus** : ~~wait-state 4 cyc des registres FDC/DMA non facturé~~ ✅ 2026-10-18 (`Fdc::registerWait`) ; ~~`$FF860E/0F` densité routé sur STE
  simple~~ ✅ 2026-10-18 (Mega STE seul) ; ~~`$FF8A3E/3F`→0x00 au lieu de 0xFF~~ ✅ **corrigé (2026-07-09)** : `Blitter::read8`/`write8`
  traitent `$3E/3F` en void (lit 0xFF, écritures ignorées ; ioMemTabSTE.c:199) ; ~~trou MMU STF
  bank0=128K/bank1=2048K non émulé~~ ✅ porté le 2026-08-13 (`mmuTranslate`).

**Conclusion**
La 1ʳᵉ passe avait capté l'essentiel ; les 4 correctifs sont validés. **Corrigés à la 2ᵉ passe
(✅)** : BUS-LEAK, BL-GPIP3, MIDI M-MIDI — validés `glue-selftest` 19/0 + boots ST/STE/MegaSTE
pixel-identiques. **Différés** (validation impossible ici) : **S3 gain LMC** (audio non vérifiable
sans WAV oracle ni écoute — risque de déséquilibre/clip), ~~**FDC drive/side push**~~ → **CORRIGÉ le
2026-08-25 (`D-PSG`)** : ce n'était pas un raffinement cycle-exact mais un **chemin manquant**.
`Machine::setPortASink` appelle désormais `Fdc::refreshDriveSide()` à chaque écriture du port A
du PSG (port de `psg.c:419-420` → `FDC_SetDriveSide`). Sans lui, un programme qui écrivait sa
commande FDC AVANT de sélectionner le lecteur restait à `driveSel_ = -1` pour toujours (Stardust
STE : gel noir, `drv=-1`, INTRQ jamais levé). Après : `drv=0`, 374 294 lignes FDC au lieu de
4714, intro jouée, puis recherche de la disquette 2 dans le lecteur B — comme l'oracle.
**MFP UpdateTimers** : ✅ **PORTÉ le 2026-09-02** — le `runTo` ciblé sur les sources `TIMER_*`
prescrit ici est en place et actif par défaut (`Mfp::updateTimers` → `Scheduler::runMfpTimersTo`,
`Mfp.cpp:63-70`, appelé `Mfp.cpp:324, 418` ; verrou `NEOST_MFP_UPDTIMERS=0`). La conclusion
« NÉGATIVE / patch RETIRÉ » écrite le matin même était un artefact de mesure (prise avant la
correction de l'échéance ARRONDIE du compteur vivant) : une fois cette base saine, le port est
neutre sur `mfp_poll` (0 px) — cf. l'entrée MFP de l'inventaire ci-dessus. Ce qui reste vrai de l'ancien texte :
le motif de report « risque de réentrance » était bien CADUC (`Scheduler::runTo` est ré-entrant
depuis BL4, garde RAII `FiringGuard`), et un `syncTo` nu reste à proscrire — il réactiverait le
modèle **sync-driven RÉFUTÉ** (deadlock Enchanted Land, `Cpu68k.cpp`, `IMPLEMENTED.md`), à
~1590 dispatches mid-instruction par trame. Et les basses
**cycle-exactes** (vidéo) / niche (bus N2-N5, blitter BL-R/BL-MST). À reprendre quand l'oracle
Hatari headless (`extern/hatari/build/src/hatari`) est bâti.

**3ᵉ passe — sous-systèmes périphériques (2026-06-15, workflow 5 agents)**

Couvre les sous-systèmes **NON audités** par les passes 1-2 : **RTC RP5C15, ACSI/DMA HD,
GEMDOS HD, FPU MC68881, SCU**. Verdict : portages globalement **très fidèles** ; aucune des
divergences ne casse le boot. Trouvailles actionnables ci-dessous (terrain neuf → vrais bugs).

**Actionnables (par sévérité)**

> **Statut des corrections (2026-06-15).** ✅ **CORRIGÉS** (validés : build, `glue-selftest` 19/0,
> boots ST/STE/MegaSTE pixel-identiques, **FPU test ROM 9/9**) : **SCU reset** (`Scu::reset(cold)`
> + appels `Machine::reset/hardReset`) · **FPU propagation NaN** (renvoie l'opérande NaN quiété) ·
> **FPU SNaN→SNAN** (flag softfloat `flag_signaling` distinct → `EXC_SNAN`) · **FPU masques
> FPCR/FPSR** (`&0xFFF0` / `&0x0FFFFFF8`) · **FPU FSGLMUL** (entrées tronquées 24 bits) ·
> **ACSI INQUIRY `buf[4]`** (valeur fixe 31) · **GEMDOS `.`/`..` en sous-répertoire** (paramètre
> `subdir`) · **FPU FSCALE ∞/NaN** (NaN→propagation, ∞→OPERR+NaN, plus d'UB) · **FPU octet AEXC**
> (UNFL accumulé seulement si INEXACT ; INEX sur INEX2 OU OVFL) · **GEMDOS `only_invalid`** (passe
> « caractères invalides » séparée de la troncature, `?` ne matche que les caractères invalides) ·
> **FPU FMOVECR INEX2+arrondi** (table `fpp_cr` portée : `inex` + `rnd[4]` par mode RN/RZ/RM/RP,
> arme `EXC_INEX2`/`AEXC_INEX`). ⏸️ **DIFFÉRÉS** (table de données / plateforme / plomberie / non
> vérifiables headless) : ACSI délai IRQ post-transfert · FPU arrondi de précision
> FMOVE/FABS/FNEG (plomberie softfloat) · FPU packed decimal bit-exact.
> ✅ **Sortis de cette liste le 2026-09-02** : GEMDOS recomposition Unicode macOS (portée et
> gardée à deux niveaux) et les arrondis de conversion SORTANTE du FPU (L/W/B/S/D).
> ✅ **Sortis le 2026-10-18** : précision des unaires FPU et décimal empaqueté,
> comparés aux véritables fonctions Hatari compilées (détails ci-dessous).

- ✅ **SCU — jamais réinitialisé au reset** *(HAUTE — CORRIGÉ)* : `Scu::reset(bool cold)` existe
  (`Scu.hpp:87-92` : masques/états à 0, GPR1=0x01, GPR2 seulement à froid) et `Machine::reset()`
  comme `hardReset()` l'appellent (`Machine.hpp:103` et `:125`). *Avant :* aucun reset du SCU, donc
  `SysIntMask`/`VmeIntMask` **persistants** au reset doux (Hatari `SCU_Reset` les met à 0).
- ✅ **FPU — propagation des NaN perd le payload** *(ÉLEVÉE — CORRIGÉ)* : `propagateNaN` /
  `propagateNaN1` renvoient l'opérande NaN RÉEL (signe + payload) quiété, port du chemin
  SOFTFLOAT_68K (`SoftFloatX80.hpp:82-94` vs `softfloat-specialize.h:321-365`). *Avant :*
  default-NaN `0x7FFF8000…` systématique.
- ✅ **FPU — SNaN lève OPERR au lieu de SNAN** *(ÉLEVÉE — CORRIGÉ)* : softfloat lève désormais un
  `flag_signaling` distinct (`SoftFloatX80.hpp:83,89`) que `Fpu::sfFold` replie en
  `EXC_SNAN`/vecteur 54 (`Fpu.cpp:129`), `flag_invalid` restant sur OPERR/vecteur 52
  (`Fpu.cpp:130`, vs `fpp.c:88-89`).
- ✅ **ACSI — INQUIRY `buf[4]` erroné** *(MOYENNE — CORRIGÉ)* : `buf[4]` (« Additional Length »)
  garde la valeur fixe **31** de `inquiry_bytes[4]`, simplement recopiée (`Acsi.cpp:252-260` vs
  `hdc.c:218-246`). *Avant :* écrasé par `count()-5` (variable) → pilote HD trompé.
- ✅ **ACSI — taille au montage (2026-10-19)** : images dépassant
  UINT32_MAX secteurs refusées avant conversion au lieu d’une taille tronquée.
  Maximum NeoST : 2 Tio moins 512 octets ; limitation des compteurs actuels,
  sans revendication de limite du matériel. Slot UltraSatan conservé sans carte.
- ✅ **ACSI — borne signée grande capacité (2026-10-19)** : compte
  READ/WRITE comparé aux secteurs restants sans conversion signée. Début
  d’une image de plus de 1 Tio accessible ; fin stricte et compteurs inchangés.
  Banc sparse POSIX, saut explicite sous Windows ou FS non sparse.
- ✅ **ACSI — destination WRITE différé (2026-10-19)** : cible et secteur
  figés avant ouverture DMA, comme le FILE engagé par Hatari. Nouvelle
  sélection pendant le paquet suivant sans rediriger l’écriture vers une
  autre image ; phase conservée en sauvegarde v45. Anciens v44 refusés.
- ✅ **ACSI — délai d'IRQ post-DMA (2026-10-18)** : `acsiDmaTransfer` efface
  la source HDC puis programme `Scheduler::ACSI_IRQ` après 1 000 cycles CPU, comme
  `ACSI_TRANSFER_MIN_CYCLES` dans `hdc.c` : 1 000 cycles bus à 8 MHz, 500 sur MegaSTE
  à 16 MHz. Une bascule de vitesse conserve les cycles CPU restants. Les données et l'adresse DMA sont mises
  à jour immédiatement. L'acquittement des octets reste immédiat, y compris quand
  le dernier octet déclenche déjà le DMA : ce sont deux chemins distincts chez
  Hatari. Le reset annule l'échéance, le prochain DMA la remplace ; une nouvelle
  commande seule ne l'annule pas. Tests MMIO + Scheduler et restauration d'état.
  **Limite** : délai fixe de l'oracle, pas une mesure matérielle ni un test Idris OS.
- **GEMDOS — `Dsetpath` retire un masque de fichier final** *(DIVERGENCE VOLONTAIRE, 2026-07-08)* :
  le bureau TOS ouvre un dossier via `Dsetpath("C:\DOSSIER\*.*")` (chemin + masque). Hatari
  laisse `access("…/DOSSIER/*.*")` échouer → EPTHNF → alerte « Impossible de définir le dossier
  par défaut ». NeoST retire un dernier composant contenant `*`/`?` avant le test (Dsetpath ne
  définit qu'un RÉPERTOIRE ; vrai TOS ignore la partie fichier). Débloque entrer/écrire/exécuter
  dans les dossiers au bureau. Dossier inexistant reste -34. (`GemdosHd.cpp` gemChDir)
- ✅ **GEMDOS — points en sous-dossier (2026-10-19)** : `Fsfirst`/`Fsnext`
  exposent désormais `.` et `..` quand les attributs et le masque les incluent,
  comme Hatari/FAT ; noms DTA exacts, sans transformer `..` en `+.`. À la
  racine, aucune entrée point ; autres fichiers cachés `.nom` toujours filtrés.
  L’ancienne divergence volontaire de présentation est remplacée par le contrat
  de recherche attendu par les programmes GEMDOS.
- ✅ **GEMDOS — erreur de recherche (2026-10-19)** : `ENOENT` reste une entrée
  à sauter, mais les autres erreurs `stat` remontent en `EINTRN` ; elles ne sont
  plus confondues avec une fin normale `ENMFIL`.
- ✅ **GEMDOS — matching « caractères invalides » (`only_invalid`)** *(MOYENNE)* : `addPathComponent`
  fait désormais DEUX passes distinctes comme Hatari — troncature (`*`, `onlyInvalid=false`) puis
  caractères invalides (`+`→`?`, `onlyInvalid=true`) — et `fsfirst_match` ne fait matcher un `?`
  « invalide » qu'un caractère réellement invalide pour Atari (`filenameInvalidChar`, port de
  `Str_Filename_Invalid_Char`). Plus de risque d'ouvrir le mauvais fichier hôte.
  (`GemdosHd.cpp` vs `gemdos.c:1374-1396`)
- ✅ **GEMDOS — recomposition Unicode NFD→NFC macOS** *(MOYENNE, macOS — CORRIGÉ le 2026-09-02)* :
  `Str_DecomposedToPrecomposedUtf8` (str.c:726) porté en `neost::hostpath::precomposeUtf8`
  (`HostPath.cpp`), table des 53 couples reprise TELLE QUELLE, et branché sur les deux mêmes
  sites que Hatari — `matchHostDirEntry` (≙ gemdos.c:1201/1214) et le listing Fsfirst
  (≙ gemdos.c:3182). `determineMaxPartitions` n'en a pas besoin (Hatari n'y convertit pas
  non plus : seule la première lettre y est lue).
  **Le bug était RÉEL et il est mesuré** : sans la recomposition, un fichier créé avec les
  octets NFD (« cafe » + U+0301, ce que macOS rend à `readdir`) est INTROUVABLE quand on le
  cherche sous sa forme précomposée — vérifié par mutation sur APFS, qui préserve bien les
  octets tels qu'écrits (`gemdos-selftest` : 14 OK → 13 OK / 1 FAIL).
  ⚠ **Ce que le port apporte exactement** : ni NeoST ni Hatari ne convertissent le JEU DE
  CARACTÈRES sur ce chemin (comparaison octet à octet, « conversion charset off » des deux
  côtés) — le gain n'est donc pas un affichage correct des accents côté TOS, mais la
  COHÉRENCE macOS ↔ Linux : le même dossier hôte rend désormais les mêmes noms, de la même
  longueur, donc la même troncature 8.3 et le même aller-retour listage → ouverture.
  Gardé à DEUX niveaux : `selftest_logic` exerce la fonction pure (13 cas, dont l'accent en
  fin de chaîne, la combinaison hors table et la marque tronquée) depuis n'importe quelle
  plateforme — même discipline que `Style` pour les chemins Windows — et `gemdos-selftest`
  exerce le câblage de bout en bout avec un vrai fichier sur disque.
- ✅ **FPU — précision et décimal empaqueté (2026-10-18)** : FSGLMUL/FSGLDIV,
  FSCALE, FMOD et octet AEXC étaient déjà portés. FMOVE/FABS/FNEG appliquent
  maintenant la précision FPCR avec sa plage d'exposant ; FMOVECR garde l'exposant
  étendu et porte aussi les motifs `fpp_cr_undef`, ajustements et CC particuliers.
  Le décimal P utilise `SoftFloatDecimal.hpp`, sans libc flottante : conversion
  dans les deux sens, k ≤ 0, INEX1 entrant et INEX2 sortant. `completeInput`
  conserve les exceptions de conversion et recalcule leur priorité après l'opération.
  Bancs reproductibles : `tools/test_fpu_unary_oracle.py` (1 443 cas) et
  `tools/check_fmovecr_oracle.py` (2 048 cas), véritables fonctions Hatari compilées.
  `tools/test_fpu_decimal_oracle.py --sanitize` ajoute 161 348 contrôles
  décimaux (comparaisons au C original et gardes sur les encodages invalides),
  sans échec ni diagnostic UBSan.
  Les offsets $40–$7F de ce dernier exercent la fonction ROM par CIR ; le décodeur
  CPU d'Hatari les refuse en amont par F-line et n'est pas simulé par ce banc.
  **Garde volontaire** : sortie P d'un étendu non canonique → OPERR+NaN, pour
  éviter les décalages indéfinis du source décimal amont. Le k dynamique reste
  fixé à 17, le registre Dn étant inaccessible par le dialogue périphérique actuel.
- ✅ **FPU FINTRZ — exceptions d’arrondi (2026-10-18)** : le statut local qui force
  le mode vers zéro est maintenant fusionné dans le statut principal, avant FPSR
  et livraison CIR. INEX2 et SNAN ne sont plus perdus. Banc reproductible
  `tools/test_fpu_next_oracle.py --check-mutation` : 1156 cas FINT/FINTRZ,
  zéro échec ; 354 avec le défaut rétabli. Mini-ROM : groupes 53 et 54 dédiés.
- ✅ **FPU — masques FPCR/FPSR non appliqués** *(BASSE — CORRIGÉ)* : les bits réservés sont forcés
  à 0 au chargement depuis `<ea>` — `fpcr_ & 0xFFF0`, `fpsr_ & 0x0FFFFFF8` (`Fpu.cpp:590-591`,
  cf. Hatari `get_features`).

**Choix intentionnels / NeoST plus correct que Hatari (NE PAS « corriger »)**
- **RTC TEST/RESET en écriture seule** — Ricoh EK-086-9908 p.7 réserve
  Eh/Fh à l’écriture. NeoST ne relit plus les commandes mémorisées : zéro
  selon MAME, sans affirmation sur les bits flottants du bus réel. Actions
  RESET conservées ; anciens octets d’archive gardés pour le layout v44.
- **RTC temps émulé** (cycles) vs `localtime()` hôte — déterminisme headless (assumé).
  Le rattrapage conserve désormais les durées au-delà de 90 000 secondes,
  sans boucle seconde par seconde ni changement de source temporelle.
- **RTC Mega-only** — le RP5C15 n'existe **physiquement que sur Mega** (NeoST > simplification Hatari
  qui l'expose sur toute ST/STE).
- **RTC banques et contrôles** — NeoST suit Ricoh EK-086-9908 p.6–7 :
  deux banques, alarmes indépendantes, RESET, ADJ, 12/24 h et compteur
  bissextile. Les chiffres sont conservés sans conversion implicite lors
  d’une écriture du sélecteur ; API DateTime en 24 h. Sonde TOS aux adresses
  2/3 conservée. Sorties CLKOUT/ALARM et modes d’inspection TEST non émulés.
  TIMER EN bas conserve une retenue du diviseur, délivrée à la reprise sans
  rattrapage multiple, avec phase sous-seconde continue (Ricoh p.7).
  Annulation par RESET du diviseur/ADJ déduite du reset des étages, non mesurée.
- **MIDI reprise BREAK** — phase issue du dernier changement CR0..1,
  selon le timer TX ACIA générique d’Hatari ; prochain front conservé après
  snapshot v38. Le backend MIDI d’Hatari est simplifié. Ceci ne porte pas
  les bits physiques. Les départs TDR ordinaires suivent désormais cette même
  phase CR ; changer le diviseur recadence les fronts TSR restants sans modifier
  le format ni les données mémorisés. Archive MIDI inchangée.
- **IKBD phase TX ordinaire (2026-10-19)** — même phase CR pour les départs
  /64 8N1, les reprises BREAK et les TDR suivants. Un changement de diviseur
  recale le TDR en attente ; un TSR engagé garde son stop mémorisé. Autres
  formats/diviseurs et phase SCI exacte toujours hors du modèle. Champs v39 inchangés.
- **SCU encodage bit IRQ1 logicielle** — NeoST utilise le bit 1 (correct) vs bit 0 chez Hatari.
- **FPU transcendantes** : ✅ calculées depuis le 2026-10-20 par le port de `softfloat_fpsp.c`
  (`src/io/SoftFloatFpsp.hpp`), bit à bit comme Hatari (1 050 564 comparaisons, 0 écart). Limites
  connues, communes aux deux : algorithmes FPSP du 68040 et non microcode CORDIC du 68881 (dernier
  bit non garanti sur silicium) ; « zéro » non normalisé après underflow en précision simple ou
  double (`3F81:0…0`, traité Z), probablement un vrai ±0 sur 68881. Socket vide → « not found » —
  correct/hors périmètre.

**Confirmé FIDÈLE 1:1 (scruté cette passe)**
ACSI : réception paquet (A1/ICD/LUN), **toutes** les commandes SCSI (TUR/REQ SENSE/RD-WR 6-10/
INQUIRY/READ CAPACITY/MODE SENSE 00-04-3f/SEEK/FORMAT/SHIP/REPORT LUNS), MODE SENSE géométrie,
table de partitions DOS+Atari, incrément/masque adresse DMA, court-circuit FIFO. · GEMDOS : table
d'interception (23 opcodes), Fopen/Fcreate/Fread/Fwrite/Fseek/Fattrib/Fdatime/Frename/Fdelete,
Dcreate/Ddelete/Dsetpath/Dgetpath/Dfree, handles+aliasing, Pexec/LoadAndReloc/reloc, conversion
chemins, codes d'erreur, multi-partitions C..Z. · FPU : cœur softfloat add/sub/mul/div/sqrt/rem/mod/
roundToInt, vecteurs d'exception+priorités, prédicats FBcc/FScc, **valeurs** des constantes FMOVECR,
FCMP/FTST, octet quotient FMOD/FREM, FSAVE/FRESTORE (idle $1F18/null). · RTC : 16 registres, bank
AM/PM, mode, adresses impaires, init heure hôte. · SCU : gating IRQ (masques Sys/Vme), MFP6/SCC5 sur
VmeIntMask, niveaux 4/2/1, IRQ niveau 5 vectorisée, décodage adresses impaires.

**Bilan 3ᵉ passe** : 1 HAUTE (SCU reset) + 2 ÉLEVÉES FPU (NaN/SNaN) + ~8 moyennes — tous **bornés et
corrigeables sans oracle**, et **tous corrigés le jour même** (cf. le chapeau ci-dessus ; seuls
le délai d'IRQ ACSI et le décimal empaqueté sont portés le 2026-10-18, l'Unicode macOS est
corrigé le 2026-09-02, les arrondis de conversion sortante FPU aussi) (logique pure, pas de cycle-exactness). C'est la passe la plus productive
en correctifs actionnables, justifiant le ciblage des sous-systèmes vierges plutôt qu'un re-balayage.

**4ᵉ passe — couches d'intégration (2026-06-15, workflow 2 agents)**

Couvre les **dernières couches jamais auditées** : le **wrapper CPU/Moira** (`Cpu68k`, câblage
exceptions/IPL/bus-error/IACK/reset) et les **E/S** (joypads/paddles `StePads`, `JoystickInput`,
Centronics). Verdict : **très fidèles**. **2 divergences réelles — toutes deux corrigées** (SCC
No-Vector ; support imprimante Centronics) + des points cycle-exacts déjà cadrés.

> ⚠️ **Oracle Hatari non bâtissable ici** : SDL2 absent du conteneur → les divergences
> **cycle-exactes** (phase CPU↔faisceau, échantillonnage IPL au cycle, latence d'exception, jitter
> E-Clock à l'IACK) restent **bloquées dans cet environnement** ; elles nécessitent une session avec
> SDL2 pour construire `extern/hatari/build`. Déjà cadrées dans `TODO.md §beam-sync`.

**Trouvailles**
- **CPU — SCC No-Vector → mauvais vecteur** ✅ **corrigé** *(moyenne)* : sur IACK niveau 5 avec WR9
  NV armé (`Scc::processIack()` = -1), NeoST renvoyait l'auto-vecteur **29** (`24+level`, $74) au
  lieu du vecteur **spurious 24** ($60) d'Hatari (`iack_cycle` : `vector<0 → 24`). La branche MFP
  était déjà conforme. **Fix** : `Cpu68k.cpp` renvoie 24 sur `v<0` pour le SCC. (Validé : build,
  glue 19/0, boots ST/STE/MegaSTE pixel-identiques.)
- **Centronics — support imprimante** ✅ **corrigé** *(moyenne)* : le `printerSink_` du PSG est
  désormais câblé (`Machine`) → sur chaque front de strobe, l'octet du port B est **capturé dans un
  fichier hôte** (`Machine::setPrinterFile`, option headless `--printer FILE`) et la ligne BUSY
  (GPIP0) est assertée bas, port fidèle de `psg.c:388-390` (`Printer_TransferByteTo` +
  `MFP_GPIP_Set_Line_Input LINE0 LOW`). Sans fichier imprimante : no-op (défaut inchangé). Validé :
  mini-ROM imprimant « NeoST\n » via le protocole Centronics → fichier capturé identique.
- **PSG port A/B en entrée (joysticks parallèles) absent** *(très basse)* : Hatari recompose R14
  bit5 / R15 depuis les joysticks « parallel port » à la lecture (`psg.c:289-312`) — périphérique de
  niche, non émulé par NeoST.

**Confirmé FIDÈLE 1:1**
**CPU** : trame bus-error/address-error groupe 0, double-bus-fault→HALT (2ᵉ faute + SSP impair),
vectorisation IACK MFP niveau 6, auto-vecteurs VBL/HBL + clear pending, reset SSP/PC via overlay ROM,
gating IPL (priorité MFP>VBL>HBL ; SCU sur MegaSTE), STOP, wait-states PSG/MFP/ACIA/bus + E-Clock,
MegaSTE 16 MHz (créneau bus + cache). **E/S** : StePads (multiplexage $FF9202, boutons/directions
pads A/B, DIP MegaSTE 0xBF, paddles REALSTICK, lightpen, bus-errors octet/mot $FF9200-23),
JoystickInput (mapping, ports), suivi du front de strobe Centronics.

**Bilan 4ᵉ passe** : couche d'intégration **solide** ; SCC NV **corrigé** ; support imprimante
Centronics **ajouté** (capture `--printer` + BUSY). Le terrain LOGIQUE est désormais **épuisé** — il
ne reste que le **cycle-exact**, qui exige l'oracle (SDL2 absent ici).

## Documents `docs/IKBD_HATARI_DIFF.md` et `docs/SOUND_HATARI_DIFF.md` supprimés (2026-06-15)

*Trois passages retirés de `docs/HATARI_DIVERGENCES.md` (Mode d'emploi, § 5 et § 6) le 2027-01-01 ; ils racontaient
la suppression de deux documents, faite par le commit `35cb30e0d` du 2026-06-15 (`git log --diff-filter=D`).*

Les deux documents qui précédaient celui-ci, `docs/IKBD_HATARI_DIFF.md` et
`docs/SOUND_HATARI_DIFF.md`, décrivaient un code plus ancien et listaient comme absents des
comportements implémentés depuis ; ils ont été supprimés (verdicts repris en § 6 et § 5).

L'ancien `docs/SOUND_HATARI_DIFF.md` (table DAC, ET ton/bruit, filtres, FIFO, start == end,
resets, `Mfp::reset`) a été supprimé : tout y était implémenté.

L'ancien `docs/IKBD_HATARI_DIFF.md` (TIE, master reset,
`$08`/`$1A`/`$19`/`$20`/`$21`/`$87-$9A`, pause, overrun, cadence, quirks de reset) a été
supprimé : tout y était implémenté.

## Trame de bus error 68000 sous Musashi (cœur retiré) (non daté, avant le 2026-07-12)

*Entrée historique retirée de `docs/IMPLEMENTED.md` « Bus, bus error & cartouches de diagnostic » le 2027-01-01 :
le cœur Musashi n'existe plus (`enum class CpuCore { Moira }`, `src/core/Cpu68k.hpp`), `m68kcpu.h` est absent de
`src/`. Texte d'origine.*

- **Trame de bus error 68000 dans Musashi** (historique — cœur retiré depuis ; Moira empile la
  trame 68000) (`m68kcpu.h`) : empilait la trame 68010
  (format-8, 58 o) au lieu de la trame 68000 (14 o) → les handlers `adda #8 ; rte` des
  diags revenaient sur PC corrompue. **Le déblocage principal.** Adresse fautive
  (`m68ki_aerr_*`) renseignée → diags affichent la vraie adresse.

Mentions des deux cœurs retirées au même passage (validations d'époque, faites quand Musashi existait encore) :
- modèle des bus errors : « Suivi par les DEUX cœurs » ;
- séparation user/superviseur : « Code fonction de la trame d'exception (user/super) désormais correct sous Musashi aussi », ROM de test validées « 2 cœurs » ;
- cartouches de diagnostic : les trois atteignaient leur menu et passaient la batterie Z « sur les 2 cœurs » ;
- compteur de trame DMA live : mini-ROM « identique Moira/Musashi » ;
- fidélité I/O du PSG : batterie Z « byte-identique sur Musashi ET Moira » ;
- double bus fault : « Musashi retiré » ;
- erreurs d'adresse : « l'ancien `M68K_EMULATE_ADDRESS_ERROR` de Musashi étant retiré ».

## Rick Dangerous.stx : faux bogue « plante après titre » (non daté)

*Récit d'un faux bogue retiré de `docs/IMPLEMENTED.md` « Disquette » le 2027-01-01 ; les faits matériels (piste 0,
secteur 6, CRC faux volontaire, données chevauchantes, statut bit 3, pas de RNF) restent dans la puce « Images STX
(Pasti) » de `docs/IMPLEMENTED.md`. Texte d'origine.*

- **Rick Dangerous.stx** (signalé « plante après titre ») : en fait **fonctionne** —
  le rapport était périmé (le test headless n'injectait pas d'entrée). Chargement des
  pistes 0-48 puis re-lecture de protection (piste 0, secteur 6 : **erreur CRC
  volontaire + offset de données chevauchant**, correctement émulée) → **écran-titre
  « RICK DANGEROUS »** (SPACE) → **jeu** (feu). Le secteur-protection à CRC erronée est
  rendu fidèlement (statut bit 3, données lues, RNF absent).

---

## Inventaire par sous-système

Le détail de **ce qui est implémenté, puce par puce** — Cœur & boot, machines & mémoire,
Vidéo/Shifter, MFP, IKBD/ACIA, FDC & DMA, GEMDOS HD, Audio, Bus error & cartouches de
diagnostic, Frontend & outillage — a été déplacé dans
**[`docs/IMPLEMENTED.md`](../IMPLEMENTED.md)**. Ce fichier-ci reste la chronologie ;
celui-là répond à « NeoST gère-t-il X ? ».
