# Collections et communautés : d'où vient le matériel de test Atari de grade A

Recherche du 2026-12-10, sur les collections transverses (pas une puce à la fois). Grades selon
l'échelle de `CLAUDE.md` : A mesuré sur le fer, B document primaire / schéma / netlist, C ROM,
D autre émulateur ou RTL/FPGA, E affirmé, F inconnu. Statut NeoST vérifié par `grep` dans
`docs/TEST_SOFTWARE.md`, `docs/REFERENCE_LADDER.md`, `docs/STBLITTER_BENCH.md`,
`docs/STCPU_BENCH.md`, `tools/setup_silicon_refs.sh` et `TODO.md` : **intégré**, **en partie**
ou **nouveau**. Les tests BLiTTER de Cyprian sont déjà intégrés et ne sont pas repris.

## Quels programmes de test publics viennent avec photos, vidéo ou mesures d'une machine réelle (au-delà des tests BLiTTER de Cyprian) ?

### Takeaway
Les relevés de tiers déjà exploités par NeoST (bus errors d'Hatari, HWTST, WSDETECT, photos de
Cyprian) couvrent l'essentiel de ce qui est publié **avec un programme**. Trois sources nouvelles
ont un vrai relevé sur le fer et sont exploitables en headless : (1) les **captures OSSC** des
bordures d'overscan d'un STfm dans ses quatre wakestates et d'un STe (ae.dhs.nu), (2) le
**tableau CoreMark** de Christian Zietz (scores de machines réelles nommées, ST à TT et Falcon),
(3) les **relevés NemBench** de débit ST-RAM et TT-RAM sur Falcon030 et TT030 d'origine
(atari-forum). Ce sont des relevés de **performance ou de géométrie**, grossiers mais de grade A.
Ils jugent ce qu'aucun RTL ne juge : partage du bus avec la vidéo, wait states, bordures visibles.

### Carte des candidats

| # | Candidat | Ce qu'il teste | Provenance matérielle | Grade | Statut NeoST | Licence | Effort headless |
|---|---|---|---|---|---|---|---|
| 1 | Captures OSSC « visibility tests » (ae.dhs.nu) | Largeur des bordures gauche et droite en overscan 230 octets (STfm WS1-WS4, STe) et 224 octets (STe), hauteur haute et basse | STfm et STe réels à 50,03 Hz, OSSC FW 0.79, PNG par cas | **A** tiers (révisions de carte non données ; valeurs de fond « à la règle ») | **nouveau** | aucune mention ; le code d'overscan est publié dans la page, pas de binaire | moyen : réassembler la boucle publiée, compter les pixels de bordure dans la capture plein cadre |
| 2 | Tableau CoreMark de Christian Zietz | Débit global CPU + bus : wait states, partage avec la vidéo, cache du Mega STE, TT-RAM | Scores de machines nommées (ST/Mega ST/Mega STE 8 MHz 1,92 ; Mega STE 16 MHz sans cache 2,12, avec 3,62 ; Falcon 8 MHz 16 couleurs 3,17 ; Falcon 16 MHz Truecolor 5,38, ST haute 6,49 ; TT 16 MHz 7,80, depuis la ST-RAM 8,70) | **A** tiers pour les lignes de machines réelles ; **D** pour les lignes MiSTery/MiST | **nouveau** | dépôt GitHub « Other / NOASSERTION » ; binaire `coremark-68k.zip` publié en release | faible : binaire en AUTO ou par GEMDOS, lire le score ; tolérance à fixer |
| 3 | Relevés NemBench 2.1 (atari-forum, fil « Falcon's 16bit bus myth ») | Débit de lecture et d'écriture en mots longs, ST-RAM et TT-RAM | Falcon030 16 MHz 4 Mo + 68882 + carte Magnum, ST haute (qq1975b) : ST-RAM 5,345 / 6,488 Mo/s ; TT030 32 MHz (Cyprian) : ST-RAM 7,867 / 7,867, TT-RAM 12,615 / 15,772 Mo/s | **A** tiers | **nouveau** | NemBench : licence inconnue ; captures jointes réservées aux membres | moyen : trouver le binaire, lancer, lire l'écran texte |
| 4 | GemBench 6 | Pourcentages contre une machine de référence (RAM, ROM, VDI) | Relevés d'utilisateurs sur Falcon réel (ex. 98 % RAM en 1 wait state, 77 % puis +20 % après modification des wait states) | **A** tiers, mais protocole flou (fil AtariAge) | **nouveau** (cité « non essayé » au `TODO.md`) | inconnue | moyen |
| 5 | Suite `tests/` d'Hatari : `buserror` | Carte des bus errors octet et mot | Résultats par machine (1040 STF, Mega ST4, STE, Mega STE, Falcon, TT) | **A** tiers | **intégré** (`run_hatari_suite.py`, `hardware`) | GPL-2.0+ | — |
| 6 | Suite `tests/` d'Hatari : `cycles`, `cpu`, `blitter`, `screen`, `serial`, `gemdos`, `xbios`, `mem_end` | Cycles d'appariement, arithmétique 68000, combinaisons FXSR/NFSR du blitter (programme de C. Zietz), plein écran de Felix Brandt | Aucun readme ni message de commit ne cite de relevé sur le fer ; `flix_st.png`/`flix_ste.png` sont des captures d'Hatari | **D** | **intégré** pour `cycles`/`cpu`/`blitter`/`serial`/`gemdos` (`hatari`) ; `screen`, `xbios`, `mem_end` **nouveaux** pour le harnais | GPL-2.0+ (`int_test.c`) ; `flixfull.s` © Felix Brandt sans licence | faible |
| 7 | Images Pasti (`.STX`) | Lecture physique du WD1772 : secteurs faibles, tailles exotiques, dates | Images faites par l'outil d'imagerie Pasti, qui tourne « sur un Atari ST ordinaire » : chaque image enregistre ce qu'un vrai FDC a lu | **A** pour le média (pas pour le contrôleur qui le relit) | **en partie** (support STX, Dungeon Master, etc.) | outils gratuits ; une seule image distribuée par le site (Union Demo) ; jeux commerciaux non distribuables | — |
| 8 | Fils decap d'atari-forum (t=29658 Shifter, t=30241 MMU) | Recharge du Shifter, horloges MMU, décalages d'horloge | Schémas tirés du die par ijor ; traces d'analyseur logique annoncées | **B** pour les schémas relevés sur ASIC (rang « fort » de la ladder) ; A pour les traces | **en partie** (`ShifterSchemWip.zip` dans `extern/mistery/doc/`, texte lu le 2026-11-26 ; pièces jointes à rapatrier, compte requis) | aucune | élevé |
| 9 | Initiative decap du Videl (Falcon) | Videl, Combel, SDMA du Falcon | Délayage complet du Videl par un laboratoire ; Combel « entièrement tracé » (2026-10-16) ; netlist annoncée, pas publiée | **B** à venir | **nouveau** | photos de die promises au public après une avance aux développeurs libres | élevé ; à suivre |
| 10 | Cartouches de diagnostic Atari (ST, STE, Mega, TT, Falcon), kit « Test Kit AIO » | Contrat attendu des puces par Atari | ROM Atari | **C** | **en partie** (Field Service Mega STE, cartouche TT, sources Sparrow citées dans `FALCON_BRINGUP.md`) | ROM Atari, statut non libre | faible si la ROM est disponible |
| 11 | `transistorfet/68k-test-runner` | Tests d'instructions 68000 de Tom Harte rejoués sur un vrai 68000 | Matériel réel (vérificateur matériel) | A, mais une seule puce | hors périmètre (cœur) | GPL-3.0 | — |
| 12 | Articles « Overscan Techniques » (Alive, Alien et Paulo Simoes) | Bascules d'overscan, wakestates | Expériences de démomakers sur leurs ST, sans protocole publié | E à A selon le passage | **en partie** (cité dans `HATARI_DIVERGENCES.md`) | magazine diskmag | — |

### Cited Findings
- **OSSC, provenance** : « Here are some tests made with OSSC on the Atari STfm and Atari STe to determine screen size for both graphics and background. All STfm wakeup states tested. » ; « Machine 1 : Atari STfm (50.03 Hz VBL, all four wakestates tested) / Machine 2 : Atari STe (50.03 Hz VBL) / Hatari : 2017-08-13 development version » — [ae.dhs.nu/hatari_overscan](https://ae.dhs.nu/hatari_overscan)
- **OSSC, valeurs du test 1 (230 octets avec stabilisateur)** : bordure gauche graphique STfm WS1 51, WS2 48, WS3 51, WS4 49, STe 51, Hatari 48 px ; droite WS1 42, WS2 41, WS3 42, WS4 41, STe 40, Hatari 44 px ; totaux « STfm WS1 total : 51+320+42=413 pixels », WS2 409, WS3 413, WS4 410, STe 411, Hatari 412 ; fond à droite « ~51 / ~55 / ~53 / ~54 pixels (measured with ruler) » ; note « The image is shifted four pixels left compared to ST-LOW » — [ae.dhs.nu/hatari_overscan](https://ae.dhs.nu/hatari_overscan)
- **OSSC, test 2 (STe 224 octets sans stabilisateur)** : gauche STe 40 / Hatari 40, droite STe 49 / Hatari 48, « The image is shifted eight pixels right compared to ST-LOW » ; **test 3** : bordure haute 29 lignes, basse 45 lignes sur STfm et STe, fond au-dessus du graphique « 9 lines » sur STfm et STe contre « 0 lines » sur Hatari ; « Sadly the OSSC (FW 0.79) cut the image short at the bottom to only 273 lines » — [ae.dhs.nu/hatari_overscan](https://ae.dhs.nu/hatari_overscan)
- **OSSC, code et images** : la page publie la boucle d'overscan (`dcb.w 11,$4e71` / `move.b d7,$ffff8260.w` … `move.w d7,$ffff820a.w`), et huit PNG (`stfm_ws1_230.png` … `hatari_224.png`) servis par le même site (HTTP 200 vérifié) ; aucun nom d'auteur ni licence sur la page — [ae.dhs.nu/hatari_overscan](https://ae.dhs.nu/hatari_overscan)
- **CoreMark** : « These were obtained with the Atari port of CoreMark, unless noted otherwise. » ; lignes « Stock ST / MegaST / MegaSTE @ 8 MHz 1.92 », « MegaSTE @ 16 MHz No cache 2.12 », « MegaSTE @ 16 MHz Cache on 3.62 », « Falcon @ 8 MHz 16 colors 3.17 », « Falcon @ 16 MHz Truecolor 5.38 », « Falcon @ 16 MHz ST high 6.49 », « TT 68030 @ 16 MHz 7.80 », « TT 68030 Ran from ST-RAM 8.70 », et deux lignes « MiSTery FPGA core (MegaSTe) » (3,91 et 5,04) ; chaque ligne renvoie à un message de forum ou de liste, sans nom de soumetteur dans le tableau — [github.com/czietz/coremark/wiki/Results](https://github.com/czietz/coremark/wiki/Results)
- **CoreMark, licence et binaire** : l'API GitHub rend `license: Other (NOASSERTION)` pour `czietz/coremark` ; release `atari_port` du 2020-04-30, fichier `coremark-68k.zip` — [github.com/czietz/coremark](https://github.com/czietz/coremark/)
- **NemBench, Falcon** : « Plain Falcon 4MB with 68882+Magnum 8MB FastRAM (ST High video mode and NemBench 2.1). ALT key used (loaded from FDD and only Magnum drivers loaded) » (qq1975b, 11 juillet 2013) ; tableau récapitulatif « Falcon 030/16, ST-ram 5.345 6.488 », « Falcon 030/16, Magnum Fastram 5.704 6.898 », « Stacy PAK030, ST-ram 2.622 3.573 » ; les captures jointes demandent un compte (« You do not have the required permissions to view the files attached to this post ») — [atari-forum p=233999](https://www.atari-forum.com/viewtopic.php?p=233999)
- **NemBench, TT** (Cyprian, même fil) : « TT and NemBench / TT 030 32MHz, ST-ram 7.867 7.867 / TT 030 32MHz, Fastram 12.615 15.772 / TT 030 48MHz, ST-ram 7.972 7.848 / TT 030 48MHz, Fastram 15.791 20.954 » — [atari-forum p=233999](https://www.atari-forum.com/viewtopic.php?p=233999)
- **GemBench 6 sur Falcon** : « I've benchmarked again the Falcon (using the last GemBench 6) and to my dismay I've found that the RAM test run at 77% the standard speed (98%) » ; un autre membre : « RAM access speed depends from used video mode. In higher modes […] there are wait states added for CPU » (jltursan et ParanoidLittleMan, 31 décembre 2018) — [forums.atariage.com t=286578](https://forums.atariage.com/topic/286578-atari-falcon-dram-wait-states/)
- **Hatari `tests/`, provenance** : seul `tests/buserror/readme.txt` et les messages de commit des résultats nomment des machines réelles (« Add bus error results for the Mega STE4 […] thanks to Cyprian Konador for the tests », commit `7d952d66`, 2014-12-24 ; « Add bus error results for the Mega ST4 […] thanks to MasterOfGizmo for the tests », `d535c47d`) ; `tests/blitter/blitemu.c` : « Program by Christian Zietz, slightly modified to work with Hatari's test suite » (commit `25be696b`, 2020-09-19), sans mention de relevé sur le fer ; `int_test.c` « Based on the CPU test suite from Thorsten Otto » (`2638b895`) ; tout lu dans `extern/hatari @ 36a8acf0` — [github.com/hatari/hatari/tree/main/tests](https://github.com/hatari/hatari/tree/main/tests)
- **Pasti** : « The imaging tools produce a disk image file from an original disk. […] Imaging tools are available for different hardware setups, including a plain Atari ST computer. » ; « No games are available for download from this site. There is a single Pasti image here. It is the image of the Union Demo » ; « All current Pasti images were made with beta tools » — [pasti.fxatari.com](https://pasti.fxatari.com/)
- **Fil decap Shifter** : « I will use this thread to post WIP details of my work on reverse engineering the ST custom chipset by layout inspection and analysis. […] unless specifically stated otherwise, this is WIP, partial, preliminary analysis » (ijor, 31 mars 2016) ; schéma `ShifterReloadControl.jpg` et chronogrammes `Low-ok.png`/`Low-Bug.png`… en pièces jointes réservées aux membres — [atari-forum t=29658](https://www.atari-forum.com/viewtopic.php?t=29658)
- **Steem SSE et les tests de Cyprian** : le journal de la bêta 3.9.2 de Steem SSE remercie Cyprian « for good test programs » (extrait de recherche, page non relue en entier) — [t2e.pl, Steem SSE beta 3.9.2](https://www.t2e.pl/News/bety-i-svny.406/atari-steem-sse-beta-3.9.2-230417.17468)
- **Kit de cartouches de diagnostic** : un projet PCBWay et une fiche Tindie annoncent une cartouche « Test Kit AIO » réunissant les révisions des diagnostics ST, STE, Mega, TT et Falcon ; aucun dépôt de sources des ROM (extrait de recherche) — [PCBWay, Atari ST Test Kit All in One](https://www.pcbway.com/project/shareproject/Atari_ST_Test_Kit_All_in_One_fef8933c.html) ; [Tindie, retrofletch](https://www.tindie.com/products/retrofletch/atari-test-kit-aio-cartridge-tt-st-ste-mega-falcon/)
- **Vérificateur 68000 matériel** : « A hardware-based test verifier for the m68k », licence GPL-3.0 (API GitHub) — [github.com/transistorfet/68k-test-runner](https://github.com/transistorfet/68k-test-runner)
- **Site de PP (atari.8bitchip.info)** : outils de mesure de disque (`HDDAST4.TOS`), mod Steem de débogage ; pas de relevé d'oscilloscope ni de programme de test vidéo ou bus — [atari.8bitchip.info](https://atari.8bitchip.info) ; [speeat.html](https://atari.8bitchip.info/speeat.html)

### Inferences
- **OSSC (n° 1) est le meilleur candidat nouveau** : machines nommées par type et wakestate, programme publié, images servies, et il **départage** déjà NeoST et Hatari (droite 41-42 px sur STfm contre 44 sur Hatari ; 9 lignes de fond au-dessus du graphique contre 0). Il faut rendre NeoST comparable à ce que l'OSSC échantillonne (origine horizontale, recadrage bas à 273 lignes) : une constante de décalage par machine est inévitable ; les **différences entre wakestates** (51/48/51/49 à gauche) et entre gauche et droite restent jugeables sans elle. Les valeurs « à la règle » (fond à droite) n'ont qu'une précision de quelques pixels. Échelon proposé : `hardware`, tolérance ±1 px sur les bordures graphiques, ±3 px sur le fond.
- **CoreMark (n° 2)** est un étalon de **débit**, pas de cycle : un écart de 1 % sur la ST 8 MHz (1,92) trahirait un défaut de wait state ou de partage vidéo, mais un accord ne prouve rien au cycle près. Intérêt principal : **TT et Falcon**, où NeoST n'a aucun relevé `hardware` (Falcon 8 MHz/16 MHz, trois modes vidéo ; TT ST-RAM contre TT-RAM). Configurations exactes (TOS, cache, mode) à relire dans chaque message source avant d'en faire une référence.
- **NemBench (n° 3)** recoupe CoreMark sur le TT et le Falcon avec des Mo/s directs (ST-RAM du Falcon en ST haute, TT-RAM du TT). La ligne Falcon passe par une carte Magnum : seule la colonne ST-RAM vaut pour un Falcon de série.
- La suite `tests/` d'Hatari n'apporte **pas** de grade A au-delà des bus errors : ses attendus sont ceux d'Hatari (D). Elle reste utile en `hatari`.
- Les relevés CoreMark et NemBench viennent en partie de Cyprian et de Christian Zietz, déjà sources de NeoST : la même filière (exxosforum, atari-forum) est la plus productive.

### Gaps
- **Auteur de la page OSSC non nommé** : le domaine ae.dhs.nu appartient au groupe DHS ; l'attribution à Anders Eriksson (« evil ») est une inférence non vérifiée. Les révisions de carte STfm/STe et le moniteur ne sont pas donnés.
- **Provenance du test blitter de Christian Zietz** (`tests/blitter`) : aucune trace trouvée d'un relevé sur un vrai STE ; à demander à l'auteur ou à chercher dans la liste hatari-devel de septembre 2020 (recherche par mail-archive sans résultat).
- **Binaire et licence de NemBench et GemBench 6** : non trouvés.
- **Licence de CoreMark** : le dépôt dit NOASSERTION ; la licence EEMBC amont n'a pas été relue.
- **Vidéos YouTube de démos filmées sur le fer** : aucune chaîne fiable identifiée ; un fil AtariAge rapporte que Dark Side of the Spoon « does not work when tested on three real STE's » (extrait de recherche, non relu) — [forums.atariage.com t=300915](https://forums.atariage.com/topic/300915-dark-side-of-the-spoon-demo-question/).
- **exxosforum** : la recherche web n'indexe pas ses fils de mesures (oscilloscope, analyseur logique) ; à parcourir au navigateur, comme le fil t=79 de Cyprian.
- **Falcon_MiSTer** : aucun cœur Falcon030 MiSTer confirmé ; seuls les cœurs Suska sont annoncés, sans validation documentée.

## Quelles licences s'appliquent, et lesquelles demandent la permission de l'auteur ?

### Takeaway
Seule la suite d'Hatari (GPL-2.0+) et le vérificateur 68000 (GPL-3.0) ont une licence explicite.
Tout le reste (page OSSC, captures NemBench, pièces jointes d'atari-forum, ROM de diagnostic
Atari, NemBench, GemBench) est **sans licence** : les **valeurs mesurées** se citent comme des
faits, mais la redistribution d'un binaire ou d'une image demande l'accord de l'auteur, comme
pour Cyprian.

### Cited Findings
- Hatari `tests/cpu/int_test.c` : « This file is distributed under the GNU General Public License, version 2 or at your option any later version » — [github.com/hatari/hatari/tree/main/tests](https://github.com/hatari/hatari/tree/main/tests)
- `tests/screen/flixfull.s` : en-tête « (c) by Felix Brandt » (Delta Force, The Union), sans licence ; lu dans `extern/hatari @ 36a8acf0` — [github.com/hatari/hatari/tree/main/tests/screen](https://github.com/hatari/hatari/tree/main/tests/screen)
- `czietz/coremark` : licence « Other / NOASSERTION » (API GitHub) — [github.com/czietz/coremark](https://github.com/czietz/coremark/)
- `transistorfet/68k-test-runner` : GPL-3.0 (API GitHub) — [github.com/transistorfet/68k-test-runner](https://github.com/transistorfet/68k-test-runner)
- Page OSSC : aucune mention d'auteur, de date ou de licence — [ae.dhs.nu/hatari_overscan](https://ae.dhs.nu/hatari_overscan)
- atari-forum : pièces jointes réservées aux membres connectés (« You do not have the required permissions to view the files attached to this post ») — [atari-forum t=29658](https://www.atari-forum.com/viewtopic.php?t=29658) ; [atari-forum p=233999](https://www.atari-forum.com/viewtopic.php?p=233999)
- Pasti : « No games are available for download from this site » ; outils et `UnionDemo.zip` téléchargeables, sans licence écrite — [pasti.fxatari.com](https://pasti.fxatari.com/)
- Videl : la page dit que les photos de die seront publiées après une avance accordée aux développeurs libres ; financement par Miro Kropáček et des dons — [mikrosk.github.io/decap](https://mikrosk.github.io/decap)

### Inferences
- **Permission utile, sans engagement public** (même démarche que pour Cyprian) :
  - **Auteur de la page OSSC** (domaine ae.dhs.nu, DHS) : le binaire du test, la permission de versionner les huit PNG, la révision des cartes.
  - **Cyprian** : ses relevés NemBench du TT, et les « good test programs » remerciés par Steem SSE (autres que les tests BLiTTER).
  - **Christian Zietz** : provenance de `blitemu` (relevé sur un STE ?), licence du portage CoreMark, détails des machines de son tableau.
  - **ijor (Jorge Cwik)** : pièces jointes des fils t=29658 et t=30241, licence des schémas de Shifter et de MMU.
  - **Miro Kropáček (mikro)** : date et conditions de publication des photos et de la netlist du Videl et du Combel.
  - **qq1975b** : configuration exacte du Falcon de son relevé NemBench.
- Les nombres publiés (bordures, scores, Mo/s) se citent sans permission, avec leur URL : ils suffisent pour un verdict `hardware` dont la référence est un tableau de valeurs, comme `run_hwtst_loop.py`.

### Gaps
- Aucune licence trouvée pour NemBench, GemBench, ni pour les ROM du « Test Kit AIO ».
- Les droits sur les ROM de diagnostic Atari (Field Service, Sparrow) ne sont pas établis ; NeoST les traite déjà comme des médias privés.

## Quels projets de decap, netlist ou schéma (grade B) sont publics et pourraient ancrer des tests ?

### Takeaway
Publics et déjà intégrés : schémas ASIC de Christian Zietz (chzsoft, dont la netlist BLiTTER
ST-4082 et le GSTMCU), RTL dérivés (gstmcu, fx68k, stBlitter, MiSTery, grade D). Publics mais
partiellement rapatriés : schémas du Shifter et de la MMU tirés du die par ijor (atari-forum,
compte requis). **À venir** : le decap Videl/Combel/SDMA du Falcon, tracé par ijor, dont la
netlist est annoncée mais pas publiée. ROM IKBD 6301 : déjà utilisée (grade C).

### Cited Findings
- Videl : « Videl decapped: Yes » (délayage complet par un laboratoire taïwanais, 8 021 USD) ; Combel « fully traced » au 16.10.2026, vérification et extraction de netlist à suivre ; décembre 2025 : « we are very close to be able to release a netlist shortly! » ; ijor a produit un premier chronogramme de simulation depuis une netlist extraite du Videl — [mikrosk.github.io/decap](https://mikrosk.github.io/decap) ; fil du projet [atari-forum t=45152](https://www.atari-forum.com/viewtopic.php?t=45152) ; chronogramme [atari-forum p=486755](https://www.atari-forum.com/viewtopic.php?p=486755#p486755) ; Combel tracé [atari-forum p=502155](https://www.atari-forum.com/viewtopic.php?p=502155#p502155)
- La même page crédite le decap du Shifter ST à ijor, FX68K et le blitter FX à ijor, l'initiative blitter à exxosforum, les schémas ASIC à Christian Zietz, la simulation GST MCU + Shifter à gyurco — [mikrosk.github.io/decap](https://mikrosk.github.io/decap) ; [github.com/ijor/stBlitter](https://github.com/ijor/stBlitter) ; [chzsoft.de/asic-web](https://www.chzsoft.de/asic-web/) ; [github.com/gyurco/gstmcu](https://github.com/gyurco/gstmcu)
- Fil decap Shifter (ijor, 2016) : schéma de la logique de recharge, compteur de 4 LOAD, chronogrammes « ok/bug » dans les trois résolutions ; « Not yet ready to post schematics » pour le compteur de pixels au départ — [atari-forum t=29658](https://www.atari-forum.com/viewtopic.php?t=29658)
- Images de die de Dmitry (siliconpr0n), page de commande — [siliconpr0n.org infosecdj](https://siliconpr0n.org/archive/doku.php?id=infosecdj:start#commissioning_work)
- IKBD en Verilog avec la ROM HD6301 : « The rom being used is from later keyboard revisions which use a different approach to select mouse and joystick signals » ; le dépôt ne dit pas qui a lu la ROM — [github.com/harbaum/ikbd](https://github.com/harbaum/ikbd)
- Déjà dans NeoST : `tools/setup_silicon_refs.sh` rapatrie fx68k (`ijor/fx68k`), MiSTery (`gyurco/MiSTery` `a00deb5b`, sous-modules gstmcu, fdc1772, ikbd, fx68k), le manuel HD6301 et `ASICs-new.zip` de chzsoft ; `docs/STBLITTER_BENCH.md` cite la netlist ST-4082 « BLT CELL » du 15 sept. 1988 (`4082.pdf`, sha256 `bfb30f91…`) ; `TODO.md` liste les pièces jointes de t=29658 et t=30241 à rapatrier (dépôt local).

### Inferences
- Le **decap du Videl** est la seule source B nouvelle et significative : NeoST n'a, pour le Falcon, que des documents Atari et des émulateurs. Quand la netlist sortira, elle pourra servir au Falcon ce que GSTMCU sert au STE (banc Verilator, échelon `rtl` « fort »). À surveiller sur t=45152.
- Les schémas du Shifter et de la MMU d'ijor sont de rang B au sens de la ladder (relevés sur ASIC), mais publiés « WIP, partial, preliminary » : ils ancrent une logique (recharge, horloges), pas des dates absolues.
- harbaum/ikbd ne donne rien de neuf : NeoST suit déjà la ROM 6301 désassemblée (MiSTery `ikbd/rom`).

### Gaps
- Pas de netlist publique du GLUE ni de la MMU du ST, ni de la MCU du Mega STE (déjà noté au `TODO.md`).
- Pas de date de publication pour les photos de die et la netlist du Videl, du Combel et du SDMA.
- Origine du dump de la ROM IKBD non établie.
