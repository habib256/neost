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
[F] Débit nominal sans asservissement à un front (`src/io/Scc.cpp`, `Scc::serialPeriod`) : une capture de l'horloge au fil
sur le SCC d'un TT trancherait, item du TODO « SCC, restes ».
La [Nova ET4000](NOVA.md) relève de L1, avec un retour vertical approximatif. [F] Horloge fixe d'environ 60 Hz pour le
statut de retrace (`src/io/Nova.cpp`, port `$3DA`) : un relevé des quatre fronts VGA et du quartz par mode lèverait
l'approximation. Les [NatFeats](WORKSTATION.md)
relèvent de H2, y compris le pilote fVDI virtuel, le presse-papiers, HostFS et Ethernet.

L0 à L2 forment le bas niveau (LLE), H1 et H2 le haut niveau (HLE). **Un H1 n'est pas une faute** : sans la ROM du clavier,
que NeoST ne peut pas fournir, l'imitation est la seule réponse possible. Le descendre d'un cran est un progrès quand un
logiciel voit la différence.

## Ce qui se bascule

| Choix | Bas niveau | Haut niveau | Ce que l'on gagne en bas | Ce que l'on perd |
| --- | --- | --- | --- | --- |
| Clavier | L0, `roms/ikbd.rom` (page web, libretro, Android : le fichier de l'utilisateur) | H1, par défaut | les programmes envoyés au 6301 tournent ; vraies latences | il faut la ROM ; environ 0,1 ms par trame |
| Lecteur de disquette | L1, par défaut | H1, « Fast FDC » | protections et chargeurs qui chronomètrent le disque | l'attente d'un vrai lecteur |

**Où se bascule le clavier.** Nulle part la ROM n'est livrée : elle vient de l'utilisateur, et le cœur la reconnaît
partout de la même façon (4 096 octets et CRC-32, `Ikbd::isMcuRom`) ou la refuse, le clavier simulé restant alors en place.

| Frontend | Bascule | ROM | Banc | Détail |
| --- | --- | --- | --- | --- |
| Bureau | fenêtre **Emulation levels**, `real_keyboard=` de `neost.cfg` | `roms/ikbd.rom` | | |
| Headless | `--ikbd-rom FICHIER` | le fichier nommé | `tools/run_ikbd_menus.py` | |
| Page web | bloc **Keyboard processor** de « More settings » | sélecteur **Keyboard ROM…** ou dépôt sur l'écran | `check_web_jspi.mjs --only ikbdrom` | [ci-dessous](#page-web--la-rom-vient-de-lutilisateur) |
| Libretro | option **Keyboard processor** (`neost_ikbd`) | `system/neost/ikbd.rom` (ou `IKBD.ROM`) | cas `ikbd_*` de `tools/run_libretro.py` | [Entrées et clavier virtuel](LIBRETRO.md#entrées-et-clavier-virtuel) |
| Android | page ROM du menu, section **KEYBOARD** | *LOAD KEYBOARD ROM...*, gardée sous `files/data/ikbd.rom` | recette jouée sur l'émulateur Android | [Vrai processeur du clavier](../packaging/android/README.md#vrai-processeur-du-clavier) |

L'état du 6301 fait partie de l'état sauvegardé depuis le format v96 (`Ikbd::serializeMcu`) : brancher la bascule dans
un frontend ne change pas `kStateVersion`. Le cœur refuse un état pris avec l'autre clavier (« keyboard processor: same
ROM setting required », rendu par `Machine::lastStateError`).

### Page web : la ROM vient de l'utilisateur

Page web (2026-12-19) : bloc **Keyboard processor** de « More settings » — liste
*simulated* / *real HD6301*, sélecteur **Keyboard ROM…**, ou dépôt sur l'écran d'un fichier de 4 096 octets. La page ne
livre jamais la ROM : l'utilisateur fournit la sienne, le cœur la reconnaît comme ailleurs (taille et CRC-32,
`Ikbd::isMcuRom`) ou la refuse, et le clavier simulé reste alors en place, avec le motif dans la page. Gardée dans
`localStorage` seulement si **Remember the ROM in this browser** est coché ; décocher l'efface. Une ROM gardée
illisible ou absente au retour : clavier simulé, et la page le dit. Changer de clavier vide l'anneau du retour arrière
(ses états portent l'autre réglage). `tools/stage_web_data.py` écarte de `wasm/data/` tout fichier qui est cette ROM,
même posé à la racine de `roms/` d'un build local. Banc `check_web_jspi.mjs --only ikbdrom` (refus d'un faux fichier de
4 Ko, ROM locale acceptée, pointeur GEM déplacé par la souris à travers le HD6301, ROM gardée puis oubliée).

## Classer une partie

1. Partir de ce que le logiciel peut observer, pas de la quantité de code.
2. L0 exige l'état interne de la puce **et** un programme ou une séquence qui tourne dessus. Un registre exact au cycle
   reste L1.
3. La note de chaque ligne dit une limite connue ou ce qui a vérifié la partie. Pas de mérite sans source : les preuves
   sont dans [HARDWARE_SOURCES.md](HARDWARE_SOURCES.md) et [REFERENCE_LADDER.md](REFERENCE_LADDER.md), les manques dans
   [TODO.md](../TODO.md).
4. Les entrées d'un même groupe se suivent, et les deux moitiés d'une bascule existent : `tests/levels_logic.cpp`.
