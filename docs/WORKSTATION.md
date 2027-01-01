# Station de travail NeoST

Ce document réunit deux sujets. La première moitié décrit le produit **NeoST Workstation** : profils Ocean et Graphite (FreeMiNT, XaAES, TeraDesk, fVDI), installation, démarrage accéléré, arrêt propre, page web. La seconde décrit les **NatFeats**, utilisables sur toute machine : options, fVDI, HostFS, presse-papiers, Ethernet `nfeth`, contrat de l’appel.
L’ouvrir pour installer ou dépanner un profil Workstation, ou pour activer et tester NatFeats, fVDI, HostFS ou `nfeth`.
Bancs : `tools/check_workstation.py`, `check_workstation_gui.py` et `check_workstation_install.py` (profil), `node tools/check_web_jspi.mjs --only wsboot` (page web), `tools/run_natfeats.py` et `tools/run_nova_xaaes.py` (NatFeats, XaAES).

## Profil NeoST Workstation

Le profil associe le Falcon 68040 générique de NeoST à 32 MHz, 14 Mio de ST-RAM, 64 Mio de RAM rapide, EmuTOS 1.4 US, FreeMiNT 1.19, XaAES, TeraDesk, TOSWIN2 et fVDI en 32 bits. L’organisation reprend l’idée du [bureau FreeMiNT du FireBee](https://firebee.org/fb-bin/page?label=freemint_setup&lng=EN). Le processeur invité est un 68040. Ce noyau `mintara.prg` démarre sans protection mémoire PMMU ([C] `mintara.prg` du paquet `816d5f70`, message « WARNING: PMMU is requested but not present, disabling. » au décalage `$4C121` du fichier, alors que sa ligne de compilation en `$4B07D` porte `-DWITH_MMU_SUPPORT` ; ce texte figure aussi dans `mint040.prg` en `$4BF49`, et sa présence dans un fichier ne prouve pas son affichage : celui-ci est le constat de [Messages attendus au journal](#messages-attendus-au-journal), non rejoué ici ; [F] la raison pour laquelle ce noyau ne trouve pas de PMMU sous NeoST n’a pas été lue dans ses sources : la trancherait le test qui précède ce message dans `sys/` de FreeMiNT `816d5f70`).

Dans le sélecteur de machines, le profil choisi redémarre la machine dans la fenêtre courante. S’il n’est pas encore installé, NeoST l’installe d’abord depuis le disque de départ du paquet, sans terminal ni réseau, puis le démarre.

| Machine | Dossier | Disponibilité |
| --- | --- | --- |
| NeoST Workstation 1440x900 Ocean | `workstations/Ocean` | Application |
| NeoST Workstation 1920x1080 Graphite | `workstations/Graphite` | Application |
| NeoST Workstation 800x600 Ocean | `ocean.img.gz` | Web |

### Depuis le menu des modèles

#### Recherche du profil

NeoST ouvre le premier profil complet dont le manifeste correspond au modèle : le dossier choisi par **Open existing...** (clé `workstation_dir_ws-ocean=` ou `workstation_dir_ws-graphite=` de `neost.cfg`), puis `workstations/<Ocean|Graphite>` dans le dossier de données de l’utilisateur, puis `workstations/` auprès de l’application (profils fabriqués par `tools/workstation.py` dans l’arbre des sources).

#### Dossier de données

C’est le dossier de `neost.cfg` ([règle](../src/util/ConfigPath.hpp)), hors du paquet, donc gardé à la mise à jour de NeoST :

| Paquet | Profil Ocean |
| --- | --- |
| macOS (`NeoST.app`) | `~/.config/neost/workstations/Ocean` (`$XDG_CONFIG_HOME/neost/…` s’il est posé) |
| Linux (AppImage) | `~/.config/neost/workstations/Ocean`, même règle |
| Windows (zip) | `workstations\Ocean` à côté du `neost.cfg` portable (dossier parent de `neost.exe` s’il est inscriptible), sinon `%APPDATA%\neost\workstations\Ocean` |
| Arbre des sources | `workstations/Ocean` à la racine, comme `tools/workstation.py` |

#### Installation depuis le paquet

Le paquet livre `workstation/starter.lzma` et `starter.ini`. NeoST en tire l’image du thème (CRC-32 vérifié), copie EmuTOS 512 Ko US du paquet, écrit `workstation.ini` (`source=package`), `README.txt` et le dossier `Shared`. Tout s’écrit dans un dossier voisin `.neost-install-…`, renommé en dernier : une installation interrompue ne laisse jamais un profil pris pour valide (le reste est retiré après une heure). Un dossier existant n’est jamais remplacé : s’il ne correspond pas au modèle, la fenêtre *Install Workstation* le dit et propose **Open existing...**. Sans disque de départ (build local qui ne l’a pas fabriqué), la même fenêtre donne la commande d’installation.

#### Services ouverts par le menu

Ouvert par le menu, le bureau démarre avec tout ce qui existe :

| Service | État | Remarque |
| --- | --- | --- |
| NatFeats, fVDI 32 bits | actifs | |
| Presse-papiers texte | actif | celui du bureau de l’ordinateur ; privé dans les parcours pilotés (`--run-frames`, `--heat-at`) |
| Ethernet `eth0` | actif, NAT intégré | configuré par `mint.cnf` ; adresses et boucle locale : [Ethernet nfeth](#ethernet-nfeth) |
| `Shared` du profil sur P: | actif, **en écriture** | voir ci-dessous et [HostFS](#hostfs) |
| MIDI | sorties de NeoST | sans aucune sortie réglée (cas d’un compte neuf : le MT-32 n’a pas de ROM Roland dans les paquets), synthé General MIDI intégré |

Le partage est le dossier `Shared` du profil, créé vide pour ce bureau : jamais le dossier personnel. Il est en écriture pour que les fichiers passent dans les deux sens ; un programme invité ne peut toucher qu’à ce dossier ([HostFS](#hostfs) ne suit pas les liens symboliques). **Computer → Workstation** retire un service pour la session, et la configuration d’avant la session revient en quittant la Workstation. Si le NAT ou le dossier ne s’ouvrent pas, NeoST démarre sans eux.

#### Disque de départ : contenu et fabrication

`tools/build_workstation_starter.py` installe Ocean et Graphite avec `tools/workstation.py` (le profil complet, terminal compris, plus `README.TXT` sur C:), puis écrit les deux images bout à bout dans un flux LZMA « alone » (dictionnaire de 32 Mio) : 3,69 Mo pour 2 × 31 Mio. Le disque garde l’ensemble que sert déjà la page web avec `freemint-040.ide.gz` (instantané FreeMiNT 816d5f70) : noyau, pilotes, XaAES, bash, coreutils, ping, e2fsprogs, dosfstools, TOSWIN2 et QED, avec TeraDesk et fVDI. Licences et sources publiées : [Provenance des archives](#provenance-des-archives-correctif-fvdi-et-bancs-du-profil).

**Démarrage de l’invité.** Au démarrage, bash exécute `wsboot.sh`, qui configure `eth0` et choisit le presse-papiers de l’hôte, ou `C:\CLIPBRD` quand ce service est coupé pour la session ; XaAES lance TOSWIN2, sans fenêtre tant qu’aucun programme TOS ne l’ouvre (aucune icône de terminal sur le bureau, comme dans le profil complet).

```sh
python3 tools/build_workstation_starter.py          # build/workstation/starter.{lzma,ini}
python3 tools/check_workstation_install.py          # compte neuf simulé, environ 3 min
```

#### Banc de l’installation (check_workstation_install)

Le banc monte un paquet macOS factice et un `XDG_CONFIG_HOME` vide : la palette choisit Ocean, qui s’installe et démarre jusqu’au bureau ; bash a exécuté `wsboot.sh` et XaAES a lancé TOSWIN2 ; une sonde TOS propre au banc, ajoutée au disque installé, crée `C:\PERSIST.TXT` sous FreeMiNT et envoie un datagramme UDP par `eth0` ; NeoST relancé rouvre le même profil, et le fichier est toujours là. Graphite, choisi ensuite, s’installe et démarre en 1920 × 1080. Il vérifie aussi qu’un dossier étranger n’est pas remplacé et qu’**Open existing...** ouvre un profil installé. Il tourne au palier `full` (`workstation-install`) et se dit SKIP sans disque de départ ni mtools.

### Démarrage accéléré, aide et arrêt propre

#### Démarrage accéléré

Un profil Workstation (menu des modèles ou `--workstation DIR`) démarre au rythme de l'hôte, son coupé, jusqu'au bureau, puis revient à 100 % ; une touche ou un clic rend la main tout de suite. Seul le rythme change : la machine joue les mêmes trames dans le même ordre, et le son est produit comme à 100 % sous un volume maître nul. Réglage **Fast boot to the desktop** (Computer → Workstation, `workstation_fast_boot=` de `neost.cfg`, actif par défaut ; `--fast-boot 0|1` au lancement). Le bureau suit le démarrage par deux observations de l'hôte, hors état sauvegardé : les appels du pilote fVDI (`NfVdiActivity`) et les commandes reçues par le disque IDE (`FalconIde::commandCount`).

| Étape du bandeau | Événement | Trame (Ocean, 60 Hz) |
| --- | --- | --- |
| EmuTOS | mise sous tension ou reset | 0 |
| FreeMiNT | premier appel du pilote : `FVDI.PRG` du dossier AUTO, juste avant le noyau | ~529 |
| XaAES | `OpenWk` : XaAES ouvre la station physique en haute résolution | ~895 |
| Bureau | premier `TextArea` après `OpenWk` (barre de menus) | ~1327 |
| Prêt | `OpenWk` vu, puis 2 s émulées sans appel fVDI (hors pointeur) ni commande disque | 1800 (Graphite 1831) |

[D] Relevé sous NeoST @ 273c7d571 le 2026-12-18 (headless, profil Ocean) : entre `OpenWk` et la fin du dessin du fond (trame ~1690), le plus long silence commun au pilote et au disque mesure 29 trames ; 2 s en valent 4 fois. Garde : 150 s émulées sans bureau, retour à 100 %. Le bandeau s'affiche sous l'écran Atari, dans l'interface et non dans l'image, et disparaît à l'arrivée du bureau. Équivalence avec un démarrage à 100 % : sous `--arch-hash-every 100`, `cpu=` est identique aux 24 relevés jusqu'à la trame 2400 ; `machine=` ne l'est que jusqu'à la trame 800, FreeMiNT écrivant ensuite sur le disque, dont la date entre dans l'empreinte. Temps de lancement mesurés (Ocean et Graphite, à 100 % et en accéléré) et texte complet de la preuve : [PERFORMANCE § 10, temps de lancement et preuve d'équivalence](PERFORMANCE.md#démarrage-accéléré-de-la-workstation-au-bureau--temps-de-lancement-et-preuve-déquivalence-2026-12-18).

#### Aide à l'arrivée

Une fois le bureau prêt, la fenêtre **NeoST Workstation is ready** donne la taille du bureau, les boutons **Full screen** et **Maximize window**, la façon de donner la souris à l'Atari et la commande d'arrêt. Elle ne revient plus après **OK** (`workstation_help_shown=1`).

#### Arrêt propre

**Machine → Shut down Workstation** (aussi dans la palette et la page Workstation) demande l'arrêt à XaAES comme le ferait l'utilisateur : Ctrl+Alt+H, puis la lettre O dans l'alerte « Halt System » (le bouton par défaut de cette alerte est Cancel). XaAES ferme les applications, puis FreeMiNT envoie SIGTERM, synchronise, démonte C: et appelle `NF_SHUTDOWN` : la machine s'éteint et le panneau **NeoST Workstation is shut down** propose **Start again** ou **Close NeoST**. Mesuré : 0,6 s entre la demande et l'extinction sur le bureau au repos. Fermer la fenêtre, **File → Quit**, **Quit NeoST** de la palette, choisir un autre modèle, reprendre un état sauvegardé, appliquer des réglages (**Apply and restart**) ou démarrer un autre TOS (fenêtre ROMs, page ROM, TOS déposé puis **Install a TOS**) pendant que FreeMiNT tourne demande d'abord : **Shut down cleanly** (puis ferme NeoST ou change de modèle), **Power off now** ou **Cancel**. Si XaAES ne montre pas son alerte en 5 s, ou si FreeMiNT n'a pas fini en 30 s (une application attend une réponse), NeoST le dit et propose d'attendre, de couper ou d'annuler. Un arrêt choisi dans XaAES lui-même éteint aussi la machine sans fermer NeoST.

Sources [C] FreeMiNT 816d5f70 : `xaaes/src.km/k_keybd.c:835-856` (Ctrl+Alt+H), `k_main.c:1405-1440` (alerte, bouton 2 = OK), `init.c:733-734` (`s_hutdown(SHUT_POWER)`), `sys/dos.c:656-780`, `sys/arch/halt.c:80-83` (`hw_poweroff` → `nf_shutdown`). Le disque de départ n'est pas modifié. FreeMiNT retire le bit « propre » de la FAT de C: au montage et le repose au démontage ([C] `sys/fatfs.c:5672-5676` et `7830-7834`) : après **Shut down cleanly** il est posé, après une fermeture à chaud il reste retiré (le noyau signale alors un système de fichiers non vérifié). Le banc `check_workstation_install.py` le contrôle.

#### Messages attendus au journal

Quatre messages des invités sont normaux sur ce profil ; NeoST ajoute sous chacun une ligne `[natfeats] (expected on this profile: …)`, le texte de l'invité restant intact : `NF_CONFIG not available` (EmuTOS), `BOOTSTRAP natfeat not available` (FreeMiNT), `Font directory specified without FreeType support!` (fVDI), `PMMU is requested but not present` (noyau `mintara.prg` sans protection mémoire). Toute autre ligne passe sans commentaire.

#### Limites de l'aide et de l'arrêt

L'aide à l'arrivée n'existe que dans l'application de bureau ; la page web a le démarrage accéléré, les étapes et l'arrêt propre (§ « Ocean dans le navigateur »). L'arrêt passe par le clavier de XaAES : un bureau occupé par une autre alerte, ou une disposition qui ne place pas O à la touche `$18`, le fait échouer proprement (message, puis choix).

### Installer et démarrer depuis les sources

Depuis la racine du dépôt, disposer du binaire `build/neost`, de Python 3.10 ou plus récent et de mtools (sur macOS, `brew install mtools`). Le lanceur [NeoST Workstation.command](../NeoST%20Workstation.command) fonctionne par double-clic dans le Finder. Il installe Ocean si le dossier n’existe pas. En terminal, la variante `--graphite` installe et lance un second bureau indépendant.

```sh
./"NeoST Workstation.command"
./"NeoST Workstation.command" --graphite
```

On peut séparer l’installation du lancement. Exécuter uniquement la commande de lancement quand le profil existe déjà.

```sh
python3 tools/workstation.py install
python3 tools/workstation.py run
# Avec les trois services, dossier Shared en lecture seule
python3 tools/workstation.py run --ethernet --clipboard --share
# Autre profil, exemple de montage en écriture
python3 tools/workstation.py install --theme graphite --profile workstations/Graphite
python3 tools/workstation.py run --profile workstations/Graphite --share --write
```

Chaque dossier contient le disque IDE personnel `workstation.img` de 31 Mio, le manifeste `workstation.ini`, la copie d’EmuTOS et le dossier `Shared`. L’installation refuse un répertoire existant. Les bureaux ont chacun leurs fichiers et leurs réglages. Arrêter FreeMiNT par **Machine → Shut down Workstation** avant de fermer NeoST, et sauvegarder le dossier quand la machine est éteinte. Un verrou sur le manifeste empêche deux lancements simultanés du même profil par `--workstation`. Les fichiers personnels sous `workstations/` sont exclus de Git.

**Lancement direct : `--workstation DIR`.** `./build/neost --workstation DIR` démarre le profil du dossier indiqué. NeoST ignore alors les préférences usuelles de `neost.cfg` et ne les réécrit pas ; les services restent coupés tant qu’une option ne les autorise pas ([table des options](#options-natfeats---natfeats---fvdi---hostfs---nf-ethernet---nf-clipboard)) ; fVDI s’active automatiquement. Un dossier d’avant Ocean et Graphite s’ouvre de la même façon par son chemin, par exemple `workstations/NeoST` pour l’ancien Ocean en Full HD.

- **Fichiers**. Avec `--share`, ouvrir **Host Files** sur P:. Le raccourci reste visible sans montage. Avec `--share /chemin`, seul ce dossier remplace le partage par défaut. Ajouter `--write` pour permettre les modifications. Règles du montage : [HostFS](#hostfs).
- **Presse-papiers**. Avec `--clipboard`, XaAES utilise le fichier texte partagé de `U:\HOST\CLIPBRD`. Sans cette option, il conserve un dossier local sur C:. Conversions et limites : [Presse-papiers NatFeats](#presse-papiers-natfeats).
- **Réseau**. Avec `--ethernet`, le script invité configure `eth0`, la route et le DNS du NAT. Le banc teste la passerelle locale. Adresses et interruption : [Ethernet nfeth](#ethernet-nfeth).
- **Présentation**. Ocean et Graphite installent chacun un jeu de couleurs et de textures XaAES, des icônes CICON et un paysage original au format MFDB. Le fichier `C:\MINT\1-19-816\XAAES\1440900.32\XA_FORM.MFD` pour Ocean (dossier `19201080.32` pour Graphite) contient les pixels du fond, quatre octets par pixel dans l’ordre 00 RR VV BB. Le rendu se fait dans l’invité.

### Ocean dans le navigateur

Construire la cible `neost-web` (ici avec `-DNEOST_WEB_FREE_ONLY=ON`), qui prépare un disque neuf à partir des archives vérifiées, puis servir `wasm/` localement (`--bind 127.0.0.1` pour rester sur la boucle locale) : [DEV § WebAssembly : construire et servir](../DEV.md#webassembly--construire-et-servir).

Ouvrir [Ocean](http://127.0.0.1:8000/?profile=ws-ocean) ou le choisir dans le menu. Le site et le ZIP Web livrent `ocean.img.gz`, chargé uniquement quand Ocean démarre. Le disque public démarre FreeMiNT, XaAES et TeraDesk avec fVDI en 800 × 600 sur 32 bits. Ouvrir `README.TXT` sur C: pour lire la présentation et retrouver les liens vers leurs sources. Le navigateur travaille sur une copie en mémoire. **Recharger la page efface les modifications.** Les services de partage de l’application native restent désactivés et le Web tourne à la cadence de la machine choisie. Sources du disque et correctif fVDI : [Provenance des archives](#provenance-des-archives-correctif-fvdi-et-bancs-du-profil).

**Démarrage accéléré et arrêt dans la page.** Même suivi que le bureau (`src/WorkstationBoot.hpp`, commun aux frontends), branché dans `src/web/main_web.cpp` ; la page affiche sous l’écran « Starting NeoST Workstation... Loading FreeMiNT (2/4) » avec une barre d’étapes, puis « NeoST Workstation is ready ». Case **Fast start** (`neost.wsFastBoot` de `localStorage`, cochée par défaut, relue par le cœur avant la première trame). La boucle web ne joue qu’une trame par tâche (`FramePacer::runStep`, [PERFORMANCE § 10](PERFORMANCE.md#10-neost-workstation--la-ram-rapide-du-68040-2026-12-18)) : en accéléré, chaque trame est due et les tâches s’enchaînent par `MessageChannel` sans attendre l’horloge, avec une garde de 100 ms sans tour `requestAnimationFrame` pour que l’onglet affiche et reçoive les entrées. Le son est produit comme à 100 %, puis jeté au lieu d’être mis en file (la file de la page se serait remplie plus vite qu’elle ne se vide). Une touche, un clic, un tap ou une touche du clavier à l’écran rend le rythme réel.

Temps jusqu’au bureau et coût d’une trame en wasm : [PERFORMANCE § 10, première mesure dans la page web](PERFORMANCE.md#démarrage-accéléré-dans-la-page-web--première-mesure-sur-un-mac-chargé-2026-12-19), qui garde aussi la passe à 38,2 s où l’accéléré n’a rien gagné, sans cause établie ([F] à remesurer sur un hôte calme) ; ce qui borne encore l’accéléré : [TODO](../TODO.md), « Web : l’émulation borne le démarrage accéléré ». Entre la demande d’arrêt et l’extinction, bureau au repos : 0,6 et 1,4 s (Chrome 159 sans écran, Mac M1 de 8 Go chargé, 2026-12-19).

Le bouton **Shut down Workstation** (actif une fois XaAES lancé) joue la même séquence que le bureau ; la machine éteinte ne joue plus de trame et **Start again** la redémarre à froid. Alerte jamais vue ou FreeMiNT trop long : **Try again**, **Keep waiting**, **Cancel**. **Limite du navigateur** : fermer ou recharger l’onglet ne peut pas attendre l’arrêt (`beforeunload` permet seulement de demander confirmation, et rien d’asynchrone ne s’y termine) ; la page demande confirmation comme pour toute session en cours. Le disque Ocean de la page étant une copie en mémoire, un rechargement repart de toute façon du disque d’origine : l’arrêt propre sert ici à finir la session comme sur la machine, pas à sauver le disque.

Le banc `node tools/check_web_jspi.mjs --only ocean,profiles` vérifie le sélecteur et le fond de bureau jusqu’à la dernière ligne avec le paquet local ; `--only wsboot` mesure le temps jusqu’au bureau avec et sans Fast start, lit les étapes affichées, mène l’arrêt jusqu’à l’extinction, puis **Start again** et le retour au rythme réel sur une touche.

### Provenance des archives, correctif fVDI et bancs du profil

L’installateur vérifie les tailles et empreintes SHA-256 du [paquet FreeMiNT](https://atari.joska.no/snapshots/freemint/bootable/freemint-1-19-816d5f70-tt_falcon_clones.zip) et du [pilote fVDI 020](https://atari.joska.no/snapshots/fvdi/fvdi-0.96a-57454496-020.zip) avant extraction. `--offline` impose le cache `build/os-media` ou les deux archives indiquées par `--mint` et `--fvdi`. `--cache DIR` change le cache. La ROM libre est celle du dépôt. Les composants conservent leurs licences respectives, voir [FreeMiNT](https://github.com/freemint/freemint/blob/816d5f70/COPYING), [fVDI](https://github.com/freemint/fvdi/blob/57454496eceb4e4b3e093333d22e8ac4d24ff451/fvdi/readme.now) et le fichier DOC/COPYING de TeraDesk. Le disque natif est fabriqué localement. Le paquet Web fabrique une image distincte avec une sélection de composants et joint leurs sources.

**Licences et sources publiées.** Le disque de départ des paquets de bureau suit le même traitement des licences que la page web : les programmes de l’instantané gardent les licences et notices rangées avec eux sur le disque, et les sources de FreeMiNT, TeraDesk et fVDI aux révisions épinglées sont publiées avec chaque version (`NeoST-<version>-workstation-sources.zip`, 11,9 Mo, voir `packaging/workstation/SOURCES.txt`). Pour la page web, les sources du disque et le correctif fVDI accompagnent le paquet dans `ocean-sources/`.

Le [pilote ARAnyM de fVDI](https://github.com/freemint/fvdi/blob/57454496eceb4e4b3e093333d22e8ac4d24ff451/fvdi/drivers/aranym/spec.c#L387) arrondit la hauteur du bureau à un multiple de 16. Sans correction, XaAES reçoit 896 lignes sur 900 pour Ocean et 1072 sur 1080 pour Graphite. [C] `fvdi/gemsys/aranym.sys` de `fvdi-0.96a-57454496-020.zip` (SHA-256 du pilote `01a7dad00912b675c58fc2778f18a5d86d6e35b4949154b8224516d311930b6d`) : `andi.w #$fff0,d2`, `subq.w #1,d2`, `move.w d2,$48(a2)` aux décalages `$1718` et `$17C4` du fichier ; la ligne source correspondante, `max_y = (height & 0xfff0) - 1`, est recopiée dans `packaging/web/fvdi-full-height.patch` (`spec.c:387`). 900 et 1080 masqués par `$fff0` donnent 896 et 1072 : le masque tronque au multiple de 16 inférieur. Sur la seule copie locale du pilote vérifiée par empreinte, `full_height` neutralise le masque des deux occurrences compilées. Le changement source équivalent est `wk->screen.coordinates.max_y = wk->screen.mfdb.height - 1;`. L’archive, l’émulateur et les autres modes de lancement gardent le comportement original.

Les deux vérifications suivantes travaillent sur des copies jetables. La première utilise un presse-papiers privé et un partage temporaire. Elle contrôle le journal de XaAES, le processus TeraDesk, la dernière ligne de l’écran, la lecture et l’écriture et trois réponses au ping. La seconde ouvre une fenêtre et vérifie aussi l’isolation des réglages.

```sh
python3 tools/check_workstation.py --screenshot /tmp/workstation.ppm
python3 tools/check_workstation_gui.py --profile workstations/Ocean --frames 3600
```

## Options NatFeats (--natfeats, --fvdi, --hostfs, --nf-ethernet, --nf-clipboard)

Le bureau propose ces réglages dans **Computer → Workstation**. **Apply and restart** redémarre la machine. Sur une machine Atari ordinaire et avec `--workstation DIR`, tout est désactivé par défaut ; un profil ouvert par le menu des modèles démarre avec ses services (voir plus haut). Le bureau mémorise les choix NatFeats et vidéo ainsi que le dernier chemin HostFS. Le montage, l’écriture, le réseau et le presse-papiers demandent une nouvelle activation à chaque session. On peut aussi passer les options en ligne de commande au bureau ou à `neost-headless`. Les services virtuels activent automatiquement le socle NatFeats. La [carte Nova](NOVA.md) fonctionne indépendamment.

| Option | Effet | Logiciel invité |
| --- | --- | --- |
| `--natfeats` | Console, compteur de cycles, contrôle d'exécution | EmuTOS, programme utilisant les Native Features |
| `--fvdi` | Affichage virtuel en 8, 15, 16, 24 ou 32 bits | fVDI et son pilote `aranym.sys` |
| `--nova` | Carte ET4000AX sur TT ou Mega STE | EmuTOS ou pilote Nova. Incompatible avec `--fvdi` |
| `--nf-clipboard` | Lecture et écriture du texte du presse-papiers de l'hôte, bureau uniquement | FreeMiNT et `aranym.xfs` |
| `--hostfs DIR` | Un dossier en lecture seule sur P: | FreeMiNT avec HostFS v4 |
| `--hostfs-write` | Autorise les modifications dans le dossier indiqué par `--hostfs DIR` | FreeMiNT avec HostFS v4 |
| `--nf-ethernet` | Une interface Ethernet sur le NAT intégré | FreeMiNT avec `nfeth.xif`, [Linux/m68k](../linux/README.md) avec `CONFIG_NFETH` |

## fVDI sous EmuTOS : GEM en couleur

Exemple avec le [paquet fVDI 020](https://github.com/freemint/fvdi/tree/5745449) sans FreeType. Sur une copie du disque C:, placer `AUTO/FVDI.PRG`, `GEMSYS/ARANYM.SYS` et le fichier de configuration `FVDIARA.SYS` sous le nom `FVDI.SYS` à la racine. Le paquet testé sélectionne le mode 1, soit 1024 × 768 en 32 bits.

```sh
./build/neost-headless roms/etos512uk.img --machine tt --tt-ram 4m --mem 4m \
    --gemdos /tmp/fvdi-c --no-disk --fvdi --frames 1100 --screenshot /tmp/gem.ppm
```

Le bureau et la capture finale affichent la surface lorsque le pilote ouvre sa station. La limite est de 4 096 pixels par axe et 8 388 608 pixels au total. Les entrées passent par l'IKBD. Le texte peut revenir au rendu du pilote invité. Le débogueur du Shifter, les mesures raster et l'enregistrement vidéo continuent de suivre la sortie Atari native.

## Bureau FreeMiNT avec XaAES

Le banc [XaAES](../tools/run_nova_xaaes.py) démarre un TT avec 4 Mio de ST-RAM et 32 Mio de TT-RAM. Il installe la VDI avant le noyau dans AUTO sur un disque SCSI temporaire. Il vérifie le mode ouvert dans le journal XaAES, la présence du processus TeraDesk et les pixels du bureau. Pour fVDI, le pilote du paquet 020 ouvre un écran de 1024 × 768 en 32 bits.

```sh
python3 tools/run_nova_xaaes.py /tmp/fvdi-latest-020.zip \
  build/os-media/freemint-1-19-428c9f2f-tt_falcon_clones.zip --mode fvdi --keep /tmp/tt-fvdi
```

Le noyau, XaAES et TeraDesk viennent du paquet TT/Falcon. Le thème, les icônes et le fond dépendent des fichiers installés dans le système invité. Voir [Nova](NOVA.md) pour les variantes ET4000.

## Utiliser les services FreeMiNT

Le noyau doit intégrer `WITH_NATIVE_FEATURES`. Dans le paquet TT/Falcon/clones `816d5f70`, `mint040.prg` ne publie pas ces appels aux pilotes. Le banc installe le noyau 040 `mintara.prg` intact sous le nom choisi par le chargeur sur une image temporaire. Ce noyau inclut HostFS. [C] Binaires de `freemint-1-19-816d5f70-tt_falcon_clones.zip` (SHA-256 `d3fbff3c42b936ad56312d85cd79c8ccec98ea8f4855d94b94e39805b38c601e`) : la ligne de compilation de `mintara.prg` (décalage `$4B07D` du fichier) porte `-DWITH_HOSTFS -DBOOTSTRAPABLE -DWITH_NATIVE_FEATURES`, et la bannière « HostFS Filesystem driver version 0.04 » s’y trouve vers `$53BD7` ; celle de `mint040.prg` (`$4AE8D`) n’a aucun des trois, et ce fichier ne contient ni `NF_NAME` ni `HOSTFS`. Copier `aranym/nfeth.xif` et, pour le presse-papiers, `aranym/aranym.xfs` dans le répertoire des pilotes de cette version.

### HostFS

HostFS rend le dossier visible via `U:\P`. Les noms longs doivent être représentables dans le jeu Atari. Sur les hôtes POSIX, chaque composant est ouvert sous le répertoire sélectionné, sans suivre les liens symboliques. Sous Windows, le parcours utilise des handles relatifs et refuse les points de réanalyse. Sous Windows, le renommage ne remplace pas une destination existante et peut nécessiter la fermeture des fichiers dans le dossier. Le banc Windows est compilé avec MinGW. La validation native est confiée au job `hostfs-windows` de la CI. Le Web ne propose pas de montage. Avec **Allow HostFS writes**, l’invité peut créer, modifier, renommer et supprimer des fichiers dans le dossier. Toute application invitée peut lire les fichiers du partage. Réserver un répertoire à cet usage.

### Presse-papiers NatFeats

Le pilote expose `U:\HOST\CLIPBRD\SCRAP.TXT`. Le service convertit le texte Atari ST et UTF-8 ainsi que les fins de ligne. Il accepte au plus 1 Mio par transfert de texte et remplace les glyphes inconnus par `?`. Une fois activé, tout programme invité peut lire et remplacer le texte du bureau. La commande headless `--nf-clipboard-text TEXTE` initialise un presse-papiers en mémoire isolé du bureau pour le banc invité. La fermeture après une ouverture en écriture sans données vide le texte. Le pilote `aranym.xfs` effectue cette opération avant de rouvrir le fichier pour une redirection shell.

### Ethernet nfeth

L'interface `eth0` utilise le NAT de NeoST ([NAT intégré](EXTENSIONS.md#nat-intégré---nat-gui-network) : adresses, liste blanche, ports publiés). Elle fonctionne sans carte sur le port cartouche. L'activation permet les connexions sortantes. Les ports publiés (`--nat-forwards`, page Network du bureau) s'y appliquent aussi, sauf si le NAT de la NE2000 est actif : il les garde. La boucle locale de l'hôte reste inaccessible par défaut. Le DNS virtuel est `10.0.2.3`. Dans le shell invité, configurer la route avant le ping.

```sh
ifconfig eth0 addr 10.0.2.15 netmask 255.255.255.0 up
route add default eth0 gw 10.0.2.2
ping -c 3 10.0.2.2
```

Le pilote acquitte chaque paquet avec `XIF_IRQ`. Le niveau 5, vecteur 29, permet au noyau testé de traiter ARP à temps (au niveau 3, quatre requêtes ARP partaient avant le premier acquittement). Le SCC garde la priorité pour son vecteur propre. [D] [ARAnyM, ethernet.cpp, lignes 548 à 571](https://github.com/aranym/aranym/blob/657080fe5c983e6e5e7d5054f08350bdd76a8da7/src/natfeat/ethernet.cpp#L548-L571).

## Contrat des NatFeats : opcodes, adresses, socle, états sauvegardés

Le délégué des instructions illégales de Moira distribue `$7300` et `$7301` uniquement si les NatFeats sont actives. Les paramètres commencent à SP+4 et le résultat revient en D0. L'identifiant réserve 20 bits à la sous-fonction. [D] Hatari @ `36a8acf0`, même convention : `src/m68000.c:489-492` (opcodes), `src/cpu/hatari-glue.c:364` et `384` (pile + 4), `366` et `389` (D0), `src/debug/natfeats.c:314-317` (`ID_SHIFT` = 20). Le cœur ne donne accès qu'à la RAM et à la ROM en lecture. Les écritures sont limitées à la RAM. Un appel utilisateur à `NF_SHUTDOWN`, `HOSTFS` ou `ETHERNET` renvoie −36. Cette erreur diffère du vecteur 8 d'ARAnyM. [D] Hatari `src/debug/natfeats.c:384-386` @ `36a8acf0` lève le vecteur 8 pour une fonction superviseur appelée en mode utilisateur (`NF_SHUTDOWN`, ligne 304) ; pour ARAnyM, [E] : aucun fichier:ligne relu, ses sources n'étant pas sous `extern/` ; à remplacer par la ligne de `src/natfeats.cpp` @ `657080fe` qui traite l'appel utilisateur. Aucune commande hôte n'est exposée.

**Adresses.** Les arguments se lisent sur la pile, en adresses logiques. En superviseur, les pointeurs du socle, du presse-papiers et d'Ethernet sont physiques : [D] ARAnyM `e71f71f0`, `src/include/natfeats.h:38` (`NATFEAT_PHYS_ADDR`) ; [C] Linux/m68k, `arch/m68k/emu/natfeat.c`, `nfcon.c` et `nfeth.c`, qui passent `virt_to_phys()`. Ceux de fVDI et de HostFS restent logiques ([D] même révision, `src/natfeat/hostfs.cpp:624-637`). En mode utilisateur, tout pointeur passe par la MMU, pour garder la protection entre processus : écart voulu avec ARAnyM. Avant `paging_init`, `virt_to_phys()` de Linux rend encore l'adresse logique ([C] `arch/m68k/include/asm/page_mm.h`) et `debug=nfcon` appelle déjà : NeoST essaie donc le nom en physique puis en logique, et la convention qui trouve un service vaut pour les appels suivants. Elle n'est pas sauvegardée dans un état : au chargement dans une machine neuve, elle redevient physique.

Le socle fournit `NF_NAME`, `NF_VERSION`, `NF_STDERR`, `NF_CYCLES`, `NF_SHUTDOWN`, `NF_EXIT`, `NF_DEBUGGER` et `NF_FASTFORWARD` ([D] mêmes huit noms dans Hatari `src/debug/natfeats.c:300-307` @ `36a8acf0`). En mode bureau, les deux derniers demandent la pause et la vitesse 400 %. Le headless journalise la demande de débogage et continue à pleine vitesse. Un invité peut arrêter sa session et fournir son code de sortie au lanceur.

Un état sauvegardé contient la surface fVDI et son curseur, ou les registres, la VRAM et les verrous des quatre plans VGA de la [Nova](NOVA.md) ; la surface fVDI et la Nova y entrent en v99, les verrous en v100, qui relit les états v99 ; l’historique des versions d’état est au commentaire de `kStateVersion` (`src/core/Machine.cpp`). Restaurer avec la même option vidéo. Un état ne donne aucune autorisation hôte. Les descripteurs HostFS, les connexions réseau et le presse-papiers ne sont pas restaurés. Redémarrer FreeMiNT pour remonter HostFS après un chargement.

[D] [ARAnyM, répartition des appels](https://github.com/aranym/aranym/blob/657080fe5c983e6e5e7d5054f08350bdd76a8da7/src/natfeats.cpp#L19-L69), Hatari `src/debug/natfeats.c:295-420` à `36a8acf0`. Contrats des pilotes [FreeMiNT](https://github.com/freemint/freemint/tree/154de4d/sys/xfs) et [fVDI](https://github.com/freemint/fvdi/tree/5745449/fvdi/drivers/aranym).

## Bancs des NatFeats (run_natfeats, neost-clipboard-test)

```sh
./build/neost-selftest
python3 tools/run_natfeats.py
python3 tools/run_natfeats.py --fvdi /tmp/fvdi-latest-020.zip --mint
```

Sur macOS, `cmake --build build --target neost-clipboard-test && ./build/neost-clipboard-test` vérifie les conversions avec un presse-papiers AppKit privé, sans modifier celui du bureau.

Le premier essai invité exécute le binaire AHCC de Hatari sous EmuTOS. Les deux options de banc ajoutent le pilote fVDI 020 du 57454496ec et le paquet local `build/os-media/freemint-1-19-816d5f70-tt_falcon_clones.zip`. Le banc génère un disque de test, vérifie les deux sens du presse-papiers avec `aranym.xfs`, le remplacement du texte par redirection puis par copie, la lecture et l’écriture de noms longs et les trois réponses de la passerelle locale. Le paramètre `--keep` accepte un nouveau répertoire pour conserver les journaux et images.
