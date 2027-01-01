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

python3 tools/run_linux.py falcon040 --net  # GUI + réseau : SSH sur 127.0.0.1:2222
python3 tools/run_linux.py tt --net --serve # headless, tourne jusqu'à Ctrl-C
python3 tools/run_linux.py ssh 'cat /proc/cpuinfo'   # commande dans l'Atari
python3 tools/run_linux.py all --net --check         # SSH vérifié sur les trois (~2 min)
```

Le GUI tourne sur une configuration isolée : le `neost.cfg` de l'utilisateur n'est ni lu
ni écrit, et `linux/hd` est monté en C: protégé en écriture. ataboot est lancé par
`--auto C:\ATABOOT.TTP` (TOS 4.04 et 3.06 ne lancent pas le dossier `AUTO` d'un lecteur
GEMDOS émulé). On arrive sur un shell BusyBox, sur le framebuffer 640 × 400 monochrome
(`video=atafb:sthigh`), clavier ST actif.

`--check` copie `linux/hd` dans un dossier temporaire, ajoute `debug=par` à la ligne de
commande (les messages du noyau sortent sur le port parallèle, capturés par
`--printer`), puis exige « Run /init as init process » et le framebuffer, sans panique.

## Réseau et SSH (`--net`)

Sur l'Atari, Linux se pilote de l'intérieur : `run_linux.py ssh 'COMMANDE'` exécute une
commande en root et rend sa sortie, ce qui permet d'écrire des bancs qui sollicitent la MMU
et les puces depuis Linux.

- **Disque.** Linux ne voit pas le lecteur GEMDOS, et Dropbear ne tient pas dans
  l'initramfs du Falcon030 (voir la puce « SSH » ci-dessous). `--net` copie donc
  `linux/hd` sur une image FAT16 temporaire de 32 Mio, montée en IDE sur le Falcon et en
  SCSI (cible 0) sur le TT. EmuTOS 512 Ko monte la partition sans pilote et lance
  `C:\AUTO\ATABOOT.PRG` ; TOS 4.04 et 3.06 n'ont pas ce pilote en ROM ([E] aucun
  désassemblage cité ; seul indice, pour TOS 4.04 : `_drvbits = 3` sur une image MBR sans
  pilote, constat écrit dans [FALCON_BRINGUP § Disque IDE](../docs/FALCON_BRINGUP.md#disque-ide)
  et qu'aucun cas de `tools/run_falcon_ide.py` ne rejoue ; rien pour TOS 3.06 ; tranché par
  le désassemblage de l'amorçage disque des deux ROM).
- **Réseau.** Le noyau voit l'Ethernet NatFeat (`CONFIG_NFETH`, `--nf-ethernet`), servi par
  l'interruption 5, port cartouche libre. L'EtherNEC (`CONFIG_ATARI_ETHERNEC`, NE2000
  interrogée par le timer) reste dans le noyau, pour `--ethernec --nat` ; les débits sont
  comparables (essai du 2026-12-27 sur `falcon040`, chiffres au
  [CHANGELOG](../CHANGELOG.md), « Linux/m68k : Ethernet NatFeat »).
  `/init` donne à `eth0` l'adresse fixe 10.0.2.15 du NAT de NeoST (passerelle
  10.0.2.2, voir [NAT intégré](../docs/EXTENSIONS.md#nat-intégré---nat-gui-network)) et
  envoie un ping à la passerelle. Ce ping est nécessaire : le NAT n'accepte
  aucune connexion entrante avant d'avoir vu une trame de l'invité
  (`extern/nat/BuiltinNatBackend.cpp:683`).
- **SSH.** Dropbear et ses bibliothèques glibc sont dans `hd/SSH`. `/init` monte `/dev/sda1`
  en lecture seule et lance Dropbear depuis la partition : le noyau lit les exécutables
  depuis le disque. Les copier dans l'initramfs (5,5 Mio avec BusyBox) épuise les 14 Mio
  du Falcon030 (`-ENOSPC` au dépaquetage).
- **Sécurité.** Le compte root n'a pas de mot de passe (`dropbear -B`). Le port 22 n'est
  publié que sur 127.0.0.1 de l'hôte (`--nat-forwards tcp:127.0.0.1:2222:22`).
- **Délais.** La clé ed25519 est générée au démarrage. Une connexion prend environ 30 s
  sur le Falcon030.

## Les machines

Les mémoires des profils `falcon030` et `tt` sont celles de machines qui ont existé ; celle de
`falcon040` est expliquée sous le tableau.
[B] Atari Falcon030 Service Guide C303062-001 (1992, SHA-256 05c2d222…), § 1.0 : « shipped with
1, 4, or 14 Mbytes of RAM » ; § 2.1.4 : « only 14 Mbytes of RAM may be accessed ».
[B] Atari TT030 Field Service Manual rév. B (SHA-256 242d8889…), § 2.2.4, p. 6-7 (p. PDF 7-8) :
2 Mio sur la carte mère, carte de ST-RAM de 2 ou 8 Mio, carte de TT-RAM de 4 ou 16 Mio.

| Profil | Machine | ROM | Mémoire libre sous Linux |
|---|---|---|---|
| `falcon030` | Falcon030 de série, 14 Mio de ST-RAM (le maximum), 68882 dans son support | TOS 4.04, à défaut EmuTOS 512 Ko | ~5 Mio |
| `falcon040` | Falcon030 + 68040 à 32 MHz, 14 Mio + 64 Mio de FastRAM | EmuTOS 512 Ko | ~56 Mio |
| `tt` | TT030, 10 Mio de ST-RAM (le maximum) + carte TT-RAM Atari de 16 Mio | TOS 3.06, à défaut EmuTOS 512 Ko | ~8 Mio |

`falcon040` : NeoST modélise un 68040 générique, pas l'Afterburner040 lui-même
(`docs/FALCON_BRINGUP.md`). ataboot le prend pour un Afterburner040 et sonde 64 Mio de
FastRAM : c'est la taille retenue.

`tt` : ataboot alloue le noyau et la ramdisk (5,9 Mio) en ST-RAM, voir
[ataboot en ST-RAM](#ataboot-en-st-ram-prgflags-à-0). Un TT à
4 Mio de ST-RAM échoue donc (« Unable to allocate memory »), même avec de la TT-RAM.

## Contenu de `hd/`

| Fichier | Provenance | SHA-256 |
|---|---|---|
| `VMLINUX` | Linux 7.3 + 2 correctifs d'Hatari + `src/kernel.config` (Ethernet NatFeat et EtherNEC compris), compilé par `src/build_kernel.sh` (m68k-elf-gcc 16.2), symboles retirés | `be4b7f07b8b86a7a065faec051178faff3c6bea7d2604ec50c56091c74f6631e` |
| `INITRD.CPI` | `src/mkinitrd.py` : `/init` + BusyBox 1.38.0 statique | `7289a7200631cd631e9ab7ad0068c16ee7aaa8497dff045609068bcec506bb9b` |
| `ATABOOT.TTP` | ataboot 3.3 (« 6.0snapshot ») du paquet Debian `atari-bootstrap` 3.3-6.1, corrigé par `src/ataboot/patch_ataboot.py` : `prgflags` à 0, `cpusha bc` avant de couper les caches | `da6b0b5f44bab521ef355d8bb90d2ac29ec60aceaedeba90fca74430e8f8b8c2` |
| `SSH/` | Dropbear 2026.94 (`dropbear`, `dropbearkey`) et les bibliothèques qu'il charge (`ld.so.1`, `libc.so.6`, `libcrypt.so.1`, `libtomcrypt.so.1`, `libtommath.so.1`, `libgmp.so.10`, `libz.so.1`), extraits tels quels des paquets ci-dessous | `shasum -a 256 linux/hd/SSH/*` |
| `BOOTARGS` | arguments d'ataboot et ligne de commande du noyau | — |

Paquets Debian Ports (m68k) d'origine, sur `http://ftp.ports.debian.org/debian-ports/pool-m68k/main/` :

| Paquet | SHA-256 |
|---|---|
| `busybox-static_1.38.0-3` | `4fb7f78eb996019f2a484ec6b4ec5b5ccf2103961c18d678eb1091ff85ed9bc5` |
| `atari-bootstrap_3.3-6.1` | `75b6de14157eb1293b8dcf8bb496fb0e0a5e7d941ed216a411e8aa30645f2c21` |
| `dropbear-bin_2026.94-1` | `e3b81526456f7cd9d1a15a1b1741457e3b10f4519c8d776af1aee64a2e161ec1` |
| `libc6_2.43-8` | `6488bb3c548398e740af88a2d5f94886bfdb6ee4ff8d7180726ab047c78bceee` |
| `libcrypt1_4.5.2+20251210-1` | `2520e6724fef1a4e03562f310d29e4c12e147e05d93f1ef10b78dac76fd0c8d1` |
| `libtomcrypt1_1.18.2+dfsg-8` | `3561865faba518b1b099e2d50221a8e1e464ad6607660c7c0f3c086611c86c85` |
| `libtommath1_1.3.0-1+b2` | `56b8d350660db985c772d524ed4fbff502306afa7fba74476001f059049249c4` |
| `libgmp10_6.3.0+dfsg-5+b2` | `286db8a205f44e42c163b9859e8fb15c150135251a33629ada6b8305652a6f6a` |
| `zlib1g_1.3.dfsg+really1.3.2-4` | `570b7aa624700708489651684f4b677ac47f557d54cac2343554ddf8d8190b6a` |

## Constats : mémoire du noyau, ataboot (prgflags, cpusha), défauts du 68040

### Noyau Debian trop gros pour 14 Mio

[C] linux-7.3 `block/bio-integrity.c:561-566` réserve au démarrage deux blocs de 2 Mio
d'un tenant et panique s'il ne les obtient pas. Observé dans NeoST (pas sur le fer) : le
noyau Debian générique `7.3.8+deb14-m68k` (7,3 Mio chargés) ne démarre pas dans 14 Mio,
panique « bio: can't create integrity buf pool », puis,
ce pool écarté par `initcall_blacklist=bio_integrity_initfn`, « System is deadlocked on
memory ». Même échec sur un TT à 10 + 16 Mio. Le noyau allégé d'Hatari (4 Mio, sans
`BLK_DEV_INTEGRITY`) laisse 5 Mio libres sur le Falcon.

### ataboot en ST-RAM (`prgflags` à 0)

[C] ataboot 3.3 `linuxboot.c:356-365` refuse que son tampon de chargement soit en FastRAM
sur un Afterburner040. Le binaire Debian porte `prgflags = 4` (Malloc depuis la TT-RAM) :
sous EmuTOS, qui ajoute la FastRAM au pool, le tampon y était pris et la recopie finale
lisait `$146C` au lieu de `$0100146C` ; le noyau sautait dans une page vide. Avec
`prgflags = 0`, le tampon est en ST-RAM et le 68040 démarre. [F] Inconnu : où l'octet
de poids fort se perd (allocateur d'ataboot ou retour d'EmuTOS). Tranché par : une trace
du `Mxalloc` d'ataboot.

### ataboot et `cpusha bc` avant de couper les caches

[C] ataboot ne vidait pas le cache de données avant de le couper
(`inline-funcs.h:47-55` du paquet). [B] M68040 UM § 4.1, p. 4-5 : seul CPUSH recopie
les lignes modifiées. Sur un vrai 68040 ou 68060 en copy-back, une partie du noyau
recopié peut rester dans le cache : [A] constaté sur un Falcon CT60 par Miro Kropáček
(liste debian-68k, juillet 2026), correctif amont mikrosk/m68kboot `c6408a2e`.
`src/ataboot/patch_ataboot.py` pose le même `cpusha bc` dans le binaire, à taille égale,
sans déplacer les opérandes relogés par TOS (TEXT+17d8, TEXT+24ea). Une trace confirme le
résultat : le 68040 exécute `cpusha bc` et le 68030 le saute. NeoST ne modélise pas les
caches du 040 et ne montre donc pas la panne d'origine ; le test de régression prévu pour
un futur modèle copy-back est au [TODO](../TODO.md) § 10.

### Défauts du 68040 de Moira révélés par Linux

Linux sert de banc MMU : il a révélé deux défauts du 68040 de Moira, corrigés le 2026-12-09
(une écriture fautive relancée, [B] M68040 UM § 8.4.6, [D] Hatari `gencpu.c:2531-2540` ; un
accès non aligné à cheval sur deux pages, partagé par le 68030, [B] M68040 UM § 7.3, p. 7-6 :
un opérande peut commencer à n'importe quel octet). Correctifs :
[`extern/moira/NEOST_VENDOR.md`](../extern/moira/NEOST_VENDOR.md), « Mise à jour amont du
2026-12-09 » ; récit de la panne de `ld.so` :
[journal de la 0.7](../docs/archive/CHANGELOG_0.7.md), au 2026-12-09.
Méthode : la même exécution de `ld.so`, tracée sur le 030 puis sur le 040 avec
`norandmaps`, comparée ligne à ligne jusqu'à la première divergence.

### `LD_DEAD_CODE_DATA_ELIMINATION` désactivé

`LD_DEAD_CODE_DATA_ELIMINATION` est désactivé dans `src/kernel.config` : il empêche le
noyau de démarrer depuis la TT-RAM (note du guide d'Hatari `doc/m68k-linux.txt` §3.1).

## Licences et sources

- **Linux 7.3** — GPL-2.0. Source : `https://cdn.kernel.org/pub/linux/kernel/v7.x/linux-7.3.tar.xz`
  (SHA-256 `87363c24f10e06321eb362765521094e94471f6bff8bce2d6b3e40f39f004953`), plus
  `src/patches/` (Eero Tamminen, outils Linux d'Hatari) et `src/kernel.config`.
- **BusyBox 1.38.0** — GPL-2.0. Source : paquet source Debian `busybox` 1:1.38.0-3
  (`https://deb.debian.org/debian/pool/main/b/busybox/`).
- **ataboot 3.3** — GPL. Source complète dans `src/ataboot/` (orig, diff Debian et dsc) ;
  correctif binaire `src/ataboot/patch_ataboot.py`.
- **`hd/SSH`**, binaires Debian non modifiés. Les sources viennent des paquets source Debian
  de mêmes versions (`https://deb.debian.org/debian/pool/main/` ou
  `https://snapshot.debian.org/`) :
  - Dropbear : MIT ;
  - glibc 2.43 : LGPL-2.1+ ;
  - libxcrypt : LGPL-2.1+ ;
  - libtomcrypt et libtommath : domaine public (Unlicense) ;
  - GMP 6.3 : LGPL-3+ ou GPL-2+ ;
  - zlib : licence zlib.

## Reconstruire

```sh
# noyau : volume sensible à la casse sous macOS (hdiutil … -fs 'Case-sensitive APFS')
linux/src/build_kernel.sh /chemin/vers/linux-7.3          # écrit linux/hd/VMLINUX
# initramfs : BusyBox extrait du paquet busybox-static (m68k)
python3 linux/src/mkinitrd.py /chemin/vers/usr/bin/busybox   # écrit linux/hd/INITRD.CPI
# ataboot : ataboot.ttp.gz du paquet atari-bootstrap, décompressé
python3 linux/src/ataboot/patch_ataboot.py /chemin/vers/ataboot.ttp   # écrit linux/hd/ATABOOT.TTP
# hd/SSH : fichiers copiés des paquets (usr/sbin/dropbear, usr/bin/dropbearkey,
# usr/lib/m68k-linux-gnu/…, liens symboliques résolus)
python3 tools/run_linux.py all --check
python3 tools/run_linux.py all --net --check
```
