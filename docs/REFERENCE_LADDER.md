# Échelle des références

(c) 2026 VERHILLE Arnaud. **Contre quoi chaque verdict du harnais est-il vrai ?** Les grades
de `CLAUDE.md` qualifient une affirmation dans le code ; cette échelle qualifie le verdict
d'un test. Elle a remplacé le 2026-11-03 le couple `oracle`/`snapshot`, qui présentait un
accord avec Hatari comme un verdict de vérité.

**Un vert ne vaut que ce que vaut son échelon.** Un étalon `hatari` vert veut dire
« d'accord avec Hatari », et un `snapshot` vert veut dire « n'a pas bougé ».

Dans le code, **« [A] rapporté »** désigne une mesure sur machine réelle connue par un tiers, le plus souvent une note
d'Hatari (« verified on a real STF »). Elle passe avant une fiche qui la contredit, mais son protocole n'est pas
rejouable : la citation nomme la ligne, la révision et la machine quand la note le fait. Une phrase d'Hatari qui ne dit pas
avoir mesuré reste [D].

## Les échelons

Du plus fort au plus faible. Les chiffres sont recomptés par `tools/check_doc_claims.py`.

| `ref_kind` | Grade | Ce qu'est la référence | Pixel |
|---|---|---|---|
| `hardware` | A | Relevé sur machine réelle, propre ou publié par un tiers nommé | 0 étalons |
| `primary` | B | Attendu calculé depuis une fiche, un schéma, une netlist Atari | 0 étalons |
| `rom` | C | Verdict d'un programme ou d'une ROM Atari | 0 étalons |
| `rtl` | D | Simulation d'un RTL dérivé du silicium ou d'un schéma | 8 étalons |
| `hatari` | D | Capture de l'Hatari épinglé | 50 étalons |
| `snapshot` | aucun | Self-capture NeoST : non-régression, aucune preuve | 28 étalons |

## Les verdicts hors étalons pixel

| Verdict | Échelon | Note |
|---|---|---|
| `run_hatari_suite.py`, `buserror-*` (14) | `hardware` | [A] tiers : relevés de `tests/buserror/results` @ `f0736b24`, protocole `buserr_b.s`/`buserr_w.s`. Chaque fichier nomme sa machine : 1040 STF (Ricoh), Mega ST4 (« likely with IMP chipset »), STE TOS 1.62 4 Mo, Mega STE TOS 2.06 avec carte VME Crazy Dots, TT sous TOS 3.06, Falcon en mode compatible et en mode normal. Révision exacte des puces non consignée. TT et Falcon rejoués depuis le 2026-12-10, sous EmuTOS 512 (mode compatible : programme AUTO qui efface le bit 5 de `$FF8007`). [E] Le relevé `fal_n` vient d'un Falcon à carte Magnum ; `$FF8060-$FF8063` y sont corrigés d'après un témoignage (Hatari `95ba6079`). Le rejeu a trouvé et fait corriger un écart : octets `$FF9200-$FF9203` et `$FF9220-$FF9223` lisibles sans faute sur Falcon. |
| `run_coremark.py` (ST, Mega STE, TT et Falcon) | `hardware` | [A] tiers, scores de Christian Zietz et des contributeurs du wiki (`d9272da`), ±2 %. Les conditions du score TT de 8,70 précisent ST-RAM et cache actif. Les deux parcours du banc sous EmuTOS et TOS 3.06 UK donnent respectivement 9,982 et 8,145 it/s. TOS, placement et CACR du relevé restent inconnus. [Mesures](PERFORMANCE.md#coremark-du-tt030-en-st-ram) |
| `run_hwtst_loop.py` (Mega STE, 8 / 16 / 16 MHz + cache) | `hardware` | [A] tiers : relevés HWTST de bullis1 (Mega STE NTSC) et d'AtariZoll (Mega STE PAL, TOS 2.06), atari-forum t=24862, ±2 cycles par VBL. Juge le rapport de vitesse (2,1815 avec cache, 0,9999 sans), pas la boucle elle-même : celle d'HWTST n'est pas publiée, la sonde en reconstruit une de 22 cycles nominaux [F]. |
| `run_hwtst_loop.py`, son DMA (STE et Mega STE) | `hardware` | Le compteur de lecture DMA mono avance de 50 066,4 et 50 066,0 octets/s, sur 240 périodes du Timer A (5 s). Relevés HWTST sur sept machines, 50 065 à 50 068 Hz, précision annoncée ±4 Hz. |
| `testYmFixedVolume` (selftest) | `hardware` | Une voie à volume fixe, 16 niveaux normalisés au maximum. Relevé de gwEm sur Mega ST 2 (*Alive* 9). Écart maximal de NeoST +0,0176 de la pleine échelle au niveau 13. Le budget de régression de 0,020 est propre au banc. |
| `run_nembench.py` | `hardware` | Lecture, écriture et copie en ST-RAM, en Mio/s, mesurées par le programme de Douglas Little. Sur TT : 7,876 / 7,876 / 3,947 (référence 7,867 / 7,867 / 3,947). Sur Falcon : les rapports True Color / 2 couleurs en RGB 640 × 400 sont 0,835 / 0,792 / 0,803 ; sur la machine de Xerus il vaut 0,748 à 0,751. Le mode est relu avant le lancement. `--strict` impose le budget de 2 % choisi pour le banc. |
| `run_ossc_overscan.py` | `hardware` | Six comparaisons horizontales et cinq verticales aux relevés OSSC de DHS sur STfm WS1–4 et STE. Huit lignes à 230 ou 224 octets, deux bords graphiques, phase du motif modulo 16, coupure du fond sur STE. Deux recouvrements vérifiés en horizontal. En vertical, la cartouche marque les neuf lignes supérieures et vérifie le cadre de 285 lignes. Le bas est rapporté par DHS d’après d’autres essais ; les lignes 308 et 309 y sont une supposition, NeoST les rend noires ([B] ST-4081 f. 30). |
| `run_cyprian_blitter.py`, `BLIT_H6A`, `BLiT_H6a4f`, `BLT_STE`, `BLT_STE2` (STE, au pixel) | `hardware` | [A] tiers : photos du STE réel de Cyprian (exxosforum t=79, `BLIT_TST.zip` sha256 `d3f631d0…`). Premiers tests du blitter à cet échelon. La référence est une capture NeoST : son grade vient de l'accord mesuré avec la photo (`--photos`, 1 à 2 px ST près). Sur `BLT_STE2`, la photo départage NeoST et Hatari (139 px, `HATARI_DIVERGENCES.md`). |
| `run_cyprian_blitter.py`, `BLiT_H6a4h`, `BLiT_R1` | `hatari` | Pas d'image de machine réelle : l'image jointe de `BLiT_H6a4h` est une capture d'Hatari, celle de `BLiT_R1` une capture d'émulateur. |
| `run_hatari_suite.py`, `cycles`, `blitter`, `cpu`, `gemdos`, `serial` (MFP, MIDI, SCC) (7) | `hatari` | Aucun readme ne donne la provenance de l'attendu. |
| `run_spec512_truth.py` (13 images, ST et STE) | `rom` | De vraies images Spectrum 512 par le vrai visualiseur, contre la formule du format, sans aucun émulateur : 0 pixel faux. Juge la date des écritures palette, à 4 pixels près. |
| `run_wsdetect.py` (7 cas, ST WS1 à WS4, Mega ST, STE, Mega STE) | `rom` | Le détecteur de Troed/SYNC compose une ligne de 4 bascules et lit ce qu'elle consomme : 162, 54, 206, 204 et 180 octets, sans aucun émulateur. Juge la grille de la GLUE, les dates d'écriture et le compteur. Pas de relevé de ce disque sur machine réelle au dépôt. |
| `run_sting_boot.py` | `rom` | Le vrai pilote `ENEC.STX` charge et active le port sur la NE2000 de NeoST, sans réseau. |
| `run_megaste_diag.py` (suite Q, 12/12) | `rom` | Le diagnostic Field Service prouve le contrat attendu par le logiciel, pas le silicium. |
| `run_timing_oracle.py`, `run_megaste_bus_oracle.py` | `hatari` | |
| `run_game_replay.py` | `hatari` | Des parties jouées au joystick, mêmes masques des deux côtés, à l'image près. Hors paliers : Pillow et disques privés requis, à lancer à la main. |
| `compare_sound.py` | `hatari` | Enveloppe sonore de vrais titres, au meilleur décalage. Repérage hors paliers ; Hatari filtre son mix, seuls les ratios se comparent. Hatari se tait quand le CPU s'arrête, NeoST laisse le YM tenir ses registres (`fuzcd084`). |
| `run_gstmcu_bench.py` | `rtl` | Valide le banc contre un écran calculé, pose les références de `rtl_low_*`, contrôle la latence de DTACK par zone. |
| `run_fx68k_bench.py` (48 variantes, 37 en accord) | `rtl` | Moira nu contre fx68k, cycle bus par cycle bus. Verdicts posés dans `tests/reference/fx68k_bench.json` ; un écart localise, ne tranche pas. → [`FX68K_BENCH.md`](FX68K_BENCH.md) |
| `run_stcpu_bench.py` (48 000 lectures, 1 écart) | `rtl` | Le CPU lit le compteur vidéo, en boucle, en HBL et en VBL, sur fx68k + GSTMCU et dans NeoST. → [`STCPU_BENCH.md`](STCPU_BENCH.md) |
| `run_glue_sweep.py` (2560 impulsions à 50 Hz et autant à 60 Hz, 14 et 42 écarts inscrits) | `rtl` | Machine GLUE du STE contre le modèle GSTMCU : DE et octets, écriture par écriture. → [`GLUE_SWEEP.md`](GLUE_SWEEP.md) |
| `run_stblitter_bench.py` (78 programmes, tous en accord) | `rtl` | Blitter de NeoST contre fx68k + `stBlitter.sv`, accès, données et dates. → [`STBLITTER_BENCH.md`](STBLITTER_BENCH.md) |
| `run_mfp_iack_probe.py` | aucun | Contrôle la sonde, sans verdict matériel. |
| `neost-selftest`, `--*-selftest` | par test | `tools/classify_selftests.py` donne l'échelon que chaque test déclare dans ses commentaires, sans relire ses attendus. `[interne]` marque un contrat de NeoST, sans affirmation sur le matériel. |

## L'échelon `rtl`

Ce grade reste D : un RTL est un autre modèle, jamais validé ici sur du silicium. Il obtient
un échelon distinct parce qu'il vient d'ailleurs qu'Hatari, et certains blocs décrivent le
circuit plutôt que son comportement.

Épingles : `tools/setup_silicon_refs.sh` (fx68k `0602ee46`, MiSTery `a00deb5b`, gstmcu
`4a6db7cc`). Les citations s'écrivent `gstshifter.v:121 @ 4a6db7cc`.

| Bloc | Origine déclarée | Poids |
|---|---|---|
| `gstmcu/hdl` GLUE + MMU STE | Schémas relevés par Christian Zietz sur les ASIC | Fort ; à confronter à `ST4081S.PDF`, qui est [B] |
| `fx68k.sv` | Cœur « cycle exact » de Jorge Cwik | Fort |
| `stBlitter.sv` | Jorge Cwik | Fort |
| `gstshifter.v` | Schémas issus de rétro-ingénierie, « mostly cycle accurate » | Moyen |
| `mfp.v`, `dma.v`, `fdc1772.v` | Modèles comportementaux | **Pas l'échelon `rtl`** : un témoin de grade D ordinaire |

Ce classement « fort / moyen » repose sur ce que les auteurs déclarent, pas sur une
vérification de notre part. `[F]` Le MegaSTE et le ST n'ont aucun bloc équivalent : gstmcu
décrit le STE.

## Les documents primaires

Rapatriés et vérifiés par empreinte (`tools/setup_silicon_refs.sh`) dans `extern/datasheets`,
gitignoré car sous copyright.

| Puce | Document | Limite |
|---|---|---|
| GLUE + MMU STE | `asic/…/4081_COMBO/4081/DWG/pdf/ST4081S.PDF`, 49 p. | Le README de Zietz dit « seems to be the latest » |
| Blitter | `asic/…/4051/DWG/pdf/4051.pdf`, `4082.pdf` | Plusieurs révisions, sans repère de celle du ST |
| MFP 68901 | `MC68901_Jan84.pdf`, `MK68901.pdf` | Motorola en « Advance Information » ; Mostek est une seconde source |
| 68000 | `M68000UM_Rev8_1993.pdf` | |
| 68000, microcode | `m68k_microcode_all.txt` | Transcription tierce, pas un document Motorola. Grade D : elle donne l'ordre des accès, et fx68k en dérive, donc elle ne le confirme pas de façon indépendante |
| 68881 | `MC68881_MC68882_UM_1987.pdf` | |
| YM2149 | `YM2149_199209.pdf` | |
| WD1772 | `WD177X-00.pdf` | Scan médiocre, OCR à revérifier sur l'image |
| ACIA 6850 | `MC6850.pdf` | Copie hébergée par un tiers |
| SCC 85C30 | `Zilog_SCC_ESCC_UM.pdf`, `Zilog_PS0117.pdf` | |
| GAL du Falcon030 | `F030_GALs_Czuba.zip` | Pas un document Atari. `U44.JED` est un relevé de la puce (lu par L. Amsdon) : grade C, comme un dump de ROM, une fois décodé avec la table du GAL20V8. `U44.LCR`, les sources `U62/U63/U68.GAL` (dont les `.JED` sont assemblés) et `U67` sont des listings reconstruits par R. Czuba (1997) : grade D ; `U44.LCR` omet des négations que le relevé montre |
| Cartes ST, Mega ST, Mega STE | `Atari_520ST_Schematic_1985.pdf` (C070231), `Atari_1040ST_Schematic_RevC_C070787.pdf`, `Atari_Mega_ST_Schematic.pdf`, `Atari_Mega_STE_Schematic_Rev2_1990-04-25.pdf` | Câblage entre puces, pas leur logique ; scans à lire en image |
| Machine ST | `Atari_ST_Engineering_HW_Spec_1986-01-07.pdf`, et l'édition préliminaire de 1985 | L'intention d'Atari : la netlist et le logiciel réel l'emportent |
| Blitter | `Atari_BLiTTER_Manual_1987-06-17.pdf`, `Atari_BLiTTER_Manual_1990-01-25.pdf` | |
| DMA et ACSI | `Atari_ACSI_DMA_Integration_Guide_1991-06-28.pdf` | Côté périphérique ; la fiche du C025913 manque toujours |
| WD1772-02 | `WD1772-02_Handbook_1986/`, 25 pages | Quatre règles gênent de vrais logiciels (cf. plus bas) |
| Clavier | `HD6301_HD6303_Handbook_1989.pdf`, `Atari_IKBD_Protocol_1985-02-26.pdf` | La ROM l'emporte sur le protocole pour `$09` et `$1B` |
| Volume STE | `LMC1992_TLH10789_1994-12.pdf` | Contredit l'addendum STE sur le mixage `00` |
| Codec du Falcon | `Crystal_Audio_Databook_1994.pdf` (CS4216) | |
| Falcon, puces du TT | `Atari_Techpubs_Sparrow.zip` : VIDEL, COMBEL, SDMA, SCU, MCU, DMAC ; schémas et spécifications Sparrow et Falcon | Préliminaires : ils décrivent une intention, pas la puce livrée |
| Moniteur SM124 | `Atari_SM124_Service_Manual_MT9.pdf` | |
| Extensions | Hayes 44-012, MIDI 1.0 (96.1), Tseng ET4000, ISP1160 rév. 07, Epson FX-80, CDRWIN | Un document par famille, pas par modèle |

**Non trouvés** : logique interne du GLUE et de la MMU du ST, équations des PAL du Mega STE et du TT, schéma
du Shifter ST, fiche du contrôleur DMA C025913.

⚠ **`4118_GAME_SHIFTER` n'est pas le Shifter du ST** : le README de Zietz le donne pour le
« 68K Game Shifter », probablement celui de la console Panther. Il ne prouve rien sur le ST
sans autre source.

## Ce que le modèle confirme déjà

Modèle GSTMCU (STE, 2026-11-03) contre `kSte` et `vblankAtLine`. Cycle = tick de 32 MHz ÷ 4 − 52 :
l'origine est imposée par HSync, qui commence à −52, et toutes les autres valeurs en découlent.
Lignes = ligne depuis VSYNC − 2.
[B] Toutes ces valeurs ont été relues porte par porte sur le plan d'Atari ST-4081 rév. A (27 octobre 1988,
`ST4081S.PDF`, sha256 935c4dd9…) : feuille 26 pour HSYNC, 27 pour VSYNC, 29 pour DE et HBLANK, 30 pour la fenêtre
verticale et VBLANK (2026-12-26).

| Valeur | Modèle 50 / 60 Hz | NeoST 50 / 60 Hz |
|---|---|---|
| Cycles par ligne | 512 / 508 | 512 / 508 |
| Lignes par trame | 313 / 263 | 313 / 263 |
| HSync, relatif à la fin de ligne | −52 → −12 | −52 → −12 |
| Fin de BLANK horizontal | 28 / 24 | 28 / 24 |
| DE | 56 → 376 / 52 → 372 | 56 → 376 / 52 → 372 |
| Lignes actives | 63 → 262 / 34 → 233 | 63 → 262 / 34 → 233 |
| Lignes hors VBLANK | 25 → 307 / 16 → 257 | 25 → 307 / 16 → 257 |

Le pixel (`rtl_low_*`) : 0 pixel actif faux, au même emplacement du buffer. Bordures égales en
PAL. Les lignes sous BLANK sont noires dans le modèle et, depuis le 2026-12-26, chez NeoST : ce noir est
celui du fer ([B] C070231 f. 2). Hatari y peint la couleur 0.

⚠ Écran statique : ces étalons ne disent rien des écritures en cours de ligne. Ces lignes
comparent des modèles entre eux, pas au silicium, et NeoST a pris ces valeurs chez Hatari.

**En cours de ligne (2026-11-12)**, `tools/run_stcpu_raster.py` rejoue des cas fixes sur fx68k +
GSTMCU, verdicts dans `tests/reference/stcpu_raster_cases.json` :

- **Impulsions haute résolution** de `blankline_stop_ste` (108 → 204, STOP_MIDDLE) et
  `blankline_node_late_ste` (56 → 104), aux mêmes cycles : identiques au pixel, sauf 3 px à la
  colonne de l'écriture, où le Shifter du modèle sort du monochrome le temps de la bascule. Le
  bord de fin de STOP_MIDDLE concorde au modèle, pas aux trois pixels de plus d'Hatari. Les deux
  étalons sont montés en `rtl`, leur référence reste la capture NeoST.
- **Hardscroll « LO/MED/LO »** de Paulo Simoes (moyenne au cycle 84 pendant 8 à 20 cycles) : la
  phase du Shifter recule de D px modulo 16, plans tournés d'autant, à partir de la bascule et
  jusqu'à la fin de la trame. Toutes les lignes concordent, sauf les lignes de bascule, où le
  modèle sort des pixels moyenne résolution pendant la fenêtre. Hatari rend l'image 13 px plus à
  droite. Étalon `rtl_lomedlo`, référence simulée.

## Les règles d'arbitrage

1. **Un échelon inférieur ne l'emporte jamais sur un supérieur.** `--oracle` refuse d'écraser
   une référence `hardware`, `primary`, `rom` ou `rtl`.
2. **Hatari et un RTL en désaccord :** ne s'aligner sur aucun des deux d'emblée. Remonter à
   la netlist, à la fiche ou à une ROM. Sans source plus haute, la question porte sur :
   - un signal ou un cycle d'un bloc « fort » : le RTL prévaut, à titre provisoire ;
   - le reste : la question reste `[F]`, avec ce qui la trancherait.
3. **Une référence se déclare à son vrai échelon.** Une capture Hatari reste `hatari` même
   si tout le monde la croit juste, et un relevé tiers nomme sa source.
4. **Promouvoir un étalon** (`hatari` → `rtl`) n'efface pas l'ancienne référence : elle reste
   à côté, et l'écart est consigné dans `HATARI_DIVERGENCES.md`.

## Quand le RTL se trompe (2026-11-04)

Trois bancs ont confronté le modèle GSTMCU au logiciel réel, et deux fois le logiciel a contredit le RTL, pourtant bloc « fort » pour le GLUE :

- **Palette** : le Shifter du modèle change la couleur 4 pixels avant ce que 13 images Spectrum 512 exigent (`run_spec512_truth.py`, 0 pixel faux pour NeoST, de 10 à 1 118 selon l'image avec ce décalage).
- **`$FF820A`** : le modèle réagit 3 cycles avant la date d'Hatari. Le suivre casse DHS More or Less Zero et Double Rez Trouble.

Une explication commune reste à établir : le modèle prendrait les écritures quelques cycles trop tôt, par ses verrous transparents. **Règle** : un écart de date d'écriture contre le RTL ne se porte pas sans passer par des démos ou des images réelles. La lecture du compteur, les interruptions et la logique des fenêtres, elles, concordent et ont été portées.

## Quand une fiche lue à la lettre bloque le logiciel réel (2026-11-04)

MC6850 § Receiver Overrun p. 8-9 : « The RDRF bit remains set until the Overrun is reset ». Appliqué à la lettre, Enchanted Land, Lemmings, Dynamite Dux, Lethal Xcess et Magic Pockets restent bloqués sur leurs premiers écrans. Ces programmes tournent sur la machine réelle : ou la phrase ne dit pas ce qu'elle semble dire, ou leur overrun n'y arrive pas à ce moment. NeoST garde donc le comportement d'Hatari, marqué `⚠ [B]` dans le code, et le relevé d'un vrai 6850 tranchera. Même cas sur le WD1772, `$D8` et Super Hang-On (`src/io/Fdc.cpp`). **Règle** : une correction de fiche se joue sur les disques (A/B au pixel) avant d'être gardée. Si elle ne change aucune image, la fiche prime. Si elle en change, on regarde lesquelles.

## Sans machine réelle

Le projet n'a pas d'accès à un vrai ST. Le sommet atteignable passe donc, dans l'ordre, par :

1. **Les relevés de tiers** — déjà les bus errors, WSDETECT (Troed), HWTST et les photos des
   tests BLiTTER de Cyprian ; à chercher : notes de Steven Tattersall. Un relevé compte en `hardware` s'il nomme sa machine et son
   protocole.
2. **Les documents primaires** — ci-dessus, à lire avant le RTL.
3. **Les ROM** — TOS et diagnostics exécutés sous NeoST.
4. **Le RTL simulé** — `gstmcu/tb` fournit un banc Verilator ; fx68k a le sien depuis le
   2026-11-03 (`tools/run_fx68k_bench.py`, [`FX68K_BENCH.md`](FX68K_BENCH.md)) ; `stBlitter.sv` depuis le
   2026-11-04 (`tools/run_stblitter_bench.py`, [`STBLITTER_BENCH.md`](STBLITTER_BENCH.md)).

Ce qui exige vraiment une machine reste inscrit comme tel au `TODO.md`, statut « ⏸ matériel ».

## Recensement des grades

`python3 tools/grade_census.py --json tests/out/grade-census.json` donne les effectifs par
fichier, par composant (d’après le nom du fichier) et l’écart global au tag de référence.
`--details` affiche les lignes à relire. Le périmètre couvre les commentaires de
`src/` et `extern/moira/Moira/` en C++ et Objective-C++. [D-RTL] est compté en D.

Le contrôle rapide signale toute citation D nouvelle ou modifiée sans révision reconnue
après le marqueur (par exemple `@ f0736b24`). Il accepte les lacunes historiques identifiées
par fichier et début de citation, même après déplacement des lignes. Les hypothèses F sans
indication de mesure sont à relire manuellement. Un comptage textuel ne vérifie ni la
source ni le niveau de preuve. Pour changer la référence après revue, utiliser
`python3 tools/grade_census.py --baseline-tag 0.7.7` avec le tag souhaité.
