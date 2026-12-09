# `linux/` — Linux/m68k sur Falcon030, Falcon à 68040 et TT030

Linux est un banc d'essai sévère pour le Falcon et le TT : MMU (68030 et 68040), FPU,
VIDEL ou shifter TT, MFP, clavier IKBD, cartes mémoire, le tout sans passer par le TOS.
Ce dossier contient un Linux complet, démarrable en une commande. Le noyau, BusyBox et
ataboot sont sous licence GPL (voir « Licences et sources »).

```sh
python3 tools/run_linux.py falcon030        # ouvre le GUI : Linux démarre en ~1 minute
python3 tools/run_linux.py falcon040
python3 tools/run_linux.py tt
python3 tools/run_linux.py all --check      # headless, les trois machines (~90 s)
```

Le GUI tourne sur une configuration isolée : le `neost.cfg` de l'utilisateur n'est ni lu
ni écrit, et `linux/hd` est monté en C: protégé en écriture. ataboot est lancé par
`--auto C:\ATABOOT.TTP` (TOS 4.04 et 3.06 ne lancent pas le dossier `AUTO` d'un lecteur
GEMDOS émulé). On arrive sur un shell BusyBox, sur le framebuffer 640 × 400 monochrome
(`video=atafb:sthigh`), clavier ST actif.

`--check` copie `linux/hd` dans un dossier temporaire, ajoute `debug=par` à la ligne de
commande (les messages du noyau sortent sur le port parallèle, capturés par
`--printer`), puis exige « Run /init as init process » et le framebuffer, sans panique.

## Les machines

Toutes les mémoires sont celles de machines qui ont existé.

| Profil | Machine | ROM | Mémoire libre sous Linux |
|---|---|---|---|
| `falcon030` | Falcon030 de série, 14 Mio de ST-RAM (le maximum), 68882 dans son support | TOS 4.04, à défaut EmuTOS 512 Ko | ~5 Mio |
| `falcon040` | Falcon030 + 68040 à 32 MHz, 14 Mio + 64 Mio de FastRAM | EmuTOS 512 Ko | ~56 Mio |
| `tt` | TT030, 10 Mio de ST-RAM (le maximum) + carte TT-RAM Atari de 16 Mio | TOS 3.06, à défaut EmuTOS 512 Ko | ~8 Mio |

`falcon040` : NeoST modélise un 68040 générique, pas l'Afterburner040 lui-même
(`docs/FALCON_BRINGUP.md`). ataboot le prend pour un Afterburner040 et sonde 64 Mio de
FastRAM : c'est la taille retenue.

`tt` : ataboot alloue le noyau et la ramdisk (5,9 Mio) en ST-RAM, voir plus bas. Un TT à
4 Mio de ST-RAM échoue donc (« Unable to allocate memory »), même avec de la TT-RAM.

## Contenu de `hd/`

| Fichier | Provenance | SHA-256 |
|---|---|---|
| `VMLINUX` | Linux 7.3 + 2 correctifs d'Hatari + `src/kernel.config`, compilé par `src/build_kernel.sh` (m68k-elf-gcc 16.2), symboles retirés | `3ebafacec9e94d3edc172e3b62df82e4b60923aa091be6a96e38ad91944a5aff` |
| `INITRD.CPI` | `src/mkinitrd.py` : `/init` + BusyBox 1.38.0 statique | `6aaee5ae5a147f2a70213403beec1d021c0c70c793f9b62200d01938591b1c37` |
| `ATABOOT.TTP` | ataboot 3.3 (« 6.0snapshot ») du paquet Debian `atari-bootstrap` 3.3-6.1, octets 22-25 (`prgflags`) mis à 0 | `5b74e9f01bc4aa3938b69a4b9f95cca98f04ec0ffc9cf1c9aef201789ad867a3` |
| `BOOTARGS` | arguments d'ataboot et ligne de commande du noyau | — |

Paquets Debian Ports (m68k) d'origine :
`busybox-static_1.38.0-3_m68k.deb` (SHA-256 `4fb7f78e…ed9bc5`) et
`atari-bootstrap_3.3-6.1_m68k.deb` (SHA-256 `75b6de14…645f2c21`), sur
`http://ftp.ports.debian.org/debian-ports/pool-m68k/main/`.

## Ce que ce chantier a établi

- [C] linux-7.3 `block/bio-integrity.c:561-566` réserve au démarrage deux blocs de 2 Mio
  d'un tenant et panique s'il ne les obtient pas. Observé dans NeoST (pas sur le fer) : le
  noyau Debian générique `7.3.8+deb14-m68k` (7,3 Mio chargés) ne démarre pas dans 14 Mio,
  panique « bio: can't create integrity buf pool », puis,
  ce pool écarté par `initcall_blacklist=bio_integrity_initfn`, « System is deadlocked on
  memory ». Même échec sur un TT à 10 + 16 Mio. Le noyau allégé d'Hatari (4 Mio, sans
  `BLK_DEV_INTEGRITY`) laisse 5 Mio libres sur le Falcon.
- [C] ataboot 3.3 `linuxboot.c:356-365` refuse que son tampon de chargement soit en FastRAM
  sur un Afterburner040. Le binaire Debian porte `prgflags = 4` (Malloc depuis la TT-RAM) :
  sous EmuTOS, qui ajoute la FastRAM au pool, le tampon y était pris et la recopie finale
  lisait `$146C` au lieu de `$0100146C` ; le noyau sautait dans une page vide. Avec
  `prgflags = 0`, le tampon est en ST-RAM et le 68040 démarre. [F] Inconnu : où l'octet
  de poids fort se perd (allocateur d'ataboot ou retour d'EmuTOS). Tranché par : une trace
  du `Mxalloc` d'ataboot.
- `LD_DEAD_CODE_DATA_ELIMINATION` est désactivé dans `src/kernel.config` : il empêche le
  noyau de démarrer depuis la TT-RAM (note du guide d'Hatari `doc/m68k-linux.txt` §3.1).

## Licences et sources

- **Linux 7.3** — GPL-2.0. Source : `https://cdn.kernel.org/pub/linux/kernel/v7.x/linux-7.3.tar.xz`
  (SHA-256 `87363c24f10e06321eb362765521094e94471f6bff8bce2d6b3e40f39f004953`), plus
  `src/patches/` (Eero Tamminen, outils Linux d'Hatari) et `src/kernel.config`.
- **BusyBox 1.38.0** — GPL-2.0. Source : paquet source Debian `busybox` 1:1.38.0-3
  (`https://deb.debian.org/debian/pool/main/b/busybox/`).
- **ataboot 3.3** — GPL. Source complète dans `src/ataboot/` (orig, diff Debian et dsc).

## Reconstruire

```sh
# noyau : volume sensible à la casse sous macOS (hdiutil … -fs 'Case-sensitive APFS')
linux/src/build_kernel.sh /chemin/vers/linux-7.3          # écrit linux/hd/VMLINUX
# initramfs : BusyBox extrait du paquet busybox-static (m68k)
python3 linux/src/mkinitrd.py /chemin/vers/usr/bin/busybox   # écrit linux/hd/INITRD.CPI
python3 tools/run_linux.py all --check
```
