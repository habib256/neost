# Hypothèses ST dans le code — ce que le TT et le Falcon remettent en cause

(c) 2026 VERHILLE Arnaud. **Où le code suppose encore un Atari ST, STE ou Mega STE**, maintenant que le TT et
le Falcon existent : les hypothèses gardées, et celles que le 68040 générique du Falcon a fait tomber. À ouvrir
avant de brancher un mode vidéo, une plage mémoire ou un processeur qui sort de la famille ST. Le relevé
d'origine (2026-11-10, `ee571b2` : masques 24 bits, plan mémoire, types de machine, 68000 hors du cœur, vidéo,
chiffrage) est un dossier clos : [relevé archivé](archive/HYPOTHESES_ST_2026-11-10.md).

## Hypothèses ST encore en place

Relues dans le code le 2027-01-01. Citées par symbole : les numéros de ligne bougent à chaque commit. Les autres
entrées du relevé archivé n'ont pas été relues une à une : les rouvrir dans le code avant de s'y fier.

| Où | Hypothèse | Suite |
|---|---|---|
| `core/Framing.hpp` (`stContentRegion`, `displayScale`, `pictureShapeApplies`, `lineStretch`), `gui/AppLoop.cpp`, `web/main_web.cpp` (`currentVideo`), `headless/Observe.hpp`, `libretro/neost_libretro.cpp` | les frontends lisent `Shifter&` et `shifter.pixels()` directement | item « Interface vidéo commune » du [TODO](../TODO.md) |
| `Shifter::Mode { Low, Medium, High }`, `Shifter::palette` (16 registres en $0RGB) | résolutions 0-2 et palette du ST | gardé : le Shifter reste la puce des modes ST, le VIDEL vit à côté (`core/Videl`) |
| `VideoCounter::kAddrMask = 0x3FFFFF` (`core/Shifter.hpp`) | compteur vidéo sur 22 bits | gardé pour la puce ST |
| `stmap::ADDR_MASK = 0x00FFFFFF` (`core/Bus.hpp`) | bus de 24 bits | reste le masque hors `Bus::wide32()` (TT, ou Falcon à RAM rapide `falconFastRam()` : 68040 ou carte DFB1) : `Bus::addressMask()` choisit |
| `Blitter.cpp` : `regWriteMask`, `& 0xFFFFFE` sur les adresses source et destination | blitter à adresses de 24 bits | gardé (le Falcon a un blitter 24 bits, le TT aucun). [D] Hatari `src/blitter.c:1324`, `:1399` (masque `0x00FFFFFE` en adressage 24 bits), `src/ioMemTabFalcon.c:372`, `:378` (registres du blitter au plan du Falcon) et `src/ioMemTabTT.c:157` (« The TT does not have a blitter ») @ 36a8acf0. Écart : Hatari passe ces deux adresses à 32 bits (`0xFFFFFFFE`, `blitter.c:1326`, `:1401`) pour un Falcon à TT-RAM ; NeoST garde 24 bits. [F] à trancher par une lecture de $FF8A24 après écriture de $FFFFFFFE sur un Falcon à carte de RAM rapide |
| `Bus::buildIoFault` : listes `ST_OK`/`STE_OK`, `ioFault_.assign(0x8000, 1)` | IO = 32 Ko à $FF8000, listes blanches des bus errors par famille | gardé pour ST et STE, à côté des branches TT et Falcon |
| `Bus::claimsFpu` | registres CIR du 68881 à $FFFA40 sur Mega ST et Mega STE seulement | gardé : sur TT et Falcon le cœur exécute lui-même la ligne F par l'interface coprocesseur |
| `kCpuHz = 8021248` (`core/Pacing.hpp`) | horloge de référence à 8 MHz | gardé comme référence |
| `--hash-ram` (`main_headless.cpp`, `hashRamLen`) | longueur bornée à $400000, la plus grande ST-RAM | court pour 14 Mo de ST-RAM ou de la TT-RAM (14 Mo : plus grande ST-RAM du Falcon, [D] Hatari `src/stMemory.c:413` @ 36a8acf0, champ « Falcon Memory » de $FF8006) |

## Le 68040 générique du Falcon

Depuis le 2026-12-05, le profil Falcon 040 (`--falcon-cpu 68040`, 68040 générique) ([guide](FALCON_BRINGUP.md#falcon-à-68040-générique))
remet en cause trois hypothèses « TT/Falcon = 68030 ». Ce qui a changé :

| Hypothèse | Où | Traitement |
|---|---|---|
| « 24 ou 32 bits selon `MachineType::Tt` » | `Bus::addressMask`, `normalizeAddress`, branches TT-RAM de `Bus.cpp`, raccourci de `busFaultN` | `Bus::wide32()` : TT, ou Falcon à 68040 (depuis, aussi la carte DFB1 : `falconFastRam()`). Les E/S propres au TT gardent leur test de profil |
| « 68030 = `getModel() == M68030` » | `Cpu68k.cpp` (faute externe, nom au halt, trace des fautes, `willInterrupt`, désassemblage logique, `translate`, état) | prédicats de modèle `cpu32()` (68030 ou 68040) et `is040()` ; `read32`/`write32`/`dsack` du 68040 par la logique de carte |
| « `machineHas68030` décrit le processeur » | 18 fichiers | gardé, relu comme prédicat de CARTE (famille TT/Falcon) ; commentaire dans `MachineType.hpp` |

Restent propres au 68030, sans vue 040 : `Cpu68k::regs030`, `atcLines` (débogueur, GUI et
`--inspect-at`), les vues de la PMMU. Le 68040 y apparaît comme « pas un 68030 ».
