# LLE ou HLE : à quel niveau NeoST émule chaque partie

(c) 2026 VERHILLE Arnaud. La fenêtre **Emulation levels** montre ce classement, partie par partie, pour la machine en
cours. Ses textes vivent dans `src/core/EmulationLevels.cpp` : modifier ce fichier et celui-ci ensemble.

## L'échelle

La question n'est pas « est-ce bien fait ? » mais « **à qui parle le logiciel de l'Atari ?** »

| Niveau | Nom affiché | Le logiciel parle à… | Exemple |
| --- | --- | --- | --- |
| **L0** | Chip logic | la logique interne de la puce, instruction par instruction ou top par top ; le vrai programme tourne dessus | 68000, DSP56001, Shifter des trames truquées, HD6301 avec sa ROM |
| **L1** | Chip registers and timing | ses registres, son protocole et ses durées ; l'intérieur n'est pas reproduit | MFP, GLUE, YM2149, WD1772, BLiTTER |
| **L2** | Real controller, host device | un vrai contrôleur, avec les vrais pilotes ; l'appareil au bout du câble est un fichier ou un service de l'hôte | disques ACSI, SCSI et IDE, NE2000, FX-80 |
| **H1** | Imitated program | NeoST, qui joue un programme : celui d'une puce, ou un morceau du système | clavier sans sa ROM, dossier monté en C: |
| **H2** | Host service | l'ordinateur hôte, sans équivalent matériel | synthé General MIDI, effets de moniteur, retour arrière |

Le [SCC Z85C30](IMPLEMENTED.md#mega-st--mega-ste--rtc-scu-cache-scc) relève de L1. Il cherche les motifs de
synchronisation bit par bit et calcule les CRC. Sur la voie A du TT, le [SDLC](TT_BRINGUP.md#trames-sdlc-sur-le-port-lan)
gère la FIFO de statut et cadence les caractères au débit nominal de la DPLL. La phase du signal reste à mesurer.
La [Nova ET4000](NOVA.md) relève de L1, avec un retour vertical approximatif. Les [NatFeats](WORKSTATION.md)
relèvent de H2, y compris le pilote fVDI virtuel, le presse-papiers, HostFS et Ethernet.

L0 à L2 forment le bas niveau (LLE), H1 et H2 le haut niveau (HLE). **Un H1 n'est pas une faute** : sans la ROM du clavier,
que NeoST ne peut pas fournir, l'imitation est la seule réponse possible. Le descendre d'un cran est un progrès quand un
logiciel voit la différence.

## Ce qui se bascule

| Choix | Bas niveau | Haut niveau | Ce que l'on gagne en bas | Ce que l'on perd |
| --- | --- | --- | --- | --- |
| Clavier | L0, `roms/ikbd.rom` (page web, libretro, Android : le fichier de l'utilisateur) | H1, par défaut | les programmes envoyés au 6301 tournent ; vraies latences | il faut la ROM ; environ 0,1 ms par trame |
| Lecteur de disquette | L1, par défaut | H1, « Fast FDC » | protections et chargeurs qui chronomètrent le disque | l'attente d'un vrai lecteur |

**Où se bascule le clavier.** Bureau : **Emulation levels** et `real_keyboard=` de `neost.cfg` (ROM dans `roms/`).
Headless : `--ikbd-rom FICHIER`. Page web (2026-12-19) : bloc **Keyboard processor** de « More settings » — liste
*simulated* / *real HD6301*, sélecteur **Keyboard ROM…**, ou dépôt sur l'écran d'un fichier de 4 096 octets. La page ne
livre jamais la ROM : l'utilisateur fournit la sienne, le cœur la reconnaît comme ailleurs (taille et CRC-32,
`Ikbd::isMcuRom`) ou la refuse, et le clavier simulé reste alors en place, avec le motif dans la page. Gardée dans
`localStorage` seulement si **Remember the ROM in this browser** est coché ; décocher l'efface. Une ROM gardée
illisible ou absente au retour : clavier simulé, et la page le dit. Changer de clavier vide l'anneau du retour arrière
(ses états portent l'autre réglage). `tools/stage_web_data.py` écarte de `wasm/data/` tout fichier qui est cette ROM,
même posé à la racine de `roms/` d'un build local. Banc `check_web_jspi.mjs --only ikbdrom` (refus d'un faux fichier de
4 Ko, ROM locale acceptée, pointeur GEM déplacé par la souris à travers le HD6301, ROM gardée puis oubliée).

Libretro (2026-12-19) : option **Keyboard processor** (*Simulated*, *Real (needs ikbd.rom)*), ROM du joueur dans
`system/neost/ikbd.rom` (ou `IKBD.ROM`), relue à chaque contenu et à chaque changement de l'option. Absente ou refusée :
message à l'écran, clavier simulé. L'option s'applique à chaud (le clavier redémarre). L'état du 6301 est déjà dans
l'état sauvegardé (`Ikbd::serializeMcu`, format v96) : aucun changement de `kStateVersion`. Un état pris avec l'autre
clavier, refusé par le cœur (« keyboard processor: same ROM setting required », que `Machine::lastStateError` dit
désormais), se reprend en passant la machine dans le mode de l'état ; le mode de l'état reste jusqu'au prochain
changement de l'option, si bien qu'un retour arrière qui traverse le changement le défait. Sans ROM, un état du vrai
processeur est refusé, avec un message, et la session reste intacte. Cas `ikbd_*` de `tools/run_libretro.py`, sautés
sans ROM locale (`roms/ikbd.rom` ou `LIBRETRO_BENCH_IKBD_ROM`). `package_libretro.sh` refuse un paquet qui contiendrait
la ROM.

Android (2026-12-19) : page ROM du menu, section **KEYBOARD** (*KEYBOARD PROCESSOR* simulé ou réel, *LOAD KEYBOARD
ROM...*). Le sélecteur de fichiers du système (`ACTION_OPEN_DOCUMENT`, sans permission) rend le fichier choisi, copié par
`NeoSTActivity` dans `files/data/ikbd.rom.new` ; la boucle le reconnaît (`Ikbd::isMcuRom`), le garde sous
`files/data/ikbd.rom` ou le refuse et l'efface. Mode gardé dans `keyboard.cfg`. Changer de clavier vide l'anneau du
retour arrière, comme un changement de ROM système. `stage_assets.sh` (liste blanche) et `build_apk.sh` empêchent la ROM
d'entrer dans l'APK. Joué sur l'émulateur Android (refus d'un faux fichier, ROM acceptée, souris et frappe à travers le
HD6301, mode repris au lancement) ; recette et limite d'un accord simultané dans
[packaging/android/README.md](../packaging/android/README.md#vrai-processeur-du-clavier).

## Classer une partie

1. Partir de ce que le logiciel peut observer, pas de la quantité de code.
2. L0 exige l'état interne de la puce **et** un programme ou une séquence qui tourne dessus. Un registre exact au cycle
   reste L1.
3. La note de chaque ligne dit une limite connue ou ce qui a vérifié la partie. Pas de mérite sans source : les preuves
   sont dans [HARDWARE_SOURCES.md](HARDWARE_SOURCES.md) et [REFERENCE_LADDER.md](REFERENCE_LADDER.md), les manques dans
   [TODO.md](../TODO.md).
4. Les entrées d'un même groupe se suivent, et les deux moitiés d'une bascule existent : `tests/levels_logic.cpp`.
