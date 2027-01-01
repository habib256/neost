# Sons du lecteur de disquette (DriveSound)

Échantillons WAV reproduisant les bruits **mécaniques** d'un lecteur de
disquette 3"½ d'Atari ST (ronron du moteur, « clac » des pas de tête, etc.).
Ces bruits ne sont pas émulés (Hatari n'en joue pas) : comme dans Steem SSE et MAME, ils sont
rejoués à partir d'échantillons, déclenchés par les événements du contrôleur WD1772 (cf. § Branchement).

## Provenance

Récupérés depuis **STeem SSE** (émulateur Atari ST *freeware*), dossier
`DriveSound/`. Les sons « Epson SMD-480L » ont été **échantillonnés par Stefan jL**
à partir d'un vrai lecteur (merci à lui). STeem est freeware ; ces échantillons
sont fournis tels quels — conserver le crédit ci-dessus en cas de redistribution.

- Site STeem SSE : https://sourceforge.net/projects/steemsse/

## Contenu

Trois dossiers. Deux sont proposés : `epson_smd480l` (Steem SSE, défaut) et `mame_35` (MAME).
`basic/` est versionné, mais aucun frontend ne le propose.

| Frontend | Réglage |
|----------|---------|
| Bureau | `drivesound_set=` (Configuration › Sound › Drive sounds) |
| libretro | option `neost_drive_sound_set` |
| Page web | menu « Drive: », gardé dans le navigateur ; la page ne sert de `mame_35` que les cinq fichiers qu'elle joue et la licence, téléchargés seulement quand ce jeu est choisi |

Les dossiers de Steem SSE ont 4 échantillons (mono) :

| Fichier            | Rôle                                              |
|--------------------|---------------------------------------------------|
| `drive_spin.wav`   | boucle moteur (joué en boucle tant que MOTOR_ON)  |
| `drive_startup.wav`| démarrage moteur / mise en route                  |
| `drive_seek.wav`   | déplacement de tête (SEEK / rafale de pas)        |
| `drive_click.wav`  | un pas de tête (STEP) / tic                        |

- `basic/` : sons synthétiques génériques (44.1 kHz, sauf seek en 11 kHz/8 bit) ; non proposé.
- `epson_smd480l/` : enregistrements d'un vrai Epson SMD-480L (44.1 kHz/16 bit),
  seek bien marqué.

## MAME, lecteur 3"½ (`mame_35/`)

Échantillons `samples/floppy/35_*.wav` du dépôt de MAME (https://github.com/mamedev/mame),
non modifiés, pris à la révision a3d8e865c1e0 (2026-12-18) ; `samples/LICENSE`, lu à cette
révision le 2026-12-19 : CC0 1.0 Universal (copié en `mame_35/LICENSE`). Mono, 44,1 kHz, 16 bits.

| Fichier | Rôle |
|---------|------|
| `35_spin_loaded.wav` | boucle moteur, disquette en place |
| `35_spin_start_loaded.wav` | démarrage du moteur |
| `35_spin_end.wav` | arrêt du moteur (absent du jeu de Steem SSE) |
| `35_step_1_1.wav` | un pas de tête |
| `35_seek_2ms.wav`, `_6ms`, `_12ms`, `_20ms` | déplacement de tête, selon la période des pas ; NeoST joue celui de 6 ms (le FDC ne transmet pas la période) |

## Branchement

Déclenchement par le FDC, mélange et réglages :
[IMPLEMENTED § Bureau : modèles, profils, CRT, son](../../docs/IMPLEMENTED.md#bureau--modèles-profils-crt-son), puce
« Bruits du lecteur sur le bureau ». Ce qui reste : [TODO](../../TODO.md), item « Bruits du lecteur au choix : restes ».
