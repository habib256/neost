# r9 — Accélérateurs 68040 et 68060 du Falcon030 : étude de faisabilité

> Archivée le 2026-12-09 depuis les notes d'agents hors dépôt (`ttf-notes/`, supprimées). Les
> chemins `/private/tmp/…` cités ci-dessous désignaient des brouillons de session qui
> n'existent plus : les PDF se retrouvent par leur titre et leur SHA-256 (§ 3).

> Complément du 27 décembre 2026. Les [sources CT60 et CT63](../CT60_SOURCES.md)
> comprennent désormais les trois feuilles CT60 haute résolution, les treize
> chronogrammes, les fiches de flash et les tests Motorola. Les mentions de
> documents manquants ci-dessous décrivent la situation à la date de l’étude.

Étude en lecture seule, 2026-12-05. Dépôt NeoST `main` @ `d8c74e9e` (0.7.1 préparée).
Cœur : Moira vendorisé, épingle amont `5011f37ff0208e9d067494648c702f2d50cda5f1`
(`extern/moira/NEOST_VENDOR.md:15-20`). Hatari local `extern/hatari` @ `36a8acf02bb3`
(`v2.6.1-670-g36a8acf0`, 2026-11-24). MAME local : seulement `src/devices/cpu/m68000/m68kfpu.cpp`
@ `ce391499d37d` (le reste lu par `gh api`, cf. § 4).

Convention : grades [A]–[F] de CLAUDE.md. « (déduction) » = raisonnement de l'auteur de la
note, pas une source. Sections 1-3 et 4.2 : recherche web (deux agents, notes brutes dans
`/private/tmp/claude-501/s/753992986000/scratchpad/accel/cards-notes.md` et `…/sw-notes.md`),
faits clés recoupés sur les PDF (R1, M68040UM, M68060UM) ; 4.1, 5 et 6 : code local.

## 1. Inventaire des cartes

Références abrégées (fichiers dans `/private/tmp/claude-501/s/753992986000/scratchpad/accel/cards/`) :

- **R1** [B] R. Czuba, « CT60 Hardware Guide » Rév. 5.2 (oct. 2000-fév. 2004),
  https://web.archive.org/web/20040317021210/http://www.czuba-tech.com:80/ct60/chg.pdf,
  `czuba/chg.pdf`, 167 075 o, SHA-256 `fbc6dfacc217278ea6e74874e699a9498542f55eb2cee296734f048d1d9f970e`
  (plan mémoire et fenêtre d'émulation relus par moi). Rév. 6.3 (mai 2009) :
  https://web.archive.org/web/20100524161748/http://www.powerphenix.com:80/ct60/chg.pdf, SHA-256 `df434d6b…`.
- **R2** [B] « CT60 + CTPCI Hardware Guide » Rév. 8.0 (janv. 2012),
  https://web.archive.org/web/20121111103258/http://www.powerphenix.com/ctpci/CTHG.pdf,
  `powerphenix/CTHG.pdf`, 1 725 408 o, SHA-256 `1e935c0b3f3e3e3f35d25225037418dd98dee67a1351a08096470fe6e0f68d29`.
- **R3** [B] « CTPci Hardware Guide » Rév. 1.8a (avr. 2010),
  https://web.archive.org/web/20160714124932/http://www.powerphenix.com/ctpci/CTPHG.pdf, SHA-256 `06de8a7f281c1c984bf8020ec1a0b254fffe410d374c4863f340f206c01bea83`.
- **R4** [B/C] Manuel CT60 v1.03c (D. Méquignon, sections Czuba), `doc/english/ct60.u` de
  https://github.com/mikrosk/ct60tos @ `8e23f74e74af9e2f4b4bf83533d247dcdaf10187`, SHA-256 `a8bcb877…`.
- **R5** [C] Sources CT60 TOS, même dépôt et commit (`flash.tos/ct60.ld`, `patchs.txt`,
  `src/ct60tos/cookies.S`, `sdram.S`, `include/ct60.h`, `src/gentos.c`).
- **R6** [B] Schéma CT63 (Eagle « CT60_3 », 3 f., Rév. 1, 03/03/2005),
  https://web.archive.org/web/20060904020302/http://www.czuba-tech.com:80/ct60/CT63_schematics.pdf,
  `czuba/CT63_schematics.pdf`, 940 274 o, SHA-256 `bc7431d8f66c899daa2615e9288fc39f321d7d37ca345088a1f07d6f5d2731ad`.
- **R7a** [A] capture d'analyseur logique publiée par le concepteur, `Arbit_Start.gif`,
  https://web.archive.org/web/20040317000135/http://www.czuba-tech.com:80/CT60/Chronograms/Arbit_Start.gif,
  SHA-256 `a080268e77a82df450b51bdf7dbc76ccb8552e7702233b7c6a2ffd59d1fd19eb` ;
  **R7b** [B] `ABE-F30access.jpg` (dessin de conception), SHA-256 `5ed45b037fb8ef022a096808665e71751e290b8c5cee8f7a93bc36b7a4dce445`.
- **R9** [E] FAQ AB040 du vendeur OverScan Berlin (04.12.95), https://mikrosk.github.io/doitarchive/doitf030/0b0401.htm ;
  **R10** [E] ST-Computer 02/1996, https://www.stcarchiv.de/stc1996/02/afterburner-040 ;
  **R11** [E] Atari Phile n° 3, https://www.stcarchiv.de/ap/03/afterburner-040 ;
  **R12** [E] FAQ Linux/m68k, http://www.linux-m68k.org/faq/afterburner.html ;
  **R13** [E] D. Little, M68040TK.TXT (1997), https://discmaster.textfiles.com/view/28446/STraTOS%201%20-%201997%20April%20&%20May.iso/CD01/INTERNET/SITES/RAND/TK408.ZIP/M68040TK.TXT.
- **R14** [C] Linux m68k @ `dd22510518598ad0b0341168075b77b647954ff0` : `arch/m68k/kernel/head.S` (~l. 766), `arch/m68k/atari/config.c:494,545`.

### 1.1 Cartes retenues

| | **CT60** (« Centurbo 060 ») | **CT63** | **CT60e** | **AB040** (Afterburner040) |
|---|---|---|---|---|
| Concepteur, année | R. Czuba, Czuba-Tech, Laigneville [B R6 cartouche] ; développement 2000-2002, envois juin 2003 [E] ; 153 précommandes oct. 2001 [E st-computer.org] | Révision Czuba ~2005, module d'horloge CTCM intégré [E] ; schéma R6 [B] | Reprise tierce (« sold to Willy/Martin ») ; « not available yet as of December 2015 » [E atari-wiki oldid=1000000180] | OverScan Berlin [E R9, R10] ; vendue aussi par GE-Soft, Titan Designs… [E R11]. Aucun lien trouvé avec Czuba ni Wizztronics. Livrable dès le 25.11.95 [E R9] |
| CPU, fréquence | 68060 (complet/LC/EC) sur support ; 66 MHz (masque 1F43G) ou 100 MHz (1E41J) [B R4] ; bus de la carte à l'horloge du 060 (« Full Bus mode ») [B R1] | 060 80-100 MHz (90 ou 95 « garantis » selon la page) [E] | comme CT60 [E] | 68040 ou 68LC040 ; PCLK/BCLK 64/32 MHz (72/36, 80/40 avec accélérateur de bus) [E R9] ; « 32 MHz » [E R10] |
| RAM rapide | 1 DIMM SDRAM PC100/133, 64-512 Mio, `$01000000-$20FFFFFF`, « SDRAM (TT-RAM) CACHE - BURST » [B R1, relu] ; rafales 5-1-1-1 lecture / 3-1-1-1 écriture page ouverte [B R1] ; taille par SPD (I2C) [B R1] | idem [B R2, R6] | idem (supposé) | 2 SIMM PS/2 ; 32, 64 ou 128 Mio selon la source [E R9-R11] ; « au-delà de 16 Mio », « mapped by the MMU » [E R12] ; **adresse physique non trouvée** |
| Vue TOS | `ramtop` = `$01000000` + taille, `ramvalid` = `$1357BD13`, `Maddalt`, cookies `_FRB` et `XFRB` [C R5 `sdram.S:598-600,4697-4745`] | idem | idem | pilote AUTO `AB40_RAM.PRG` [E R9] ; ToolKit : « contiguous at $01000000 » [E R13] |
| ROM/flash | 1 Mio (29F800 16 bits [B R6]) ; en 060 : `$00E00000-$00EFFFFF` « CACHE - NO BURST » à la place de la ROM [B R1, relu] ; en 030 : CPU SPACE #3 en `$E00000` [B R1] ; aussi `$FFE00000` [B R2] ; écriture par ALTERNATE SPACE #3 [B R1] | idem | idem | **aucune** : TOS 4.04 de la carte mère [E R10] |
| Contenu flash | Moitié 1 (`$E00000`) : TOS 4.04 Atari + patchs ; moitié 2 (`$E80000`) : suite des patchs, tests Atari « sparrow » 128 Kio, paramètres 64 Kio [C R5 `ct60.ld`, `gentos.c`] | idem | idem | — |
| Carte mère | ST-RAM 14 Mio, VIDEL, DSP, MFP, SCC, IDE, cartouche en `$00xxxxxx` et en image `$FF000000-$FFFFFFFF` « FALCON 24-Bit SHADOW, NO CACHE » [B R1, relu] ; 030 laissé soudé, interrupteur 030/060, 68882 seulement en mode 030 [B R4] | idem | idem | 030 neutralisé (U55 br. 17 à la masse, br. 16 levée), 8 fils sur U62/U63/U67/U68, ClockPatch requis [E R9] ; blitter sans accès à la FastRAM [E R10, R13] |
| Bus | Connecteur d'extension, sans soudure [B R4] ; prise du bus au reset (RESET, BR, BG30, BGK, CME, BG0) [A R7a] ; chaque TS du 060 devient un AS cadencé par l'horloge Falcon, terminé par TA (lecture de la capture, déduction) ; long vers zone 16 bits = 2 cycles AS avec verrous LE0/1, LE2/3 [B R7b] ; accès Falcon à 16 MHz (25 après soudure) [B R4] | idem | idem | port d'extension recopié, slot « 32 bits » [E R9] |
| Fenêtre d'émulation | Une carte du slot 060 peut terminer (TA/TEA) un accès aux adresses Falcon jusqu'à la fin du 6ᵉ cycle CLK ; au 7ᵉ, l'accès Falcon part et ne s'arrête plus [B R1 § « Hardware emulation », relu] | idem | idem | — |
| Registres propres | SDR-60 : I2C EECL/EEDA `$F0000000-$F0C00000`, thermique `$F1000000-$F1C00000`, SDCNF (écriture longue `$F2xx0000`), IVR lecture `$F3000000` (R1) → IDESWA `$F3000000/$F3800000` (R2) ; ABE-60 : FWEN `$F9000000/$F9800000`, SLP (coupure ATX) écriture `$FA800000` [B R1, R2] ; zone `$F0000000-$FBFFFFFF` « CT60 I/O » [B R1] | idem, sans thermique selon R2 et [E] — R6 dessine pourtant un TLV831CD : **contradiction** | non documenté | non trouvés |
| Interruptions | I6 du slot au niveau 6 ; INT1/INT3 du bus Falcon non supportées [B R1] | idem | ? | ? |
| Logique | 2 CPLD Xilinx XC95144XL (ABE-60, SDR-60), JTAG [B R6, R4] ; versions ABE 5M/SDR 5E → 7A → 7C/7B (2010) ; 7A supprime le besoin de la puce TOS en 060 [B CTPCI.hyp n. 69] ; **sources ABEL/VHDL jamais publiées** | idem | ? | ? |
| Options | CTPCI : PLX 9054, 4 slots PCI 3,3 V 33 MHz + IDE ; PCI MEM `$40000000`, I/O `$C0000000`/`$80000000`, CPLD `$E0000000` (INT PEND, ENABLE `$E0000001`, VECTOR `$E0000003`, MISC `$E0000023`), PLX `$E8000000` ; absence = bus error sur `$E0000020` ; IRQ niveau 6, vecteurs `$xA-$xD` [B R2, R3]. SuperVidel, EtherNAT : non détaillés | idem | ? | — |
| Notoriété | référence du Falcon accéléré [E] ; total produit inconnu | 320 € avec 060 rév. 6 [E] | ? | 1 098 DM sans CPU, 1 298 DM avec LC040 [E R9] ; derniers ex. début 1998 [E] |

### 1.2 Cartes écartées

- **Hades** (Medusa Computer Systems) : ordinateur autonome 040/060 + PCI [E atari-wiki ; « Hades 040 or 060 » dans Linux `bootinfo-atari.h`].
- **Milan** : carte mère autonome 68040 + PCI/ISA [E atari-wiki]. **Medusa T40** : ordinateur 68040, TOS 3.06 modifié [E].
- **CENTurbo II / CT2** (Czuba, Centek) : 68030 surcadencé + FastRAM, 242 ex. 1998-2000 [E https://mikrosk.github.io/ct2] ; **DFB1** : 68030 à 50 MHz [E https://github.com/dh219/DFB/wiki].
- **FireBee** : ordinateur ColdFire MCF5474, pas un Falcon [E].
- **Barracuda 040** (Wizztronics) : annoncée pour février 1995, abandonnée pour un 030 à 50 MHz (communiqué du 16/02/1997), jamais vendue (déduction) [E https://mikrosk.github.io/doitarchive/doitf030/0b0105.htm]. **Hawk** : 030 à 50 MHz [E].
- **Tempest** : citée comme carte du bus Falcon, pas comme accélérateur [E R4]. **« Eagle »** : aucune carte, c'est le logiciel de CAO de Czuba.

## 2. TOS et ROM

### 2.1 Firmware des cartes

**CT60/CT63/CT60e — « CT60 TOS ».** Base : TOS 4.04 d'Atari patché [B R4, C R5]. Auteurs :
D. Méquignon (2001-2012), X. Joubert (BIOS initial), P. Mandin (1.04a-PM, setup), M. Kropáček
« mikro » (mainteneur), insane/tSCc (1.05). Patches relevés dans les sources [C R5
`patchs.txt`, `cookies.S`, `sdram.S`] : PCR (superscalaire, rév. 1) ; registres de traduction
transparente (`0-$7FFFFFFF` copyback sauf `0-$FFFFFF` writethrough, `$80000000+` sans cache) ;
arbre PMMU et cookie `PMMU` ; copie du TOS en SDRAM protégée en écriture ; cookies `_CPU`,
`_FPU`, `CT60`, `_FRQ`/`_FRE`, `_FRB`, `XFRB` ; **060SP de Motorola intégré** (fpsp + isp),
remplacement des MOVEP, accès `$00FFxxxx` ; blitter et VDI par tampon en ST-RAM ; CPUSH dans
Pexec ; XBIOS `$C60A-$C60D`.

Licences lues dans les fichiers [C] : pas de LICENSE racine ; `flash.tos/license` GPL v2 ;
`flash.tos/src/ct60tos/LICENSE` LGPL 2.1 ; en-têtes `ct60.h`, `vars.h`, `cookies.S`, `sdram.S`
LGPL 2.1+ ; `ct60_setup/COPYING` GPL v2 ; `gentos.c` GPL v3+ ; `flash060.c` GPL v2+ ;
`ct60conf.c` sans en-tête. `nonfree/` contient `tos404.bin` (Atari), `sparrow.out` (tests
Atari), `sv_xbios.bin` (SuperVidel) — **non téléchargés**. `gentos` attend « --tos: path to
unmodified TOS 4.04 image ». Conséquence (déduction) : patchs libres et reconstructibles, mais
l'image flash contient TOS 4.04 : **média privé** fourni par l'utilisateur, ou construit
localement par `gentos` depuis son TOS 4.04.

Versions : 1.03c, 1.03d (= CT60e), 1.03e, 1.03f, 1.04a, 2.00/2.01 (« TOS060 + Drivers »), 3.00
(septembre 2026, XBIOS SuperVidel intégré), https://github.com/mikrosk/ct60tos/releases ;
branche `ctpcitos` : « Up to version 1.04a … source code was fully available. Later it was
split into TOS060 2.0x and Drivers 1.0x packages where only the latter had source code »
(sources 2.02 Beta 11 retrouvées, `drivers/LICENSE` GPL v2) ; forks
https://github.com/insane-rabenauge/ct60tos (1.05) et https://github.com/willyvmm/tos060e.
**« TOS 4.06 » et « TOS 7.x » : non trouvés.**

**AB040.** Aucune ROM propre ; TOS 4.04 de la carte mère + pilotes AUTO OverScan
`AB40_MMU.PRG`, `AB40_RAM.PRG`, `AB40_FPU.PRG` (v1.4, `AB40V14E.LZH`, CD STraTOS 1997 ;
binaires, licence inconnue, non téléchargés) [E R9]. Remplaçants : MC68040 ToolKit de
D. Little (freeware) [E R13], `BMMU_040.PRG` (Black Scorpion), `68040.PRG` (site RAND) [E].
L'identifiant XBRA « AB40 » que refuse `mint060sp.S` (§ 2.3) désigne vraisemblablement le
pilote FPU de l'AB040 (déduction). Tout est média privé ou à désassembler.

### 2.2 EmuTOS @ `05285e510226c5ca4258376b8aed120cd02278a4` (2026-11-27), grade [C] (source de ROM)

| Point | Constat | Référence |
|---|---|---|
| Détection CPU | bit IE du CACR 020 → 040+ ; puis `movec pcr,d1` : sans faute = 060. Vecteurs `$10`, `$2C`, `$F4` détournés pendant le test. | `bios/processor.S:64-127` |
| Cookies | `_CPU` (0/10/20/30/40/60) `bios/machine.c:673` ; `_FPU` `machine.c:689` : `$00100000` pour 060, `$00080000` pour 040 ; « the _FPU cookie value for 68060 is not defined by Atari ». PCR.DFP effacé sauf ID `$0431` (« broken 68LC/EC060 »). | `processor.S:135,162-246` |
| Caches | CACR 040 = `$80008000` ; 060 = `$80C08000` (EDC, EBC, CABC, EIC ; ESB non mis). TC = 0 ; ITT0 = `$00FFE000`, DTT0 = `$00FFA040`, DTT1 = `$00FF8000` : pas de copyback. Maintenance par CPUSHA entiers. | `processor.S:310-358,402-509` ; `vectors.S:859-900` |
| Vecteur 61 | Seul **MOVEP** est émulé (`emulate_movep`) ; tout autre opcode → panic. Faute d'accès : trame format 4 avec FSLW fabriquée. | `bios/bios.c:202` ; `vectors.S:954-997` ; `:214,959` |
| FPSP/060SP | **Aucun** embarqué (aucun fichier dans les 542 de l'arbre). CAS2, CHK2/CMP2, MULx.L/DIVx.L 64 bits et FP transcendantes non supportés. | recherche dans l'arbre |
| CT60 | **Aucun code dédié** (ni `MACHINE_CT60`, ni cookie, ni XBIOS, ni flash) ; deux commentaires : blitter coupé en présence de TT-RAM « e.g. a CT60 in 68060 mode » ; « TT-RAM may disappear on CT60, after reset into 68030 mode ». | `bios/machine.c:309` ; `bios/memory2.c:100` |
| RAM rapide | Générique « TT-RAM » à `TTRAM_START = $01000000`, sondage par Mio avec motif anti-miroir, `xmaddalt`, cookie `_FRB`. | `include/tosvars.h:76` ; `bios/memory2.c:35-86,147-150` ; `machine.c:450-483` |
| PMMU 040 | `bios/68040_pmmu.S` existe, `CONF_WITH_68040_PMMU = 0` ; hors ARAnyM : `#error`. | `include/config.h:1479,2263-2266` |
| Images | ROM Atari compilées `-m68000` ; `etos512` = image TT et Falcon ; pas de cible CT60. Statut : « Falcon030 + CT60 \| yes \| RFB \| 3 Jun 2025 \| tested with PRG » ; « 68060 (real) ». | `Makefile:234` ; `doc/readme-512k.txt:4-5` ; `doc/status.txt:33,92` ; `doc/changelog.txt:387-389` |

Conséquence (déduction) : **etos512k** (libre, GPL) est la ROM de départ pour un « Falcon +
040/060 générique » ; elle se contente d'un CPU nu + RAM rapide à `$01000000`. Elle sera
honnête sur le 060 tant qu'aucun programme n'utilise CAS2/CHK2/64 bits/FP transcendante.

### 2.3 FreeMiNT @ `428c9f2f` (2026-12-03), grade [C]

- Noyaux `mint040.prg` (`-DM68040`), `mint060.prg` (`-DM68060 -DPCI_BIOS`) : `sys/KERNELDEFS:67-75,108`.
- MMU 040/060 : `sys/arch/mmu040.S:32,44` (« MC68060, though I can't test this myself).
  EXPERIMENTAL! ») ; trames 040 (SSW) et 060 (FSLW) : `sys/arch/check_exc.h:93-144,248-280`.
- Paquets Motorola en programmes AUTO séparés : `040sp.prg` (`sys/arch/040sp/`), `060sp.prg`
  (`sys/arch/060sp/motorola/isp.sa`, `fpsp.sa`) ; `mint060sp.S` (GPL v2+) lit `_CPU`
  (l. 100-105), refuse si un XBRA « MCSP », « AB40 » ou « FPSP » tient déjà `$F4`
  (l. 132-144). **« AB40 »** = identifiant XBRA d'un pilote de l'Afterburner040 (déduction
  sur le nom, à recouper § 1).
- CT60 : cookie `CT60` = `$43543630` (`sys/cookie.h:86`) → `machine_ct60`
  (`arch/init_mach.c:169-171,375-376`) ; extinction par écriture en `$FA800000`
  (`arch/halt.c:87-93`) ; XBIOS `$C60A`/`$C60B` (température, paramètres) en commentaire
  (`syscalls.master:809-810`), fournis par le TOS de la CT60 (déduction) ; `_ramtop` remis
  à zéro si la TT-RAM disparaît après un passage 060 → 030 (`memory.c:446-455`).

### 2.4 Licences des paquets Motorola, grade [B] (notice d'origine reproduite)

**M68040 Software Package (FPSP040)** — Linux `arch/m68k/fpsp040/README:1-30` @
`28a23309c8e40d651faf4cc3cc9b71458a11b987` ; même texte dans FreeMiNT `sys/arch/040sp/README`
et NetBSD `sys/arch/m68k/fpsp/copyright.s` (v1.2, 1994/10/26) :

```
MOTOROLA MICROPROCESSOR & MEMORY TECHNOLOGY GROUP
M68000 Hi-Performance Microprocessor Division
M68040 Software Package

M68040 Software Package Copyright (c) 1993, 1994 Motorola Inc.
All rights reserved.

THE SOFTWARE is provided on an "AS IS" basis and without warranty.
To the maximum extent permitted by applicable law,
MOTOROLA DISCLAIMS ALL WARRANTIES WHETHER EXPRESS OR IMPLIED,
INCLUDING IMPLIED WARRANTIES OF MERCHANTABILITY OR FITNESS FOR A
PARTICULAR PURPOSE and any warranty against infringement with
regard to the SOFTWARE (INCLUDING ANY MODIFIED VERSIONS THEREOF)
and any accompanying written materials.

To the maximum extent permitted by applicable law,
IN NO EVENT SHALL MOTOROLA BE LIABLE FOR ANY DAMAGES WHATSOEVER
(INCLUDING WITHOUT LIMITATION, DAMAGES FOR LOSS OF BUSINESS
PROFITS, BUSINESS INTERRUPTION, LOSS OF BUSINESS INFORMATION, OR
OTHER PECUNIARY LOSS) ARISING OF THE USE OR INABILITY TO USE THE
SOFTWARE.  Motorola assumes no responsibility for the maintenance
and support of the SOFTWARE.

You are hereby granted a copyright license to use, modify, and
distribute the SOFTWARE so long as this entire notice is retained
without alteration in any modified and/or redistributed versions,
and that such modified versions are clearly identified as such.
No licenses are granted by implication, estoppel or otherwise
under any patents or trademarks of Motorola, Inc.
```

**M68060 Software Package (M68060SP)** — deux en-têtes publiés :
Linux `arch/m68k/ifpsp060/README:1-27` @ `28a23309` : « Production Release P1.00 -- October
10, 1994 », « Copyright © 1993, 1994 Motorola Inc. » ; NetBSD
`sys/arch/m68k/060sp/dist/readme` (v1.1, 2000/04/14) et FreeMiNT
`sys/arch/060sp/motorola/README` : « Production Release » sans numéro, « Copyright (C) 1993,
1994, 1995, 1996 Motorola Inc. ». Corps commun (aux retours à la ligne près) : mêmes trois
paragraphes « AS IS » / « IN NO EVENT » / « You are hereby granted a copyright license to
use, modify, and distribute the SOFTWARE so long as this entire notice is retained without
alteration in any modified and/or redistributed versions, and that such modified versions
are clearly identified as such. No licenses are granted by implication, estoppel or
otherwise under any patents or trademarks of Motorola, Inc. »

Lecture (déduction, pas un avis juridique) : licence permissive, compatible avec une
distribution dans NeoST si la notice est conservée intacte ; utile pour des **tests** (itest,
ftest) ou un « FPSP hôte » chargé en RAM, sans toucher au TOS propriétaire. Archive
Motorola/NXP d'origine : non trouvée (NXP refuse les clients non navigateurs) ; une
« P1.01 » n'est connue que par un fil NXP non lu, [E].

## 3. Documents constructeurs et sources primaires

### 3.1 Motorola (téléchargés)

Dossier `/private/tmp/claude-501/s/753992986000/scratchpad/accel/pdf/` (49,4 Mo) :

| Fichier | URL | Octets | SHA-256 | Édition | Tranche |
|---|---|---|---|---|---|
| `MC68040_Users_Manual_1993.pdf` | https://bitsavers.org/components/motorola/68000/68040/MC68040_Users_Manual_1993.pdf | 17 233 053 | `93741393f70656941e413beb232c060a5e4e0218ea2adc2f5b392f9165454a7f` | M68040UM/AD Rév. 1 (« Revised 1992, 1993 »), 040/EC040/LC040, scan OCR | bus sans DSACK (§ 7.2), access error format `$7` et continuations (§ 8.4.6), FPU non implémentée (§ 9.6, Table 9-10), trames FSAVE (§ 9.8), MMU (§ 3), caches (§ 4), FPSP (annexe E) — [B] |
| `MC68060UM_AD_Rev1_M68060_Users_Manual_1994.pdf` | https://bitsavers.org/components/motorola/68000/68060/MC68060UM_AD_Rev1_M68060_Users_Manual_1994.pdf | 29 813 011 | `bd87e22f4357eeb4a38d05db0efd26df3a41c0cb0904d848e4840863ea629bb9` | M68060UM/AD Rév. 1, 060/LC060/EC060, scan OCR | vecteurs 60/61 (§ 8.2.4), FSLW et trame `$4` (§ 8.4.4), PCR/TCR/CACR, différences avec le 040 (§ 11), M68060SP (annexe C), bus (§ 7) — [B] |
| `M68000PM_AD_Rev_1_Programmers_Reference_Manual_1992.pdf` | https://bitsavers.org/components/motorola/68000/68000/M68000PM_AD_Rev_1_Programmers_Reference_Manual_1992.pdf | 2 394 181 | `06220243d88ed893a60efa25a462a6c3f918469d946598053231b10403299f25` | M68000 Family Programmer's Reference Manual, 1992 (« Rev 1 » seulement dans le nom de fichier) | encodages MOVE16, CINV/CPUSH, PFLUSH/PTEST 040, PLPA, MOVEC par modèle — [B] |

Non téléchargés mais en 200 sur bitsavers : `MC68040_Designers_Handbook_1990.pdf`
(9 352 953 o), `MC68040_Users_Manual_1989.pdf` (21,8 Mo), `MC68EC040_Users_Manual_1991.pdf`
(4,9 Mo), `MC68LC040_Preliminary_Technical_Summary_Aug1991.pdf` (2,0 Mo),
`M68000_Family_Reference_1988.pdf` (23,2 Mo), tous sous
`https://bitsavers.org/components/motorola/68000/`. Le M68060SP n'a pas de document séparé
trouvé : annexe C du M68060UM. Toutes les URL NXP rendent 404 à un client non navigateur :
non vérifiées.

### 3.2 Cartes

| Document | Taille, SHA-256 | Ce qu'il tranche | Grade |
|---|---|---|---|
| R1 `chg.pdf` Rév. 5.2 (+ Rév. 6.3) | 167 075 o, `fbc6dfac…` (`df434d6b…`) | plans 24 bits (030) et 32 bits (060), registres SDR-60/ABE-60, I2C du SPD, rafales, interruptions, brochage des CPLD, fenêtre d'émulation | B |
| R2 `CTHG.pdf` Rév. 8.0 | 1 725 408 o, `1e935c0b…` | plan 32 bits final, images `$FF`/`$FFE`, IDESWA, CTPCI, slot, watchdog TEA | B |
| R3 `CTPHG.pdf` Rév. 1.8a | 531 798 o, `06de8a7f…` | PLX 9054 : arbitrage, rafales, TEA, retry | B |
| R6 `CT63_schematics.pdf` | 940 274 o, `bc7431d8…` | MC68060RC, 2× XC95144XL, 29F800, CY2309, 74LVC245 ; connecteur F30 (CLK, CLK500, BR, BG30, BGK, AS, UDS, LDS, FC0-2, DTK, BERR, IPL…) | B |
| `schema_plx.pdf`, `schema_top.pdf`, `logicarchi.pdf` (CTPCI) | `3daebca9…`, `4b2c17d9…`, `d07ec8bd…` | pont PCI, blocs du CPLD | B |
| R7a `Arbit_Start.gif` (+ `Arbit_CT60-F30.gif` `2125e1e3…`, `Stram16.gif` `ce6f1de6…`, non examinés) | `a080268e…` | prise du bus au reset, cycles ST-RAM vus du 060 | A |
| R7b `ABE-F30access.jpg` | `5ed45b03…` | un long découpé en deux cycles 16 bits | B |
| R4 `ct60.u`, R5 sources | `a8bcb877…` ; `sdram.S` `ecd79c74…` | contrat logiciel : cookies, PCR, TTR, ramtop, Maddalt | B/C |
| `CTPCI.hyp` (S. Uhlig, 2010) | 531 384 o, `8b004248…` | historique des CPLD | B |
| `F30_REGS.txt` (« Atari F030 + CT60 Hardware Register Listing V1.0 », 2003) | ZIP `855f2578…` | liste de seconde main | E |
| Non téléchargés : schémas CT60 `sheet1_HR.jpg`…`sheet3_HR.jpg` (https://web.archive.org/web/20040625180227/http://www.czuba-tech.com:80/ct60/sheet1_HR.jpg) ; chronogrammes SDRAM, DSP-IACK, MFP-IACK, SDMA (https://web.archive.org/web/20040405203728/http://www.czuba-tech.com:80/CT60/english/technical.htm) | — | timings d'accès Falcon vus du 060 | B/A |

Aucune licence sur les documents de Czuba (publiés gratuitement). **Sources ABEL/VHDL des CPLD
jamais publiées** (JEDEC compilés seulement). **AB040 : aucun manuel, schéma ni document
technique public.** Côté Falcon : connecteur d'extension J16/J20, [B] SG C303062-001 rév. L
f. 7 p. 161 (`ttf-notes/r7-schemas-falcon.md:392-404`) ; GAL U44/U62/U63/U67/U68
(`extern/datasheets/F030_GALs_Czuba.zip`, SHA-256 `bead7487…`, [C]/[D] selon
`docs/REFERENCE_LADDER.md:84`).

## 4. Ce que font les autres émulateurs

### 4.1 Hatari @ `36a8acf0` (cœur CPU = WinUAE embarqué, `src/cpu/`)

| Point | Constat | Grade et référence |
|---|---|---|
| Choix du CPU | `--cpulevel 0..6` ; 6 est converti en niveau interne 5 (68060). Aide : « EmuTOS/TOS 2.06 only! ». | [D] `src/options.c:480-481`, `1987-1999` |
| FPU | `--fpu none/68881/68882/internal` ; « internal » réservé à 040/060 ; une 6888x sur 040/060 est remplacée par la FPU interne. | [D] `src/options.c:492-493` ; `src/m68000.c:392-412` |
| MMU | `--mmu` ; `mmu_model = cpu_model` quand activé. | [D] `src/options.c:498-499` ; `src/m68000.c:424-429` |
| TT-RAM sur Falcon | `--ttram 0..1024` Mio, à `$01000000` (« TOS 3 and TOS 4 always expect extra RAM at this address »). Sur Falcon, Hatari **patche TOS 4.04** : appel `Maddalt()` + cookie `_FRB` (tampon de 64 Kio en ST-RAM). | [D] `src/options.c:466-467` ; `src/cpu/memory.c:47-48` ; `src/tos.c:185-229` ; `doc/manual.html:370-374` |
| 68040/68060 sur Falcon | Pas de carte modélisée : Hatari **patche le TOS 4.0x en ROM** (`TP_FIX_040`, `TP_FIX_060`) : cookie `_CPU` = 40 ou 60, `PFLUSHA` au lieu du test 030, `MOVEC CACR` neutralisés, `CPUSHA`/`CINVA` à la place des vidages 030, nouveau code de démarrage injecté à `$E7B000` (ITT0/DTT0 = `$00FFE000`/`$00FFE040`, TC = 0, puis CACR = `$8000`), MOVEP remplacés pour le 060 (`$E7F000`). 27 patches 040 et 31 patches 060 pour TOS 4.04 ; tables pour 4.00/4.01/4.02 aussi. | [D] `src/tos.c:74-76`, `155-183`, `232-266`, `268-458`, `509-721`, condition `792-795` |
| Indice CT60 | Le code injecté à `$E7B000` cherche les marques `'TREE'` et `'KEEP'` à SRP−24/−20 pour conserver un arbre PMMU déjà posé, et embarque des stubs NatFeats (`nf_id` `$7300`, `nf_call` `$7301`). Je ne sais pas d'où vient ce motif (CT60 TOS ? Aranym ?) : non sourcé dans Hatari. | [D] `src/tos.c:299-458` ; origine [F] |
| CT60 | **Aucune** émulation : aucun registre, aucun cookie `CT60`, aucune flash. `grep -i ct60 src/` ne rend rien. | [D] recherche locale |
| Instructions absentes du 060 | Table `table68k` : champ « Unimplemented after » = 5 pour CHK2/CMP2, CAS2, MOVEP ; à l'exécution, `op_unimpl` lève le **vecteur 61** ; MULx.L/DIVx.L 64 bits et CAS désaligné testés dans `newcpu_common.c`/`gencpu.c`. Hatari force `int_no_unimplemented = fpu_no_unimplemented = true` : il **trappe comme le silicium** et ne fournit pas d'ISP/FPSP. | [D] `src/cpu/table68k:36-46,83,142-150` ; `src/cpu/newcpu.c:1955-1962,2085-2094,4235-4243` ; `src/cpu/newcpu_common.c:1271,1343` ; `src/m68000.c:414-415` |
| PCR, BUSCR | MOVEC `$808` (PCR) et `$008` (BUSCR) gérés ; bit 1 du PCR désactive la FPU. | [D] `src/cpu/newcpu_common.c:35-68,160-181,1658` |
| Instructions 060 propres | LPSTOP, PLPAR/PLPAW ; PTEST « 68040 only ». | [D] `src/cpu/table68k:505-532` |
| Caches 040/060 | Cache de données 040/060 émulé en option (`--data-cache`) ; sans MMU par défaut. | [D] `doc/release-notes.txt:1145` ; `src/options.c:484-485` |
| Statut | « 68010 and 68040, 68060 have never been used in official Atari computers » ; le 060 est « experimental ». | [D] `doc/manual.html:1471-1476` |

### 4.2 MAME, WinUAE, Aranym, Musashi, Moira amont (lus par `gh api`)

| Émulateur @ commit | 040 | 060 | Instructions non implémentées | Référence [D] |
|---|---|---|---|---|
| MAME `b7307c12` | M68EC040, M68LC040, M68040 ; timings « TODO: these values are not correct » ; MMU 040 (TTR, tables, PTEST) ; cache de données « TODO », CPUSH sans effet | **aucun** | FPU 040 : transcendantes exécutées directement, pas de piège (déduction de lecture, non exécuté) ; FSAVE IDLE `$41000000`, BUSY 96 o. | `src/devices/cpu/m68000/m68040.h:55-57` ; `m68kcpu.cpp:447,802-812` ; `m68kmmu.h:638-945` ; `m68k_in.lst:8482-8499` ; `m68kfpu.cpp:616,1830-1855,2117,3076-3098` |
| WinUAE `78ed88fe` (GPL v2) | complet (MMU `cpummu.cpp` dérivée d'ARAnyM, caches en option) | oui | Option `int_no_unimplemented` : niveau 5 → `op_unimpl` → vecteur 61 ; sinon exécution directe. FPU : vecteur 60 (`fpp.cpp:1386-1393`), 11 (`:408-420`), 55 (`~:395-405`). FSAVE 060 de 12 o. ; 040 : 4 o., UNIMP 44/52 o. (rév. `$40`/`$41`), BUSY 96 o. | `newcpu.cpp:1995-2024,3825-3833` ; `newcpu_common.cpp:1268,1340` ; `gencpu.cpp:8908-8920` ; `fpp.cpp:2774-2830` |
| ARAnyM `ad7f9b7d` | 68040 + MMU040, FPU 040/6888x, JIT | non | — | `README.md:32-56`. Machine **virtuelle** TOS/MiNT, pas un Falcon matériel ni une CT60 : utile seulement comme second avis sur la MMU 040 (source de celle de WinUAE). |
| Musashi `313ebf1b` | EC/LC/040, PMMU 68851/030/040 | non | — | `m68k.h:96-106` |
| Moira amont `b0c0c0f7` | identique à l'épingle NeoST sur ce sujet | non | — | `Moira/MoiraTypes.h:88-99` ; `HowToUseTheFpu.md:94-102` (en partie dépassé : la trame UNIMP existe) ; `HowToUseTheMmu.md:76` (caches 040 non émulés) |

Conclusion (déduction) : **aucun émulateur ne modélise une CT60 ni une AB040** ; tous
modélisent un CPU 040/060 nu. La seule référence de comportement 060 complète est le cœur
WinUAE (aussi dans Hatari), grade D.

## 5. Manques dans Moira (épingle `5011f37f` + patches NeoST)

### 5.a Modèles

| Point | Constat | Référence |
|---|---|---|
| Modèles connus | `M68000, M68010, M68EC020, M68020, M68EC030, M68030, M68EC040, M68LC040, M68040`. **Aucun 68060** (ni EC/LC060). | `MoiraTypes.h:87-99` |
| Nature du 040 | Commentaire amont : « Non-cycle exact emulation (68020 core, FPU, 68040 MMU) ». Le 040 passe par le gabarit `Core::C68020` et ses cycles (`CYCLES_68020`). | `MoiraTypes.h:96-98` ; p. ex. `MoiraExec_cpp.h:5849` |
| Masques de disponibilité | `AV::*` sont des `u16`, un bit par modèle (9 bits utilisés). Trois modèles 060 tiennent encore (12 bits). `M68030_UP = M68030 | M68040`, `M68020_UP` inclut le 040. | `MoiraTypes.h:662-676` |
| Vérification d'état | Le sérialiseur amont refuse un modèle `> M68040`. | `MoiraSerialize_cpp.h:43` |
| Formats de trame | 040 : formats 0, 1, 2, 3, 4, 7 acceptés au RTE. | `MoiraTypes.h:136-160` |

**Ajouter le 68060.** Ce que le manuel impose (M68060UM/AD Rév. 1, 1994, fichier
`scratchpad/accel/pdf/MC68060UM_AD_Rev1_M68060_Users_Manual_1994.pdf`, SHA-256 au § 3) :

| Point 060 | Source [B] | À faire dans Moira (déduction) |
|---|---|---|
| Vecteur 61 « unimplemented integer » : MULx 64 bits, DIVx dividende 64 bits, CAS2, CHK2, CMP2, CAS désaligné, MOVEP ; trame format `$0`, PC = l'instruction fautive | § 8.2.4 p. 8-7/8-8 ; § 7.7.6 p. 7-31 (CAS2/CAS désaligné émulés par le M68060SP via BUSCR) | Nouveau modèle, nouveaux masques `AV`, table d'opcodes : ces opcodes vers un `execUnimplInt` (vecteur 61), pas ILLEGAL. Le test « 64 bits » se fait sur le mot d'extension (bit 10) au décodage. |
| Vecteur 60 « unimplemented EA » : F<op>.X/P `#imm`, FMOVEM.L `#imm` de 2 ou 3 registres de contrôle, FMOVEM.X liste dynamique ; trame `$0`, FPIAR inchangé | § 8.2.4 p. 8-8 ; Table 6-11 p. 6-19/6-20 | Nouveau chemin dans `MoiraExecFPU_cpp.h`. |
| FPU 060 : non câblées = celles du 040 **sauf FINT/FINTRZ** (câblées au 060) **plus FTRAPcc, FDBcc, FScc** ; vecteur 11 trame `$2` (PC suivant + EA) ; vecteur 55 pour les types non supportés | Table 6-11 p. 6-20 ; § 6.5.1 | `FPU::isSupported` par modèle ; un `FPUModel::M68060`. |
| PTEST **absent** (illegal) ; MMUSR absent (MOVEC → illegal) ; PLPAR/PLPAW nouveaux | § 11.1.2.2.4 p. 11-4 ; § 4.7.3 p. 4-30 | `isValidMovecReg` par modèle ; PLPA dans `MoiraExecMMU_cpp.h`. |
| PCR (`MOVEC`), bit DFP coupe la FPU (trame type `$4` « LC040 ») ; ESS = superscalaire ; TCR (traduction par défaut) nouveau | § 11.1.2.1.1-2 p. 11-2 | Registres neufs, sérialisés. |
| Une seule pile superviseur (pas de MSP) ; le bit M existe pour le logiciel, effacé à la prise d'une interruption | § 11.1.2 p. 11-1 | `setSupervisorFlags` par modèle. |
| CACR à bits nouveaux (cache de branchement, tampon d'écriture) | § 11.1.2.1.4 p. 11-3 | Masque `getCacrMask` du 060. |
| Access error : trame **format `$4`** avec FSLW (et non `$7`) | § 8.4.4 p. 8-21 ; § 8.4.4.3 p. 8-22 ; § 11.1.2.1.5 p. 11-3 | Nouveau `writeStackFrame0100` d'access error, formats acceptés au RTE. |
| Pas de dimensionnement dynamique du bus | § 7.2 p. 7-5 | Comme le 040 (ci-dessous). |
| M68060SP remplace le FPSP 040, qui « does not work properly with the MC68060 » | § 11.1.2.1.3 p. 11-2/11-3 | Le firmware de la carte doit fournir l'060SP (§ 2). |

Le superscalaire, le cache de branchement et le cycle exact sont sans effet sur la fonction
et peuvent rester absents (déduction).

### 5.b Le 68040 dans Moira, point par point

| Point | État | Code | Commentaire |
|---|---|---|---|
| MOVE16 (5 formes) | **implémenté** | `MoiraInit_cpp.h:2078-2095` ; `MoiraExec_cpp.h:5871-5976` | 4 lectures longues puis 4 écritures longues, adresse alignée sur 16 ; pas de rafale ni de transfert de ligne. « Ax = Ay incrémenté une fois » (choix amont, non sourcé dans le code). Cycles : `CYCLES_68020(18)` fictifs. |
| CINV, CPUSH | **décodés, sans effet** | `MoiraExec_cpp.h:5833-5868` | « The caches of the 68040 are not emulated ». Portée 0 → line F. Privilégiés. |
| Caches 040 | **absents** | `Moira.cpp:121` ; `MoiraDataflow_cpp.h:983` | Le cache d'instructions n'est émulé que de 020 à 030 ; aucun cache de données 040. CACR 040 : seuls les bits 31 (DE) et 15 (IE) sont gardés (`MoiraInfo_cpp.h:72-88`). Conséquence (déduction) : un défaut de cohérence copyback (DMA, code auto-modifiant sans CPUSH) **ne se verra jamais** dans NeoST. |
| PFLUSH 040 (N, page, AN, A) | **implémenté** | `MoiraInit_cpp.h:2034-2047` ; `MoiraExecMMU_cpp.h:323-352` | Espace choisi par DFC. |
| PTEST 040 (R/W) | **implémenté** | `MoiraExecMMU_cpp.h:628-643` | Résultat dans MMUSR. |
| MOVEC 040 | **implémenté** | `MoiraExec_cpp.h:3490-3582` ; `MoiraExecMMU_cpp.h:23-38` | TC `$003`, ITT0/1 `$004-5`, DTT0/1 `$006-7`, MMUSR `$805`, URP `$806`, SRP `$807` ; CAAR refusé ; MSP/ISP gardés. EC040 : écriture du TC ignorée. |
| MMU 040 | **implémenté** | `MMU/MMU040.h` (215 l.), `MMU/MMU040.cpp` (481 l.) | Arbre fixe à 3 niveaux (128/128/64 ou 32), pages 4 K/8 K, descripteur indirect suivi une fois, bits U et M réécrits (mot bas), W hérité, S, CM, G, U0/U1, ITT/DTT avec CM, deux ATC de 64 entrées (instructions/données) avec bit d'historique, PFLUSH global/non global. Écart possible (déduction) : ATC entièrement associative alors que le 040 réel a 4 voies × 16 ensembles ; mises à jour U/M sans cycle verrouillé. |
| Faute MMU | **implémenté** | `MoiraExecMMU_cpp.h:180-199` | SSW 040 avec ATC, taille, RW, FC. |
| Trame d'access error (format `$7`) | **partiel** | `MoiraExceptions_cpp.h:138-176`, `486-491` ; `MoiraDataflow_cpp.h:1311-1323` | 30 mots écrits ; WB1 et WB2 toujours vides (pas de cache donc pas de poussée de ligne, déduction), WB3 = l'écriture fautive (WB3S valide). EA = FA = adresse logique. Reprise : registres remis à l'instantané d'avant l'instruction quand `SAVE_REGS` ou `MMU` est posé (`MoiraExceptions_cpp.h:640-653`, `Moira.cpp:355-371`) puis RTE saute la trame (`size = 60`) et relance l'instruction : conforme au modèle « restart » ([B] M68040UM/AD Rév. 1 § 8.4.6.7 p. 8-27 : sans bit de continuation, « resumes normal instruction execution » ; les write-backs en attente « must be completed by the exception handler »). **Absents** : bits de continuation CP, CU, CT, CM (§ 8.4.6.2 p. 8-24/8-25) et leur traitement au RTE (CT réécrit la trame en format `$2` et prend la trace ; CM reprend MOVEM à l'EA empilée). NeoST ne pose `SAVE_REGS` que pour le 030 (`Cpu68k.cpp:385`). |
| Erreur d'adresse | **implémenté** | `MoiraExceptions_cpp.h:416-422` | Trame format `$2` « like UAE ». |
| FPU 040 câblée | **implémenté** | `FPU/FPU.cpp:44-72` | Les opérations absentes du 040 (FSIN, FCOS, FETOX, FLOGN, FMOD, FREM, FSCALE, FINT, FINTRZ, FMOVECR…) sont marquées non supportées ; FSxxx/FDxxx propres au 040 supportés. Liste conforme à [B] M68040UM/AD Rév. 1 Table 9-10 p. 9-21 (FLOG2 n'apparaît pas dans l'extraction texte de la table, probable perte d'OCR ; Moira le trappe). Trame : vecteur 11, format `$2` (§ 9.6.1 p. 9-20/9-21 ; une F-line illégale prend le format `$0`). |
| Instruction FP non implémentée | **implémenté** | `MoiraExecFPU_cpp.h:1132-1209`, `1240-1246` ; `MoiraExceptions_cpp.h:933-944` | Vecteur 11, trame format `$2` (PC suivant + EA), état « UNIMP » prêt pour un FSAVE (CMDREG1B, ETEMP, FPTEMP, STAG/DTAG, E1 pour le packed). Conçu pour qu'un **FPSP 040 réel** tourne. |
| Type de donnée non supporté (vecteur 55 ; dénormaux, non normalisés) | **absent** | `FPU/FPU.cpp:360-380` | Moira calcule les dénormaux en « matériel » au lieu de trapper. Effet (déduction) : invisible quand le FPSP est installé, mais un programme qui compte les entrées du vecteur 55 verrait une différence. |
| FSAVE/FRESTORE 040 | **implémenté** | `FPU/FPU.cpp:893-965` ; `MoiraExecFPU_cpp.h:626-720` | Trames NULL, IDLE (4 o., version `$41`), UNIMP (`$30`), BUSY (`$60`). |
| Exceptions FP post-instruction | **implémenté** | `MoiraExceptions_cpp.h:804-831` | Trame format `$3` avec EA. |
| Accès 32 bits sans dimensionnement dynamique | **à adapter côté hôte** | `MoiraDataflow_cpp.h:759-800` ; `MoiraInterface.h:144` | Moira consulte `dsack()` pour TOUS les modèles du cœur 020. [B] M68040UM/AD Rév. 1 § 7.2 p. 7-3 : « Unlike the MC68020 and MC68030 processors, the M68040 does not support dynamic bus sizing » (un MC68150 externe peut le faire) ; idem 060, M68060UM § 7.2 p. 7-5. L'adaptateur NeoST doit donc répondre 32 bits partout et modéliser la conversion vers le bus 16 bits du Falcon dans la **logique de la carte**. |
| Prélecture / trame 030 | **non applicables** | `MoiraDataflow_cpp.h:1536`, `1690` | Le code de prélecture « cible du changement de flot » est réservé à 030 (`cpuModel < M68EC040`). |
| Tests amont | Unit (`MmuExecTests` : 40 mentions du 040, `FpuExecTests` : 31), `RetryMoira040` (rejeu de chaque accès fautif), `RandomUAE` avec MMU 040 contre le cœur UAE. | `build-moira-runner/src-vendored/Tests/` (copie locale de l'amont `5011f37f`) ; `Tests/SST/CMakeLists.txt:23-25` ; `Tests/Random/ExecRunner.cpp:76` | Grade D : un vert = « d'accord avec UAE ». Le banc NeoST lance déjà `RetryMoira040` (vert, `runner-vendored.log`). |

### 5.c Ce que NeoST a dû patcher pour le 68030 et ce qui serait à refaire

Patches propres au 68030 (en-têtes de `extern/moira/NEOST_VENDOR.md`) : trame autoportante et
RM (l. 187), IRQ au RTE d'un cycle complété (283), délégué `cback` (313), BRA et remise du
cache de données (347), forme fiea (380), images des étages (405), numéro du transfert
d'opérande (417), défaut à la cible JSR/BSR/RTD et étage B (440), cycles du parcours PMMU
(565), écriture partielle et write allocation (582), sauvegarde des caches 030 (902), défaut
de prefetch (914). **12 lots**, tous sur les trames `$A/$B`, la file 030, les caches 030 et
le bus dynamique : aucun ne s'applique tel quel au 040/060 (déduction : trames, caches et bus
différents). Les patches génériques (IACK, illegalOpcodeHook, watchpoints, reset gardé)
restent valables.

Hypothèses « 68030 » côté NeoST (comptées par `grep`, `src/**/*.cpp|hpp`) :

| Motif | Occurrences | Fichiers principaux | Classe |
|---|---|---|---|
| `CPUModel::` | 15 | `src/core/Cpu68k.cpp` seul | adaptateur |
| `machineHas68030` | 47 | 18 fichiers (Bus, Machine, Cpu68k, GUI, headless, libretro, web, GemdosHd…) | profil machine |
| `bus030` | 19 | `Cpu68k.cpp` | timing de bus |
| `cpu030` / `Regs030` | 18 / 18 | Cpu68k, DebugReport, GUI | débogueur, état |
| `mmu030` | 6 | `Cpu68k.cpp` (ATC, `translate`, désassemblage logique) | débogueur |
| `serialize030` | 3 | `Cpu68k.cpp` | état sauvegardé |
| `dsack`/`DSACK` | 18 | `Cpu68k.cpp` | bus dynamique |
| `machine == MachineType::Tt` (dont TT-RAM) | 65 | Bus, Machine… | plan mémoire |

Points durs (déduction) : `selectMachineModel` (`Cpu68k.cpp:348-379`) choisit M68030 ou
M68000 ; `read32/write32` (`Cpu68k.cpp:1003-1022`) et `willProcessFault`/`didHaltCPU`
(`:501-552`, `:595-606`) testent `== M68030` ; `serializeState` refuse les drapeaux MMU hors
030 (`:1238-1247`) ; `regs030()`, `atcLines()`, `translate()` (`:2461-2505`) ne parlent que
la PMMU 030. Un `cpuIs030Plus()` / `cpuIs040Plus()` et une seconde famille de vues de
débogage suffiraient pour le gros des 15 sites.

### 5.d Tests disponibles

| Suite | Couvre | Référence | Licence | Grade du verdict |
|---|---|---|---|---|
| SingleStepTests (Tom Harte et dérivés) | **68000 seulement** (`680x0` @ `e0d5ece9`, `m68000` @ `64b25311`) | github.com/SingleStepTests | `m68000` MIT ; autres sans licence | — |
| cputest de WinUAE | Registres entiers et FPU, trames d'exception, écritures mémoire ; 040 « Almost complete », 060 « Same as 68040 » ; **ni MMU, ni caches, ni FSAVE/FRESTORE** ; cible Atari (`cputest/atari.S`, « STF/STE/TT/Falcon », N. Pomarède, `makefile.st`) | `cputest/readme.txt:14,51-52,84-89` @ WinUAE `78ed88fe` | GPL v2 du dépôt (déduction) | D (attendus du cœur UAE) tant que non rejoués sur le fer |
| itest / ftest (Motorola) | itest : MUL/DIV 64 bits, MOVEP, CAS, CAS2, CMP2/CHK2, modes d'adressage ; ftest : FP non implémentées, EA non implémentée, OVFL/UNFL, INEX, SNAN, OPERR, DZ, type non supporté. « simple tests » de bonne installation du paquet | `itest.s:169-2627`, `ftest.s:242-1245` (NetBSD/FreeMiNT) ; `.sa` dans Linux `ifpsp060/` | notice Motorola (§ 2.4) | B pour les vecteurs et trames attendus par le paquet ; ne prouve pas l'arithmétique |
| Moira amont | Unit (FPU, MMU 040), `RetryMoira040` (sans référence), Sequence 000-030 contre UAE (`--cpu 68040` possible, hors automatique), CpuTester (images produites par cputest) ; **rien pour le 060** | `Tests/README.md` @ `b0c0c0f7` ; copie locale `build-moira-runner/src-vendored/Tests/` | MIT | D |
| Banc NeoST | `tools/run_moira_runner.sh` (Unit, UnitFast, Smoke, SequenceUAE020/030, RetryMoira030/040 verts au `5011f37f`) ; `tools/cpu_swap_gate.py` (empreintes A/B) ; rien de propre au 040 | `tools/run_moira_runner.sh:12-17` ; `build-moira-runner/runner-vendored.log` | — | D / snapshot |

Recette proposée (déduction) : (1) `RandomUAE --cpu 68040` et SequenceUAE en 040 à ajouter au
runner ; (2) cputest 040/060 en image Atari sous NeoST, attendus produits par WinUAE (D) ;
(3) itest/ftest sous le 060SP chargé en AUTO (FreeMiNT `060sp.prg`) : prouve que vecteurs 60,
61, 11, 55 et trames sont ceux qu'attend le paquet Motorola (B pour le contrat).

## 6. Côté machine NeoST

| Sujet | Aujourd'hui | Ce qu'un accélérateur demande | Source |
|---|---|---|---|
| Masque d'adresse | Falcon = 24 bits (`Bus::addressMask`, `Bus.hpp:111-114`), [B] SG C303062-001 rév. L f. 12 : A31-A24 du 68030 non reliés. | CT60 [B R1] : carte mère en `$00000000-$00FFFFFF` **et** en image `$FF000000-$FFFFFFFF`, SDRAM en `$01000000+`, E/S de la carte en `$F0000000-$FBFFFFFF`, slot 060 en `$40000000-$BFFFFFFF` : c'est exactement la forme de `normalizeAddress` du TT (déduction : la réutiliser pour « Falcon + carte »), plus une fenêtre flash en `$00E00000` qui remplace la ROM. | `src/core/Bus.hpp:110-125` |
| RAM rapide | La TT-RAM existe à `$01000000` mais toutes les branches sont gardées par `machine == MachineType::Tt` (65 tests `== MachineType::Tt` dans `src/`, 28 usages de `kTtRamBase`) ; `Machine::setTtRamSize` refuse tout autre profil (`Machine.cpp:1444-1461`). | Réutilisable presque telle quelle (déduction) : remplacer le test de profil par une capacité « RAM rapide présente ». La taille (64 à 512 Mio sur CT60, [B R1]) passe déjà la grammaire `parseTtRamMiB` (1 024 Mio). Les états sauvegardés emportent déjà `ttRam` (`Bus.cpp:93`, `Machine.cpp:1580-1582`). | `src/core/Bus.cpp:495-530,588-614,726-728,899-901,1219-1241` |
| Bus de la carte mère | Modèle de cycles 68030 par région (`bus030Region`, `bus030Clocks`, `bus030Cycle`, `Cpu68k.cpp:899-994`) : ST-RAM 4 horloges [B], ROM/E-S [F]. | Le CPU de la carte n'attaque pas la carte mère directement : il passe par la logique de la carte (CPLD) et le connecteur d'extension (16 bits, ADDR1-23, AS/UDS/LDS/DTACK, BR/BGACK, BMODE : [B] SG rév. L f. 7, p. 161, J16/J20, relevé dans `ttf-notes/r7-schemas-falcon.md:392-404`). Vu du 060 (CT60) : un long vers une zone 16 bits = deux cycles AS [B R7b], accès Falcon à 16 MHz [B R4], fenêtre de 6 CLK avant l'accès Falcon [B R1]. Le nombre exact d'horloges 060 par accès ST-RAM ou E/S reste [F] : sources des CPLD non publiées ; chronogrammes `Stram16.gif` [A] à lire. | `src/core/Cpu68k.cpp:899-1022` |
| Horloge CPU | `cpuMul` ∈ {1, 2, 4} et `busOfClock` par décalage (`Cpu68k.cpp:313-319`). | Un 040 à 25/33 MHz et surtout un 060 à 66-100 MHz demandent un rapport non puissance de 2 (déduction) : division réelle dans le chemin chaud ou domaine d'horloge séparé. | `src/core/Cpu68k.cpp:120,313-319,366-379` |
| FPU | Falcon : 68882 externe par l'interface coprocesseur de Moira (`setCPModel`, `Cpu68k.cpp:358-361`). `src/io/Fpu.cpp` = 68881 périphérique du Mega STE. | 040/060 : FPU interne (`fpu.setModel(FPUModel::M68040)`) ; le support 6888x de la carte mère devient sans objet (`hasCPI` faux). | `src/core/Cpu68k.cpp:348-362` ; `MoiraTypes.h:113-131` |
| États sauvegardés | v84 ; `serialize030` pour PMMU/caches 030 ; drapeau MMU refusé hors 030. | Format nouveau : MMU040 (registres + 2×64 ATC), `fpu.unimp`, registres de la carte (flash, CPLD). L'amont sérialise déjà MMU040 et `fpu.unimp` (`MMU040.h:118-128`) ; NeoST non (`NEOST_VENDOR.md:96-99`, `TODO.md:773-783`). | `src/core/Cpu68k.cpp:1238-1247` ; `src/core/Machine.cpp:1444` |
| Débogueur | `regs030`, `atcLines`, `translate`, désassemblage logique : PMMU 030 seulement. | Vues 040 (URP/SRP/TC/ITTx/DTTx, deux ATC) ; `MMU::peek` existe déjà pour le 040 (`MMU/MMU.h:110-116`). | `src/core/Cpu68k.cpp:1275-1285,2461-2505` |
| Frontaux | GUI, headless, libretro, web, Android connaissent `falcon` + `--fpu`. | Une option « carte » (none/ab040/ct60/générique) à propager dans 5 frontaux et `neost.cfg`. | `src/headless/main_headless.cpp:2524-2535` ; `TODO.md:821` |
| TOS | TOS 4.0x non patché. | Soit EmuTOS etos512k (libre, CPU nu + TT-RAM, § 2.2), soit patches à la Hatari (§ 4.1, D, non fidèle), soit la flash CT60 TOS construite par `gentos` depuis le TOS 4.04 de l'utilisateur (§ 2.1). | — |

## 7. Synthèse

### 7.1 Ce qui est établi (avec source)

- Moira sait déjà faire un **68040** fonctionnel : MMU 040 complète, FPU 040 qui trappe comme
  le silicium (vecteur 11, trame `$2`, état UNIMP pour le FPSP), MOVE16, MOVEC 040, PFLUSH,
  PTEST ; pas de caches 040, pas de cycle exact, pas de vecteur 55, pas de bits de
  continuation de l'access error (§ 5.b, code + [B] M68040UM).
- Moira **n'a pas de 68060** ; aucun émulateur lu n'a de 060 hors WinUAE/Hatari (§ 4).
- Aucun émulateur ne modélise une **CT60** ou une **AB040** ; Hatari patche TOS 4.0x en
  ROM pour un CPU nu + TT-RAM (§ 4.1).
- La **CT60/CT63** est documentée par son concepteur [B] (plan mémoire, registres, schéma,
  une capture [A]), son firmware est sous LGPL/GPL, mais l'image flash contient TOS 4.04 :
  **média privé** ; les sources des CPLD ne sont **pas publiées** (§ 1, § 2.1, § 3.2).
- L'**AB040** n'a **aucune** documentation technique publique : tout est [E] (§ 1).
- EmuTOS etos512k tourne sur 040/060 nus avec RAM rapide à `$01000000`, sans FPSP/060SP,
  MOVEP seul émulé (§ 2.2). Les paquets Motorola FPSP040/060SP sont publiés sous une
  licence permissive avec notice (§ 2.4).
- 040 et 060 n'ont **pas de dimensionnement dynamique du bus** ([B] UM § 7.2) : la
  conversion 32 → 16 bits appartient à la logique de la carte.

### 7.2 Scénarios — lots ordonnés (effort relatif = estimation, pas une mesure)

**(i) « Falcon + 68040 générique » à la Hatari**

1. Profil « carte » dans `Machine`/`Cpu68k` : `setModel(M68040)`, FPU interne, `SAVE_REGS`,
   `dsack()` = 32 bits partout ; remplacer les 15 tests `== M68030` par des prédicats
   (`cpuIs030Plus`, `has040Mmu`). Effort **moyen**.
2. Plan mémoire « Falcon 32 bits » : `addressMask`/`normalizeAddress` du TT réutilisés,
   TT-RAM ouverte au Falcon (65 tests `== MachineType::Tt` à passer en capacités). **Moyen.**
3. Horloge : `cpuMul` = 4 (32 MHz) tient dans le décalage actuel ; un 040 à 25 MHz non
   (division). **Faible** à 32 MHz.
4. Bus vers la carte mère : réutiliser `bus030Cycle` comme approximation [F]. **Faible**.
5. ROM : EmuTOS etos512k (libre) en premier ; TOS 4.04 + patches Hatari en option (D,
   déclaré non fidèle). **Faible** (EmuTOS) / **moyen** (porter 27 patches par version).
6. États sauvegardés : MMU040, `fpu.unimp`, CPU model (nouvelle version d'état).
   **Faible-moyen**.
7. Débogueur et frontaux (vues 040, option dans 5 frontaux). **Moyen**.
8. Tests : `RandomUAE --cpu 68040` dans `run_moira_runner.sh`, cputest WinUAE (D), FPSP040 en
   AUTO + programme FP. **Moyen**.

Bloquants : aucun média propriétaire (EmuTOS suffit). Risques : 040 non cycle-exact (les démos
Falcon calées sur le 030 changent), caches absents (défauts de cohérence invisibles),
continuation d'access error absente (MiNT avec mémoire protégée).

**(ii) Afterburner040 fidèle**

Pré-requis : (i). Puis : plan mémoire réel de la FastRAM (**introuvable**), registres et
horloges (**introuvables**), pilotes AB40_*.PRG (binaires, à désassembler : [C] au mieux),
030 neutralisé et fils sur U62/U63/U67/U68 (effets sur le bus non documentés). **Bloqué par
des documents introuvables** ; effort **fort** pour un résultat qui resterait [E]/[F].
Non recommandé tant qu'un manuel, un schéma ou un relevé de carte n'est pas trouvé.

**(iii) CT60 (CT63) fidèle**

1. Lots de (iv) (060 dans Moira). **Fort** (le plus gros lot).
2. Plan 32 bits CT60 [B R1] : ST-RAM/carte mère `$00xxxxxx` + image `$FFxxxxxx`, flash 1 Mio
   en `$00E00000` à la place de la ROM, SDRAM `$01000000-$20FFFFFF`, E/S `$F0000000+` (I2C SPD,
   thermique, SDCNF, IVR/IDESWA, SLP `$FA800000`), bus error ailleurs selon R2. **Moyen**.
3. Flash 29F800 : lecture, programmation par ALTERNATE SPACE #3 (protocole AMD de la puce :
   fiche 29F800 à rapatrier, [B] manquant), paramètres en flash. **Moyen**.
4. SPD de la SDRAM (EEPROM I2C bit-bang) pour que CT60 TOS trouve la taille. **Faible-moyen**.
5. Bascule 030/060 (interrupteur), reset en 030, 68882 seulement en 030. **Faible**.
6. Bus vers la carte mère : 2 cycles AS par long en zone 16 bits [B R7b], fenêtre de 6 CLK
   [B R1], prise du bus au reset [A R7a] ; nombre d'horloges [F] (CPLD non publiés) → lire
   `Stram16.gif` et les chronogrammes. **Moyen**, précision limitée.
7. Horloge 66/95/100 MHz : rapport non puissance de 2 dans `busOfClock`. **Moyen**
   (chemin chaud).
8. ROM : CT60 TOS construit par `gentos` depuis le TOS 4.04 de l'utilisateur (**média
   privé**) ; contrôle par cookies `CT60`, `_CPU`=60, `_FRB`, XBIOS `$C60A-$C60D`. **Faible**
   une fois 1-7 faits.
9. Options CTPCI (PLX 9054, PCI), SuperVidel (`sv_xbios.bin` binaire, doc partielle) : **fort**,
   à reporter.

Bloquants : TOS 4.04 (privé, déjà requis pour le Falcon) ; sources ABEL/VHDL des CPLD
(jamais publiées) pour le timing ; fiche 29F800. Risque : CT60 TOS active copyback + 060SP +
PMMU ; sans caches émulés, les bogues de cohérence réels (DMA, blitter, DSP) seront masqués.

**(iv) « Falcon + 68060 générique »**

1. Moira : `CPUModel::M68060` (+ LC/EC), masques `AV`, table d'opcodes (vecteur 61 pour
   MOVEP, CAS2, CHK2/CMP2, MUL/DIV 64 bits, CAS désaligné ; PTEST et MMUSR illégaux ; PLPA,
   LPSTOP), MOVEC (PCR, BUSCR, TCR ; sans MSP ni MMUSR ni CAAR), pile superviseur unique, CACR
   060, FPU 060 (liste Table 6-11, FINT/FINTRZ câblées, FTRAPcc/FDBcc/FScc trappées,
   vecteur 60, FSAVE 060), trame d'access error `$4` avec FSLW, MMU 060 (proche du 040 + TCR,
   sans PTEST). **Fort.** À proposer à l'amont (Moira) plutôt qu'en patch local
   (`docs/CPU_SWAP_GATE.md` : chaque patch y laisse une ligne).
2. Lots 1-8 de (i) avec le modèle 060. **Moyen**.
3. ROM : etos512k ; sans 060SP, tout CAS2/CHK2/64 bits/FP transcendante fait paniquer EmuTOS
   (§ 2.2) : charger `060sp.prg` de FreeMiNT en AUTO, ou proposer à EmuTOS d'embarquer le
   060SP (licence permissive). **Faible** (AUTO) / **moyen** (EmuTOS).
4. Tests : itest/ftest Motorola sous le 060SP [B pour le contrat], cputest WinUAE 060 (D).
   **Moyen**.

### 7.3 Recommandation (estimation de l'auteur)

1. **D'abord (i) avec EmuTOS** : le 040 existe déjà dans Moira ; le travail est dans NeoST
   (prédicats CPU, plan mémoire 32 bits du Falcon, TT-RAM ouverte au Falcon, état). Ce lot
   est aussi le socle de (iii) et (iv), et il n'exige aucun média nouveau.
2. **Puis (iv) dans Moira, en amont** (PR à Dirk Hoffmann, sans mention de Claude :
   mémoire « pas de mention de Claude chez les autres »), validé par itest/ftest et cputest.
3. **Puis (iii) CT60**, seule carte documentée [B] : registres et flash d'abord, timing de
   bus en [F] déclaré.
4. **(ii) AB040 : ne pas commencer** sans document primaire.

### 7.4 Ce qui n'a pas pu être vérifié

- AB040 : concepteur, adresse physique de la FastRAM, registres, horloges exactes, taille max,
  nombre d'exemplaires ; contenu des pilotes AB40_*.PRG.
- Nombre de CT60/CT63/CT60e produits ; spécification du CT60e.
- Contradictions internes Czuba : EEDA `$F0000000` vs `$F0800000` ; IDE secondaire CTPCI
  `$FCF00000` vs `$FEF00000` ; watchdog 32 vs 64 µs ; capteur thermique « absent » du CT63
  mais dessiné sur R6 ; DDR SuperVidel `$30000000` (R2) vs `$A8000000` (Linux).
- Séquence exacte d'arbitrage BR/BG/BGACK (une seule capture lue, par l'agent) ; schémas CT60
  haute résolution et autres chronogrammes non lus.
- Origine du code `'TREE'`/`'KEEP'` injecté par Hatari à `$E7B000`.
- URL NXP (refus des clients non navigateurs) ; « P1.01 » du 060SP ([E]).
- Comportement de MAME 040 sur les FP non implémentées : déduit de la lecture, non exécuté.
- Aucun programme n'a été exécuté ; aucune mesure ; aucun build (consigne).
