# Inventaire de la chasse aux étalons Atari, 2026-12-10

Racine : le dossier de travail de la session (non versionné), un dossier par item. Les fichiers
téléchargés sont des **données non fiables**. Aucun n'a été exécuté, ouvert par un interpréteur
ni extrait : les archives ont seulement été listées (`unzip -l`/`-v`). Les textes d'archives cités
plus bas ont été lus en ligne sur discmaster.textfiles.com, pas dans les copies locales.
Sources publiques seulement, sans compte ni connexion. Les pages atari-forum ont été lues en
invité avec `scrapling extract fetch --solve-cloudflare`.

Fait commun à atari-forum : un invité voit le texte des messages, mais pas les pièces jointes.
Le forum affiche alors « You do not have the required permissions to view the files attached
to this post. », sans nom de fichier ni `file.php?id=`. Les identifiants de pièces jointes sont
donc **inconnus**, et il faut aller les chercher connecté à partir des numéros de message
ci-dessous. Une pièce jointe connue (`file.php?id=48852`) a été essayée en invité : elle répond
« You are not authorised to download this attachment. ». La même règle valait déjà en 2013 : les
captures Wayback de 2013-2014 du fil t=24862 cachent elles aussi les pièces jointes. Le CDX de
Wayback ne garde que six `download/file.php?id=` non HTML (19599, 19629, 23132, 23287, 23399,
44083), et aucun ne correspond à ces fils.

## Synthèse

| # | Item | Statut |
|---|---|---|
| 1 | HWTST (ljbk) | **Derrière connexion** (binaires). Résultats des machines réelles obtenus (texte) |
| 2 | Hardscroll 4 px de ljbk | **Derrière connexion** (binaires). Comptes rendus des STF réels obtenus (texte) |
| 3 | NemBench 2.1 | **Obtenu** : auteur identifié (Douglas Little, Black Scorpion Software, avec Titan Designs) |
| 4 | CoreMark 68k (C. Zietz) | **Obtenu** (binaire, page Results, licence) |
| 5 | Page OSSC overscan | **Obtenu** (HTML, code, 8 PNG). Auteur probable : Anders Eriksson |
| 6 | Volume YM de gwEm (Alive 9) | **Obtenu** (texte de l'article, 16 niveaux) |
| 7 | GemBench 6 | **Obtenu** (GB6.08 b31 + GB4.03, page de l'éditeur, licence) |
| 8 | Autres tests de Cyprian / Steem SSE | Textes et résultats obtenus. **Binaires derrière connexion**. Aucun test dans le paquet Steem SSE |

---

## 1. HWTST de ljbk (Paulo Simoes) — binaires derrière connexion

**Auteur** : ljbk = Paulo Simoes (il signe « Paulo » dans ses messages).
**Licence** : aucune déclaration de licence ou de diffusion dans les fils.

**URL essayées**
- `https://www.atari-forum.com/viewtopic.php?t=24862` et `&start=25` : texte lisible, pièces jointes cachées.
- `https://www.atari-forum.com/viewtopic.php?t=24853` et `&start=25` : même chose.
- Wayback : API `archive.org/wayback/available` ; CDX `viewtopic.php?t=24862` (captures de
  2024-05-05 et 2025-01-23) et `viewtopic.php?f=15&t=24862` (captures de 2013-07-29,
  2013-09-26, 2014-04-07, 2014-09-14, 2014-09-15). Les trois premières ont été récupérées : les
  pièces jointes y sont cachées. CDX `download/file.php?id=*` non HTML : rien d'utile.
- Recherche web sur `HWTST002.PRG` / `HWTST003.PRG` / `HWTST004.PRG` : rien.
- `gh search code "HWTST"` : rien d'Atari. Le dépôt the-st (lecture seule) et
  `extern/hatari` local : rien. discmaster.textfiles.com (`search?q=hwtst`) : 0 résultat.
- Archives de la liste hatari-devel : la recherche mail-archive.com sur
  `hatari-devel@lists.tuxfamily.org` rend 404 (liste non indexée là).

**À récupérer à la main, connecté** (fil t=24862 « Test your CPU speed (and Sound DMA speed) »,
sauf mention contraire) :

| Message | Date | Contenu annoncé par le texte |
|---|---|---|
| p=229120 (1er message, édité) | 2013-04-02 | `HWTST002.PRG`. Le PS annonce la version 003 : la pièce jointe a peut-être été remplacée |
| p=229221 | 2013-04-03 | « Version 2A » (correction du test DMA au-dessus du STE) |
| p=229264 | 2013-04-04 | « version 003 » (NTSC et mono) |
| p=229310 | 2013-04-04 | « the now available version 004 » (précision accrue). C'est probablement la dernière |
| t=24853 p=229009 | 2013-03-31 | Photo du quartz vidéo 32,02840 MHz de son 1040 STF |
| t=24853 p=229063 | 2013-04-01 | Premier programme d'horloge CPU (boucle de 24 cycles). Steem SSE l'appelle `cpuclk2` |
| t=24853 p=229069 | 2013-04-01 | Nouvelle version, deux méthodes |
| t=24853 p=229092 | 2013-04-01 | « last version of this HW test program » (VBL, MFP, TIME_LP, son DMA) |

**Résultats sur machines réelles** — [A] tiers, texte des messages, enregistré dans
`01_hwtst/atari-forum_t24862_p{1,2}_posts.txt` et `01_hwtst/atari-forum_t24853_p{1,2}_posts.txt`.
Format : VBL CYCLES / MFP_VBL / MFPCALC / TIME_LP / SOUND DMA.

| Message | Machine | Valeurs |
|---|---|---|
| p=229120 ljbk | 1040 STF, TOS 1.0 UK, quartz 32,02840 MHz | Mono 112220 / 8006438 / 8006434 / — ; NTSC 133604 / 8006742 / 8006434 ; PAL 160244 / 8006935 / 8006324 / 8006434 ; pas de son DMA |
| p=229120 (npomarede) | 520 STF, TOS 1.0 FR | 160244 / 8010583 ou 8010713 / 800997 [sic] ou 8010101 / 8010145 ou 8010170 |
| p=229160 wietze | Mega ST 1, TOS 1.02 | 160244 / 8010322 / 8009710 / 8009801 |
| p=229160 wietze | 1040 STF, TOS 1.00 | 160244 / 8010453 / 8009841 / 8009973 |
| p=229306 DarkLord | Mega ST4, 8 MHz, NTSC | 133604 / 8010295 / 8010295 / 8009850 |
| p=229306 DarkLord | Falcon TOS 4.04 **modifié à 95 MHz** | TIME_LP 9874751 ; SOUND DMA 49172 (pas une machine de série) |
| p=229358 Jungsi | 1040 STE 4 Mo | 160258 / 8020732 / 8020732 / 8020811 / **50065** |
| p=229457 devo | 520 STE, TOS 1.06, mono PAL | 112228 / 8020835 / 8021079 / 8021032 / **50066** |
| p=229459 wietze | 520 STE, TOS 1.06 | 160244 / 8020632 / 8020020 / 8020246 / **50065** |
| p=230898 Cyprian | STE, passes 1 et 2 | 160256 / 8020978 / 8020978 / 8021032 et 8021057 / **50068**, **50067** |
| p=230898 Cyprian | Mega STE, passes 1 et 2 | 160256 / 8020978 / 8020978 / 8021155 et 8021180 / **50065**, **50067** |
| t=24853 p=230828 Cyprian | Mega STE (2 passes), 1040 STE (version antérieure) | 160244 / 8021025 / 8020413 / 8020541 et 8020566 / **50067**, **50068** ; STE : 160244 / 8020894 / 8020282 / 8020467 / **50067** |
| p=237860 bullis1 | Mega STE **NTSC**, 6 passes (8 et 16 MHz, cache on/off) | 8 MHz sans cache : 133606 / 8053933 / 8053933 / 8054038 / **50066-50067** |
| p=240430 AtariZoll | Mega STE PAL, TOS 2.06 | 8 MHz : 160268 / 8020763 / 8021252 / 8020344 / **50065** ; 16 MHz : 50067 |

Précision déclarée par l'auteur (p=229528, [E] auto-déclaré) : VBL ±2 cycles, MFP_VBL ±250 Hz,
TIME_LP ±40 Hz, son DMA ±4 Hz. Ces relevés nuancent la note du rapport (« 50 067 Hz sur un
1040 STE et 50 067 à 50 068 Hz sur un Mega STE ») : Cyprian lui-même relève aussi 50065 sur
son Mega STE (p=230898), et sur sept STE/Mega STE de six membres le son DMA s'étale de
50065 à 50068 Hz, dans la marge de ±4 Hz annoncée.

## 2. Hardscroll 4 px de ljbk — binaires derrière connexion

**Fil** : t=24855 « horizontal scrolling on ST » (pages `start=75` à `start=250`), textes
enregistrés dans `02_ljbk_hardscroll/atari-forum_t24855_start{75,125,150,175,200,225}_posts.txt`.
**Auteur** : ljbk (Paulo Simoes). **Licence** : aucune déclaration.

**URL essayées** : les pages du fil (lisibles, pièces jointes cachées), recherche web
`beeshft OR beemove0 OR toshift.prg` (seulement le fil), discmaster (`beeshft` : 0), GitHub,
the-st, `extern/hatari`. Wayback : les captures du fil ne montreraient pas les pièces jointes,
comme pour l'item 1. Le CDX `f=16&t=24855` n'a rien rendu d'utile.

**À récupérer à la main, connecté** :

| Message | Date | Pièce jointe annoncée |
|---|---|---|
| p=233392 | 2013-06-28 | Programme « TOS shifting » d'origine, le premier `4bit.prg` |
| p=233406 | 2013-06-28 | Variante « V05 » (second changement retardé de 20 cycles) |
| p=235023 | 2013-07-27 | Premier exemple « shifting + sync scroll » |
| p=235571 | 2013-08-06 | Détecteur des 4 wakestates (`WAKE_UP.TOS`) |
| p=235590 | 2013-08-06 | « updated 4bit shifting bees » : `beeshft0.prg` |
| p=235779 | 2013-08-09 | Zip de test des longueurs de ligne, pour Dio |
| p=235815 | 2013-08-10 | Données de comportement de son STF (pour Hatari et Steem) |
| p=235998 | 2013-08-12 | `beemove0.prg` |
| p=236038 | 2013-08-12 | Zip : `beeshft1.prg`, l'image et la nouvelle table de sync scroll |
| p=236047 | 2013-08-12 | `beeshft2.prg` (programme seul, LO/HI/LO) |
| p=236067 | 2013-08-13 | Zip du test de la « dernière écriture palette visible » (bogues d'émulateurs) |
| **p=236184** | 2013-08-15 | **Lot final** : `TOSHIFT.PRG`, `BEEMOVE0.PRG`, `BEESHFT1.PRG`, `BEESHFT2.PRG`, `BEESHFT3.PRG`. Tous affichent la WS détectée. **À prendre en priorité** |
| p=236216 | 2013-08-15 | Démo de scroll 4 px (fichier remplacé après un bogue) |

**Comptes rendus sur STF réels** ([A] tiers, texte) :
- **ljbk**, 1040 STF rév. C. Avec `4bit.prg` : -1 = bureau vert (pas de décalage), -2 = bleu
  (4 px), -3 = gris (8 px), -4 = rouge (12 px). Le message p=236038 décrit le « WS2 à bandes » :
  2 = bureau vert décalé de 4 px au lieu de bleu, 3 et 4 = bandes de 16 px alternées avec la
  couleur de bordure. Dans cet état, les points parasites de Spectrum 512 apparaissent. En WS3
  (p=236067), LO/MD/LO donne des bandes sans les points de Spectrum : beeshft1 échoue,
  beeshft2 réussit. Le bilan de p=236082 et p=236184 : « will not work correctly for WS1 as the
  -4 shift can not be reached ».
- **npomarede** (520 STF FR), p=236046 : en WS2, « both beeshft0 and beesft1 worked : correct
  display with all 4 horizontal scrolling ». En WS2 à colonnes alternées, beemove0 donne 0
  correct, -4 plans décalés, -8 et -12 corrects mais alternés. En p=236052, WS1 :
  « -4 is not correct for any test program, whether interleaved or not ». En p=236097, en WS2
  normal, beeshft2 échoue (un cas à plans décalés, deux à colonnes alternées).

## 3. NemBench 2.1 — obtenu

**Auteur** : **Douglas Little** (« Doug @ BSS », Black Scorpion Software), et non un
« TITAN » inconnu. Le doc `NEMBENCH.TXT` est signé « Doug @ BSS ». Le doc DOIT F030
(mikrosk/doitarchive `doitf030/0b0601.htm`) dit « DSPBench und NemBench, aus dem Nemesis
Paket ». Le « TITAN » de CENTEK désigne Titan Designs, qui diffusait Nemesis et Afterburner040.
La page de l'auteur (`FILES.HTM` du miroir) relie « Titan Designs », « Titan ~ BSS » et
« Black Scorpion ».

**Licence / diffusion** : aucune licence. L'en-tête de `M68040TK.TXT` dit « MC68040 ToolKit -
copyright (c) 1996-7 Douglas Little ». La page « Doug's Downloadables » (1997) l'offrait au
téléchargement : « The files listed on this page are either products of Black Scorpion Software
or independant releases (developed or ported) by Douglas Little. » Il s'agit donc d'un
**freeware diffusé par l'auteur, sans licence écrite**. Le programme figure aussi dans des
bibliothèques PD (Floppyshop) et dans l'archive Fujiology. Le versionner demande l'accord de
D. Little.

**URL essayées** : recherche web (fils seulement) ; umich `Utilities/Benchmark` et `Falcon/0index`
(absent) ; funet `0index.ALL` (absent) ; lip6 `0all.txt.gz` et `Index.all.txt` (absent) ; API
demozoo et pouet (rien) ; `gh search code` (seulement mikrosk/doitarchive) ;
**discmaster.textfiles.com `search?q=nembench`** : trouvé.

**URL qui a marché** (miroirs de CD-ROM sur discmaster) :
- `https://discmaster.textfiles.com/file/28446/STraTOS%201%20-%201997%20April%20%26%20May.iso/CD01/INTERNET/SITES/LITTLE/TOOLKIT.ZIP`.
  C'est le miroir du site de Doug Little sur le CD STraTOS 1 (1997).
- `https://discmaster.textfiles.com/file/12732/fujiology_archive_v1_0.iso/%21FALCON/%21BONUS/UTILITY/TK505.ZIP`
- `https://discmaster.textfiles.com/file/28446/STraTOS%201%20-%201997%20April%20%26%20May.iso/CD01/INTERNET/SITES/RAND/NEMBENCH.ZIP`
  (v1.0, 1996-11-04)
- `https://discmaster.textfiles.com/file/14124/MUCS2000.iso/centek/tools/nembench.prg` et `.out`
  (copie de CENTEK)

Chaque fichier a sa `*.source_url.txt` à côté.

| Fichier (`03_nembench/`) | Taille | SHA-256 |
|---|---|---|
| `stratos1997_LITTLE_TOOLKIT.ZIP` (ToolKit v4.09, 1997-02-02) | 332252 | `6fbf76b834760d6a0b9fffa76f7f020f641555a1659c83fc7d8b920355a565a6` |
| `fujiology_TK505.ZIP` (ToolKit 5.05, 1997-07-17) | 142491 | `26728a6db0dc6412f676f428a3a4219dc348fc2a8b8e546cbbab18e3ea4e9913` |
| `stratos1997_RAND_NEMBENCH_v1.0.ZIP` | 7449 | `fa637409d6c0cec07752102aeffd09766af3b33b733f1c0f605b309c6788daf2` |
| `mucs2000_centek_tools_nembench.prg` (v2.1, autre build) | 10596 | `aeda6b0932becd2803a6d550fcd8a1a5e623ffe0be3687eafe9749bff0632091` |
| `mucs2000_centek_tools_nembench.out` (relevé CENTEK, binaire) | 8192 | `c6a3ed25828041ea47061207d5432f715d1e1668dab2198e716aea41537375a6` |
| `stratos1997_LITTLE_FILES.HTM` (page « Doug's Downloadables ») | 4312 | `b31412fbe93e80653975b5c58d2cfafb7f613f61146e72b09f870f8476a0c8b2` |
| `stratos1997_LITTLE_TOOLKIT.TXT` (journal des versions du ToolKit) | 10870 | `b850d421afda065ae8f655a5095555275776fd269d5e8269ef0570fdbefe491f` |
| `TK505_NEMBENCH.TXT` (doc NemBench) | 2305 | `727a943635dd68a96fcecbe4c653579f786e3e56dcf74c0a2fff09d6c80ee4ad` |
| `TOOLKIT_TOOLS_PROFILER_NEMBENCH.OUT.txt` (sortie de Doug, machine accélérée) | 1305 | `6ec2c03e83d42fdd98d0c57b514080067435780fe8b6ddb58cf42d896b8e0324` |
| `atari-forum_p212023_posts.txt`, `_t17970_posts.txt`, `_p463354_posts.txt` | — | relevés publiés |

**Contenu utile des archives** (`unzip -v`) :
- `TOOLKIT.ZIP` : `TOOLS/PROFILER/NEMBENCH.PRG` 10596 o, 1996-12-21, CRC `fe66569a` ;
  `DSPBENCH.PRG` 10799 o, CRC `e252f52f` ; `NEMBENCH.TXT`, `DSPBENCH.TXT` ; `NEMBENCH.OUT`. Le
  reste, 76 fichiers, est le pilote Afterburner040.
- `TK505.ZIP` : `TK505/UTILS/PROFILER/NEMBENCH.PRG`, même CRC `fe66569a`, donc le même binaire.
  On y trouve aussi `TK505/TESTS/NEMESIS/*.NEM` et `*.TST`, à identifier.
- `NEMBENCH.ZIP` : `NEMBENCH.PRG` v1.0, 10982 o, CRC `9058f37d` ; `DSPBENCH.PRG`, CRC `e252f52f`.
- La version, lue côté serveur dans la vue texte de discmaster, est « NemBench v2.1 - precision
  CPU/FPU profiler. » dans TOOLKIT, TK408, TK505, TK507 et MUCS2000, et « v1.0 » dans RAND et
  Floppyshop f-6022. Le build MUCS2000 diffère (CRC `53eee7f8`, segment texte de 9262 o).
  **Le binaire de référence à retenir est `fe66569a`.**

**Ce que dit le doc** (`NEMBENCH.TXT`) : « NemBench produces a base comparison with a stock
Falcon030 », « Use ST-high resolution monochrome (640x400x2) », « MByte/sec … true megabyte
(1024x1024) ». Les pourcentages comparent donc à un Falcon de série mesuré par l'auteur, une
référence [A] intégrée au binaire. Sur le Falcon de série de Xerus (p=212022), on lit en effet
~100-103 % en 2 couleurs et ~77 % en True Color.

**Relevés publiés** ([A] tiers) : Falcon de série de Xerus, p=212022 (5,475/6,660/3,336 Mo/s en
2C, 4,113/4,983/2,501 en TC) ; TT de dexterslab, t=17970 p=155683, et de lp et Moulinaie,
p=211597/211677 (ST-RAM 7,867/7,867/3,947) ; TT de Cyprian, p=211580 ; tableau de Cyprian,
p=463169 (2024). Le « Falcon 030/16 5.345/6.488 » de ce tableau est le relevé de qq1975b, p=234074,
fait **avec une carte Magnum** : l'image de ce relevé, `Falcon 030 Magnum.jpg`, est derrière
connexion.

## 4. CoreMark 68k de Christian Zietz — obtenu

**URL qui a marché** : `gh api repos/czietz/coremark/releases`, puis
`https://github.com/czietz/coremark/releases/download/atari_port/coremark-68k.zip` (release
`atari_port`, publiée le 2020-04-30, « Atari TOS port compiled with gcc, incl. files needed to
run this from the Desktop. ») ; wiki cloné depuis `https://github.com/czietz/coremark.wiki.git`.

| Fichier (`04_coremark/`) | Taille | SHA-256 |
|---|---|---|
| `coremark-68k.zip` | 22364 | `5190fb27d98c1b43a9448046009218c8ff5ad7d154109e47e1c518d3fc5a86c7` |
| `wiki/Results.md` (tête du wiki `d9272daf`, 2026-07-19) | 7285 | `4c4365744f25d58628df8169183d48b65b0006818a6f0ab9eb9e2ce438fe56d5` |
| `wiki/Home.md` | 72 | `b0db9149ae8a6dac665208dadcac3c87910fbf4ca4a3d282fea9d70efdc29502` |
| `LICENSE.md_from_repo` (master `b5468021…`) | 18582 | `9577b9c846f61fd69a0d8ac965998c6450c7d8969f71f0bb4a931b91aebad28a` |
| `README_head.md` | 1856 | `3eb3d17de5fcfd5d5cde8f4ede7569f36237ddfa5c52a06d037a6440d7118b20` |

**Contenu** : `!RUNME.TOS` (18392 o, daté de 1990 : lanceur d'origine non identifiée),
`AUTOEXEC.BAT` (108 o), `COREMARK.TOS` (21361 o, 2019-02-21).

**Licence** : GitHub rend « Other (NOASSERTION) » parce que `LICENSE.md` empile deux textes.
Le premier est le « COREMARK® ACCEPTABLE USE AGREEMENT » de l'EEMBC, qui porte sur la marque
(« Licensor offers benchmarking software (“Software”) pursuant to an open source license ») ;
le second est **Apache License 2.0**. Les fichiers du portage (`atari/core_portme.c`) portent
l'en-tête « Copyright 2018 Embedded Microprocessor Benchmark Consortium (EEMBC) Licensed under
the Apache License, Version 2.0 ». Le binaire est donc redistribuable sous Apache-2.0 avec
mention. L'accord de marque interdit d'appeler « CoreMark » un score issu d'une copie modifiée.
`!RUNME.TOS` est un tiers dont la licence est inconnue.

**Auteur du portage** : Christian Zietz (commits `9f1275de` et `89419eed` de 2019, `363c448e`
de 2021).

**Lignes de machines de série** ([A] tiers, wiki `Results.md`) : ST / Mega ST / Mega STE à 8 MHz
**1.92** ; Mega STE 16 MHz sans cache 2.12, avec cache 3.62 ; Falcon 8 MHz 16 couleurs 3.17 ;
Falcon 16 MHz True Color 5.38 ; Falcon 16 MHz ST haute 6.49 ; « TT, 68030 running at 16 MHz »
7.80 (ajout de 2026-07-19 : « TT without daughter board ») ; « TT, ran from ST-RAM » 8.70. Les
messages sources sont sur forum.atari-home.de (`topic,15024.msg237339` et suivants).

## 5. Page OSSC des bordures d'overscan — obtenu

**URL qui a marché** : `https://ae.dhs.nu/hatari_overscan/` (redirigée depuis l'URL sans
barre finale ; `Last-Modified` 2019-03-21 12:30:31 GMT). Les 8 PNG ont tous répondu HTTP 200,
avec `Last-Modified` du 19 août 2017. Wayback garde la page depuis 2021-02-25 et
`hatari_224.png` depuis 2022-01-02.

| Fichier (`05_ossc_overscan/`) | Taille | SHA-256 |
|---|---|---|
| `hatari_overscan.html` | 7681 | `3c4902b601ce0f37dd976921c74a55ab38cb6ab2609f2d8856bf4cf23707b342` |
| `overscan_code_snippets.s` (les 2 boucles, extraites de la page) | 732 | `936b2cebc6281bcc2bb65c39f37b13ba37982c17ce2fbac2cef2ca264a0b9c1a` |
| `stfm_ws1_230.png` | 1787 | `e1029506da5a2a6db8d0b6bb23df599a168713fe02fbc027794f9f1bb982d446` |
| `stfm_ws2_230.png` | 1786 | `75f740ef375d7e66f6c798c1c43946c7806c3eb8cc500e3607ee395df1981420` |
| `stfm_ws3_230.png` | 1785 | `a0f43329d6399e248149c6515b6ed1b698f86789b9aba69b20d9660a2f971210` |
| `stfm_ws4_230.png` | 1786 | `eb0582b5f68cac08cec481bc07c553b03b73b120853444a13edc7c913cf78913` |
| `ste_230.png` | 1786 | `ab088ea1ece087106f8bb5605852d9eb52697b05f6289203efebb6b1894246b8` |
| `ste_224.png` | 1784 | `7572c59100521c9ecf87de34cca1a5b8b9863022cb0a3bd620af9fbb841573ae` |
| `hatari_230.png` | 1785 | `8f33d45d4e650901a10fc63047af466b22e4a5ec073b4cb8a9bd1a4e0a13f129` |
| `hatari_224.png` | 1785 | `929945663aa889e7bb6ba26b6bdc88a0b3a062fc84d0cb7d5459634483e56d8d` |
| `ae.dhs.nu_root_index.html` (page d'accueil du domaine) | 3680 | `e06b9dac3d7a604a5fcd1660a1439325ebded3d36f1ae66e181b3064be4b526d` |

**Correction du rapport** : les 8 PNG **ne sont pas des captures OSSC**. Ce sont des
**illustrations dessinées** de la trame entière de 512 × 313, en couleurs conventionnelles. La
page donne la légende : « RED = no display… BLUE = Background colour, GREEN = Graphics, PURPLE =
VSYNC, YELLOW = VBLANK, CYAN = 9 scanlines… BLACK = Frame showing the normal 320x200 ST-LOW
screen ». Chacune pèse environ 1,8 Ko en PNG à palette (vérifié en regardant `stfm_ws2_230.png`).
Elles encodent les mesures au pixel près, mais ne sont pas des images du signal.

**Auteur** : la page ne le nomme pas et ne porte ni licence ni révision de carte. La racine du
domaine `https://ae.dhs.nu/` dit : « This is the homepage of Anders Eriksson », avec
`mailto:ae@dhs.nu`, et le cite comme membre de Dead Hackers Society. La page vit dans l'espace
personnel d'Anders Eriksson : l'attribution passe d'« inférence » à **« hébergée sur la page
personnelle d'Anders Eriksson »**, sans signature explicite.

**Licence** : aucune.

## 6. Loi de volume YM de gwEm (Alive 9) — obtenu

**URL qui a marché** : `https://alive.atari.org/alive9/ymvolum.php`. Le magazine complet existe
aussi en images disque (`https://alive.atari.org/stuff/Alive9disk{1,2,3}msa.zip` et
`stuff/alive9_2.zip`, listés sur `previous.php`), mais il n'a pas été téléchargé : inutile pour
le texte.

| Fichier (`06_gwem_ym_volume/`) | Taille | SHA-256 |
|---|---|---|
| `alive9_ymvolum.php.html` | 6329 | `f06d0838a13d34879debba4121dcd18940500925e399da8bf80d50f57b9b5d03` |
| `alive9_ymvolum_article.txt` (texte seul) | 2318 | `307b89019e9a5bd77b37dda86af1ecdb38de8a7f21fc52d03c8fde2e3f41a7f5` |

**Auteur** : « gwEm/Gareth Morris, Nov 2004 ». **Instrument** ([A] tiers) : « measured on my
Atari Mega2 ST and a Tektronic digital oscilloscope, taking into account the noise floor of the
YM and normalising to $F = 1 ».

| Niveau | Valeur | Niveau | Valeur |
|---|---|---|---|
| $0 | .000 | $8 | .069 |
| $1 | .005 | $9 | .095 |
| $2 | .008 | $A | .139 |
| $3 | .012 | $B | .191 |
| $4 | .018 | $C | .287 |
| $5 | .024 | $D | .407 |
| $6 | .036 | $E | .648 |
| $7 | .048 | $F | 1.00 |

L'article ajoute : « I also measured the output from a Falcon, which has slightly different
values, and if you want them then just write me an email ». Les valeurs du Falcon ne sont pas
publiées et seraient à demander à gwEm. **Licence** : aucune mention sur la page ni sur
`team.php`. Citer les valeurs, ne pas redistribuer le texte.

## 7. GemBench 6 — obtenu

**URL qui a marché** : la page `https://www.exxoshost.co.uk/atari/last/GB6/index.htm` redirige
en 301 vers `https://www.exxosforum.co.uk/atari/last/GB6/index.htm` (« The LaST upgrade - PART
10 GemBench 6 », mise à jour du 30 septembre 2022). Le lien y a été trouvé par
`https://atariuptodate.de/en/1755/gembench`. Les fichiers viennent de
`https://www.exxosforum.co.uk/atari/last/GB6/GB608B31.zip` et `…/GBNCH403E1.zip`. La page liste
aussi les builds antérieurs (`GB6B22.zip` … `GB6B30.zip`), non téléchargés. Ailleurs, umich et lip6
n'ont que GemBench 3.1, 4.01 et 4.03.

| Fichier (`07_gembench6/`) | Taille | SHA-256 |
|---|---|---|
| `GB608B31.zip` (GB 6.08 build 31, 2018-07-19) | 72792 | `a1c75dd2c25e92eef9888f3e2aae1f9d082068c2e3ff3b36276d372745683c53` |
| `GBNCH403E1.zip` (GemBench 4.03 « Registered », Ofir Gal) | 123931 | `2118e45e4f7b27a7674214fc4282dd1dec9f1b3f0037dcdaf082a1672fc41184` |
| `exxosforum_GB6_index.htm` | 10145 | `3612059ea2a4e7beaf220498304ade6e599517d61ebb650275934e68fdb60289` |
| `atariage_t286578_falcon_dram_wait_states.txt` | 6594 | `df08e52137d398c6da85fd1452b41f959e7d728bc471d0f9245a8af028de7f9f` |

**Contenu de `GB608B31.zip`** : `GB608B31.PRG` (107586 o), `GB608.RSC`, `README.txt`
(33137 o, **non ouvert**), `BIN/ALLTEST.o`. Il contient aussi **25 fichiers de référence
`SETS/*.GB6`**, d'environ 300 o chacun : `FALCON30.GB6`, `TT16MED.GB6`, `TTNOCACH.GB6`,
`MSTEB8.GB6`, `MSTEB16.GB6`, `MSTEB16C.GB6`, `STE20608.GB6`, `STE20616.GB6`, `STE20632.GB6`,
`STE20682.GB6`, `STFM1048.GB6`, `STFMT28.GB6`, `ST20616.GB6`, `CT6066.GB6`, `CT6090SV.GB6`,
`PAK020*.GB6`, `PAK030.GB6`, `VELOCE.GB6`, `STEEM8.GB6`, `STEEM32.GB6` (deux sous émulateur),
`DEFAULT.GB6`, `TEMP.GB6`, `TEST.GB6`. Ce sont probablement les relevés d'exxos sur ses
machines (« While I will provide some benchmark files of my own machines »), donc des étalons
[A] tiers pour Falcon, TT, Mega STE, STE et STFM. **À confirmer en lisant `README.txt`** dans un
environnement autorisé.

**Contenu de `GBNCH403E1.zip`** : `GEMBENCH.PRG` 4.03, `GEMBENCH.REF`, `GEMBENCH.REG` (ajouté
en 2015), `SETS/*.SET` (ADSPEED, CATTAMAR, MEDUSA…), `BIN/AUTOFPU.BIN`, `IEEE.BIN`.

**Auteurs** : Ofir Gal (GemBench 1 à 4). **exxos** (exxosforum) pour GB5 et GB6, à partir du
source donné par Ofir Gal, avec des routines de Rodolphe Pineau et de d.m.l (Douglas Little).
**Licence**, citée de la page : « GemBench is free for personal nonprofit usage only. »
L'usage local est permis ; le versionnement ne l'est pas sans accord d'exxos.

**Relevés publiés** : sur AtariAge t=286578, seulement des pourcentages (« the RAM test run at
77% the standard speed (98%) »), sur un Falcon modifié (14 Mo, cavalier U46). Aucun relevé
GB6 d'un TT de série n'a été trouvé hors des `SETS`.

## 8. Autres tests de Cyprian et tests matériels de Steem SSE

**Steem SSE 3.9.2** : la note de version (t2e.pl) remercie Cyprian à la ligne Blitter :
« Further improvements of blit mode bus arbitration… Thx Cyprian for good test programs. »
Les programmes visés sont donc les tests BLiT_H6a de mars 2017, de la même famille que ceux que
NeoST a versionnés le 2026-12-10 (`disks/etalons/cyprian/`, venus d'exxosforum t=79).

**URL qui a marché** : la recherche atari-forum en invité,
`https://www.atari-forum.com/search.php?keywords=blitter+test&author=Cyprian&sr=posts&sf=all`
(34 résultats, enregistrés dans `08_cyprian_et_autres/atari-forum_search_Cyprian_blitter_test.html`).

**À récupérer à la main, connecté** (aucune licence déclarée, sauf si Cyprian étend son accord
du 2026-12-10) :

| Message | Date | Contenu | Résultats réels publiés |
|---|---|---|---|
| t=11630 **p=96197** | 2007-07-28 | Premier test CPU/BLiTTER : MULU préchargé pendant un blit lancé par `move.b`, `asl` ou `add.w`. « works properly the only on real STE! » | Capture d'un STE réel jointe (derrière connexion) |
| t=24488 p=224344 | 2013-01-22 | « simple blitter test » : halftone vers palette, barres colorées | Image jointe |
| t=26988 p=259999 | 2014-10-14 | Test de débit HOG/BLIT ([A] texte) | **Falcon 030 16 MHz** : HOG 17,9 s, BLIT 69,7 s ; **1040 STE** : HOG 26,5 s, BLIT 58,5 s pour 52 Mo. Le fil complet est sur Google Groups pl.comp.sys.atari (`kuSUc8aS9xk`) |
| t=30908 p=313060 | 2017-03-05 | PRG et capture d'un STE réel (MULU ∥ blit) | « Steem shows two more black stripes than real hardware » |
| t=30908 p=313181 | 2017-03-06 | `BLiT_H6a.JPG` | « on the STE every BLiTTER pass starts every 130 bus cycles » |
| t=30908 p=313292 | 2017-03-07 | `BLiT_H6a4c.png` (BLIT retardé par 30 × DIVS) | « delays the BLiTTER pass by about 8.5 raster lines (about 4456 CPU cycles) » ; p=313395 : « real hardware - 1040 STE ». **La variante `4c` manque à NeoST**, qui a `4f` et `4h` |
| t=45254 **p=484606** | 2025-08-21 | `FalconBLiTTER.zip` : `BLT_HO_C.TOS`, `BLT_NH.TOS`, `BLT_NH_C.TOS`, **avec le source** | **Traces d'analyseur logique d'un Falcon réel** (redpixel, p=484654), sur des liens OneDrive publics (liste ci-dessous). ijor, p=484666 : « Blitter bus cycles take 5 clock cycles » sur Falcon. Capture `Logic_BLiTTER_HOG_Cache.png` en p=484661 |
| t=40138 **p=412763** (ijor) | 2021-02-17 | « Blitter version test » : compte les mots d'une passe non-HOG | **0040 ou 003F selon le fondeur**, une vingtaine de machines réelles. 003F : blitters SGS-Thomson C101643-011 (czietz : 1040STfm datecode 9018 ; 1040STE datecode 8942), Mega STe, Mega ST 1. 0040 : National MM9092V, IST, la plupart des STE. Hatari rend 003F ; MiST et MiSTer 0040. Textes dans `atari-forum_t40138*_posts.txt` |
| t=46862 **p=506829** (Darren Birks) | 2026-12-06 | `BLITBUG.PRG` : niveau de GPIP3 (fin de blit) avant, pendant et après un blit | **Ligne inversée sur les STE et Mega STE à GSTMCU+blitter intégré C302183-001** (DaveHarrison, czietz p=506923 sur Mega STE, neanderthal p=507017). Normale sur blitter externe. Cyprian (p=506896) : sans objet sur Falcon, où GPIP3 sert au DSP. Fil de décembre 2026, [A] tiers, **nouveau pour NeoST** |

**Traces de Falcon réel sur OneDrive** (p=484654 et suivants, liens publics non téléchargés :
OneDrive exige un navigateur, et `api.onedrive.com` répond « unauthenticated ») :
`https://1drv.ms/u/c/f3feaa7ddb6a9241/` suivi de
`Edakhs7H_iVJuuGSkJqc7n0BMncxFYTwyi8uCBGYQ2prZw?e=1fsyBX`,
`ETrpjeBqoHRAmQIzCoVRRd8BdwlIwm5oOVwS_xqguui_-A?e=u7ZoPd`,
`ETeXz6yYddBCu1vFbxw-jRkBDB2yuFWA-YaqmK-qv87vmg?e=eUAuER`,
`EVFmpPjn-b9LmQcipO2EKccB9bj4083N6TQaEVmQg1_R5A?e=MTNULW`,
`EVKQmskpVNxDpZ8wD9Jv2VABKvZYuF4ldV5QpoWuKgOUCQ?e=6cMBvG`,
`ER56TAVVZUNHrBkygw7ud8QB3mzTlrmsmY_ZW38OfX4hVg?e=N59rBU`.
Huit autres liens du même compte figurent sur la même page du fil.

**Steem SSE** : le paquet `Steem.SSE.4.2.1.Linux64.R2.zip` (SourceForge, 3116535 o, SHA-256
`c5159319d9ea8274f2c7a600dc4c95b19f65b5cec4f72d48b11944b3477e8842`) a été listé puis supprimé.
Il ne contient **aucun programme de test**, seulement `CART_IMG.PRG`, `DISK_IMG.PRG` et la démo
`STEEM421.MSA` (liste dans `08b_steemsse_421_listing/unzip_listing.txt`). Le dossier SourceForge
`Other/` ne contient que des icônes, et `Steem SSE test builds/` est vide. Les sources Steem SSE
4.2.0 du dépôt the-st ne mentionnent pas Cyprian.

---

## Liste de courses pour l'auteur (connecté sur atari-forum)

1. t=24862 : p=229310 (HWTST v004), p=229264 (v003), p=229221 (v2A), p=229120 (1er message).
   Puis t=24853 : p=229092, p=229069, p=229063, p=229009 (photo du quartz).
2. t=24855 : **p=236184** (lot final TOSHIFT, BEEMOVE0, BEESHFT1-3), p=236047 (beeshft2),
   p=236038 (beeshft1 + table), p=235998 (beemove0), p=235590 (beeshft0), p=235571 (WAKE_UP),
   p=233392 et p=233406 (4bit.prg d'origine et V05), p=236067, p=235779, p=235815.
3. t=30908 : p=313060, p=313181, p=313292 (BLiT_H6a, H6a4c) ; t=11630 p=96197 (test de 2007).
4. t=45254 p=484606 (`FalconBLiTTER.zip`, avec le source) et les traces OneDrive de p=484654.
5. t=40138 p=412763 (test de version du blitter d'ijor).
6. t=46862 p=506829 (`BLITBUG.PRG`).
7. t=24488 p=224344 (test blitter simple de 2013).
8. NemBench : rien à récupérer, le binaire est obtenu. Facultatif : l'image de p=234074
   (`Falcon 030 Magnum.jpg`, Falcon + Magnum, fil « Falcon and NemBench »).

Licences à demander avant tout versionnement : Paulo Simoes (HWTST et hardscroll) ;
Douglas Little (NemBench) ; exxos (GemBench 6, « personal nonprofit usage only ») ; Anders
Eriksson (PNG et page OSSC) ; gwEm (texte d'Alive, valeurs du Falcon) ; ijor et Darren Birks
(leurs tests) ; Cyprian (extension de son accord aux tests de 2007, 2017 et 2025).
