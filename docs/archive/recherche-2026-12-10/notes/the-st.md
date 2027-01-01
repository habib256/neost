# « The ST » (laurentprudhon/the-st) : ce que NeoST peut en apprendre

Analyse du 2026-12-10, faite sur un clone superficiel lu sans rien exécuter
(le dossier de travail de la session (non versionné), noté **TS/** ci-dessous).

Périmètre : le matériel propre au projet, c'est-à-dire `research/`, `design/`, `docs/adr/`, `GLOSSARY.md`,
`atari-st-hardware/`, `tests/`, `tools/` et `book/`. Les copies d'`hatari/`, de `steemsse-V4.2.0_R10/` et de
`neost/` (instantané de NeoST `da4eb23d`, 2026-10-28) sont écartées.

Grades : l'échelle de NeoST (CLAUDE.md, A à F). Une affirmation de the-st sans source externe est classée [E].
Une affirmation qui renvoie à Hatari ou à NeoST n'est pas une preuve nouvelle.

## Verdict

the-st est un émulateur C#/.NET d'un seul 1040STE, encore en phase de conception. Aucune puce ne démarre
(étape 2 en cours), et le projet n'a **aucune mesure sur machine réelle** : toutes ses « expériences T1 »
restent à faire, et son contrôle visuel M1 est manuel et reporté.

Son intérêt pour NeoST tient en trois points :

1. **Des documents primaires [B] que NeoST a sous la main sans les exploiter.** Ils sont dans `ASICs-new.zip`,
   déjà épinglé par `tools/setup_silicon_refs.sh`, mais filtrés à l'extraction : le mémo `SMOD.TXT`, le
   blitter `TA-4021` avec couche texte, les chaînes des `.DWG` et le deck SILOS. S'y ajoutent les pages 47 à 49
   de `ST4081S.PDF`.
2. **Quelques documents [B] absents de NeoST** : le manuel Atari du BLiTTER (1990), l'ACSI/DMA Integration
   Guide (1991), la fiche du LMC1992 et les manuels de service du SM124.
3. **Une correction de modèle, vérifiée sur le schéma épinglé par NeoST** : sur STE, l'entrée TAI du MFP
   passe par un 74LS164 (U900). NeoST ne modélise ce retard que sur TT.

Deux affirmations de the-st sont réfutées par des preuves plus fortes que NeoST possède déjà : l'horloge CPU du
STE et la répartition verticale en monochrome. Une troisième, les condensateurs du LMC1992, est réfutée par le
schéma.

Côté méthode, les idées les plus utiles sont :

- un registre des questions ouvertes, chacune avec la manière de la fermer ;
- une section « ce que ce vert ne prouve pas » ;
- des gardes lues dans les variables de l'OS ;
- un référent WinUAE cputest compilé en natif ;
- la table BCD de flamewing, validée sur silicium.

Ailleurs, NeoST est nettement en avance : oracles exécutés, bancs RTL, étalons pixel, grades épinglés à une
révision, parc complet de machines.

Licence : the-st est sous Apache-2.0. Mais `TS/atari-st-hardware/docs/downloads/` redistribue sans licence des
manuels et schémas Atari ainsi que des fiches tierces, et `TS/research/68000-silicon/die` contient une photo
Byte 1983 (© McGraw-Hill). **Ne rien copier de ces dossiers** : rapatrier depuis l'hôte d'origine, avec URL et
empreinte, comme le fait déjà `setup_silicon_refs.sh`.

---

## (a) Preuves matérielles que NeoST n'a pas encore, par valeur décroissante

### a1. STE : TAI du MFP retardé par un 74LS164 (U900) — [B], vérifié

**Ce que dit the-st**
- Sources : `TS/research/standard-parts-implementation.md` §7 et §9.5, `TS/design/timers-and-events.md` §3 et
  §10.1, `TS/design/board-inventory.md` §6.16.
- the-st lit sur le FSM STe C302481-001 (août 1991) : `U900` QH, broche 13 → `TAI` (U203.19).
- Il ajoute « 1989 : U211 », ce qui est faux : U211 est l'inverseur.

**Ce que dit le schéma épinglé par NeoST**
- Feuille 2 du schéma STe C300780-001 rév. A du 3 oct. 1989 (`extern/mistery/doc`, sha `408a1394…`, déjà cité
  dans `src/io/Fdc.cpp:1296`).
- U900 y est un 74LS164, horloge CLK2. A, B et CLR sont reliés à XSINT, après l'inverseur 74LS04 U211A. QH
  (broche 13) va sur TAI (broche 19) du MC68901 U203.
- Conséquence : un front est retardé de 8 × 500 ns = 4 µs, soit environ 32 cycles. L'autre est immédiat, par
  CLR.
- Hatari `dmaSnd.c` [D] réserve ce retard aux « later revisions ». Pour la rév. A, c'est contredit par un [B].

**Côté NeoST**
- `src/core/DmaSound.cpp:116-138` ne retarde que si `taiDelay_` est vrai.
- `src/core/DmaSound.hpp:384` le décrit comme « configuration (TT) ». Il n'est activé que pour le TT
  (`src/core/Machine.cpp:448`, échéance `Scheduler::TT_TAI`).
- `docs/HATARI_MAPPING.md:251` dit « délai 74LS164 non émulé des deux côtés ».

**À faire**
- Suivre sur la feuille 2 la polarité de XSINT à travers U211A, pour savoir lequel des deux fronts est retardé.
- Puis activer `taiDelay_` sur STE et voir si le Mega STE est câblé de même (son schéma est déjà exploité).
- Consigner la divergence avec Hatari dans `docs/HATARI_DIVERGENCES.md`.
- Ensuite, `--tier full` et les démos STE qui comptent les fins de trame en Timer A.

### a2. Le manuel Atari du BLiTTER — [B], absent de NeoST

**Le document**
- *User Manual for the Atari ST Bit-Block Transfer Processor (BLiTTER)*, Atari, 25 janv. 1990, rév. 2.3,
  27 pages.
- Copie complète : `https://web.archive.org/web/2020id_/http://dev-docs.atariforge.org/files/BLiTTER_1-25-1990.pdf`.
  La capture de 2023 est tronquée à 1 Mo (`TS/research/blitter-implementation.md` §2.2, réf. [31]).

**Phrases citées par the-st, à vérifier sur le PDF**
- « In either case the BLiTTER will yield to other DMA devices. »
- « Bus arbitration may allow the processor to execute one or more instructions even in hog mode. »
- « each will get 64 bus cycles while the other is halted »
- « The interrupt line is a duplicate of this bit » (BUSY).
- « the halftone operation is still valid when SMUDGE is set »
- Avec NFSR, la lecture de destination se fait sur la dernière écriture « regardless of the corresponding
  ENDMASK ».

**Côté NeoST**
- Le manuel n'est pas dans `tools/setup_silicon_refs.sh`. Seule une ligne de `docs/HATARI_MAPPING.md:336`
  l'évoque, sans source rouvrable.
- `TODO.md:213`, « DMA externe prioritaire sur le blitter en HOG », est coté **[F]**. La première phrase du
  manuel monte le principe en **[B]**. La date reste ouverte, mais la netlist 4082 a `TMOUT` à côté de
  `WANTDMA`, `-DISK$`, `DMARQ` et `HOG` (feuille 1, selon the-st §4.3).
- **À faire** : épingler le PDF (empreinte), puis citer le manuel dans `src/core/Blitter.cpp` à côté des
  constantes non-hog et de la ligne INT.

### a3. Les fichiers non extraits d'`ASICs-new.zip` — [B]

NeoST a l'archive, mais `tools/setup_silicon_refs.sh` (ligne ~250) n'extrait que `'*.pdf' '*.PDF' '*.txt'`. Le
filtre est sensible à la casse. Restent donc dehors :

**`4081_COMBO/TXL/DWG/SMOD.TXT`**
- Mémo « Sound Modifications to the ST MCU/GLUE Combo Chip », 4 avril 1988, adressé à D. Renn.
- Selon the-st (`TS/research/gstmcu-silicon-implementation.md`), il dit :
  - SINT haut pendant **480 ns** après une fin de trame ;
  - début et fin appliqués tout de suite son arrêté, sinon à la fin de trame ;
  - une fin écrite en cours de trame ne déplace pas la fin de la trame en cours ;
  - rafraîchissement seulement pendant le blanking horizontal, avec XSRQ haut ;
  - mémoire inactive pendant le VBL hors blanking horizontal.
- NeoST a déjà le verrou de fin (`src/core/DmaSound.cpp:794-800`).
- Écart possible : en mode répétition, NeoST fait retomber puis remonter XSINT au même instant
  (`src/core/DmaSound.cpp:144-170`), sans les 480 ns.
- Le mémo est antérieur aux feuilles de novembre 1988 : c'est la netlist (SINTSB → SFRAME, feuille 20) qui
  doit trancher.

**`4081.ORG/DWG/4081GATE.DOC`**
- Recensement des cellules du GSTMCU (the-st met en garde : ne pas mêler ses comptes à ceux de `TA4081.PIN`).

**Blitter `TA-4021` (oct. 1986, 15 feuilles)**
- `4051/DWG/pdf/4021.pdf` est **déjà extrait** chez NeoST, mais n'est cité nulle part. Selon the-st, c'est la
  seule révision avec une couche texte : 53 291 caractères de titres, noms de nets et notes.
- `docs/REFERENCE_LADDER.md:77` ne cite que `4051.pdf` et `4082.pdf`.

**Chaînes des `.DWG`, fichiers `4021P*.DWG`, `4051P*.DWG` et `4082*`**
- Le texte de chaque feuille y est lisible par `strings` : 3 321 et 2 399 jetons distincts selon the-st.

**`SIM/4082C.OPF`**
- Liste des signaux du deck SILOS, donc le brochage externe du blitter en texte (`c-br_`, `c-bgo_`,
  `c-bgack_`, `c-int_`…).

**À faire** : élargir le filtre (`'*.TXT' '*.DOC' '*.PIN' '*.DWG' '*.OPF'`), puis consigner l'extraction dans
`docs/REFERENCE_LADDER.md`. Garder la règle de the-st : les chaînes d'un `.DWG` sont un inventaire, pas une
connectivité.

### a4. `ST4081S.PDF`, pages 22 et 47 à 49 — [B], dans le PDF déjà épinglé

**Page 22, « MEMORY ADDR MUX 1 OF 3 »**
- Table de décodage imprimée par Atari : `REF`/`SADSEL`/`IXDMAB`/`ADDRSELB` → REFRESH, SOUND, VIDEO, CPU, DMA.
- Dans la moitié externe, `IXDMAB=1` sélectionne le CPU et `0` le DMA (`TS/research/recovered-asic-designs.md`,
  « Follow-up 1 »).
- the-st a d'abord lu une priorité, puis s'est corrigé : les bras sont mutuellement exclusifs par construction
  (`refb = pk016 | pk024`, `snden = ~pk016 & pk024`, `REF = addrselb & ~refb`). Une seule équation désigne le
  propriétaire : vidéo tant que `hde1`, sinon son si `SREQ`, sinon rafraîchissement.

**Pages 47 à 49, « ST TIMING », J. Horton, 4 avril 1988**
- Chronogramme de la grille des créneaux : CYCSEL, CPUCYC, VIDCLK, DCYC, SLOAD, RAS/CAS, les couloirs
  REFRESH/CPU/SOUND/VIDEO, XSRQ, HDE1.

**Côté NeoST**
- `docs/CYCLE_ACCURACY.md:323` cite le `casez` du RTL ([D]), pas la table d'Atari ([B]).
- Aucune page 47 à 49 n'est citée.
- Ces pages servent l'item de `TODO.md:381` (dates d'écriture 3 à 4 cycles trop tôt), à confronter aux images
  réelles. Rappel : le RTL ne prime pas sur le logiciel réel.

### a5. Rafraîchissement DRAM — [B], lu par the-st, sans effet visible

- Une ligne toutes les 2 µs, prise sur le tap 500 kHz : compteur à 10 étages de la feuille 11, bascule de la
  feuille 27 (`NAND(HCTR, LC)`). Une banque de 512 lignes est parcourue en 1,02 ms.
- Source : `TS/research/gstmcu-silicon-implementation.md` §3.4, repris par `TS/research/memory-bus-slots.md` §4.
- Le RTL de MiSTery force l'adresse à 0 (`gstmcu.v:136`, TODO de l'auteur).
- NeoST n'en a pas besoin (`docs/IMPLEMENTED.md:2011` : le rafraîchissement n'ajoute aucune attente). À noter
  seulement comme fait [B] si un jour une question de banque se pose.

### a6. ACSI/DMA Integration Guide (Atari, 28 juin 1991) — [B], absent

- Source : `archive.org/stream/ACSI_DMA_Guide_6-28-1991` (`TS/research/dma-controller-implementation.md` §2.2
  et §4.6).
- Ce qu'il apporte :
  - **double strobe** si le registre de mode n'est pas réécrit juste après le port de données ;
  - un transfert de moins de 16 octets reste dans la FIFO ;
  - l'adresse DMA s'écrit dans l'ordre bas, milieu, haut, avant le compteur de secteurs ;
  - les interruptions FDC et ACSI sont combinées par un OU.
- NeoST n'a que les notes d'application ACSI de 1985 (`src/io/Fdc.cpp:1548`). Le double strobe n'est modélisé
  nulle part.
- the-st précise aussi que le DMA disque n'est **pas** maître du bus : U300 n'a ni sortie d'adresse, ni
  `DTACK`, ni `BERR`. Le GSTMCU relaie `*RDY` en `*BR` et fait les 8 cycles mot depuis son propre compteur
  (`TS/research/bus-arbitration.md`, correction du 2026-11-28). NeoST facture 32 cycles par vidage de 16 octets
  ([D] Hatari, `src/io/Fdc.cpp:1583-1602`). Cohérent, mais à re-sourcer sur le recensement des broches de U300
  (schéma STE déjà épinglé).

### a7. Fiche du LMC1992 (National, TL/H/10789) — [B], absente

- On la trouve dans l'*Application Specific Analog Products Databook* de 1995 (archive.org, pages PDF 286-297).
  Les PDF isolés ne répondent plus.
- Contenu (`TS/research/lmc1992-implementation.md`) :
  - code de volume 40 = −1 dB absolu ;
  - code de sélection 0 = OPEN ;
  - faders 4 à 7 ;
  - seuls les 9 derniers bits comptent ;
  - horloge de 0,5 MHz au plus, alors que le STE cadence à 1 Mbit/s.
- **À épingler** : elle sert la ré-étiquette de b3 et le code de mixage 00 (b4).

### a8. Manuels de service du moniteur SM124 — [B], absents

- MT-9 (483-303A) p. 9 et MT-21 (483-351A) p. 10 (`TS/design/video.md` §10.4) : 501 lignes de 28 µs.
- Ils décrivent le moniteur, pas le GLUE ; voir b2 pour la lecture de the-st.
- À rapatrier pour trancher l'origine des lignes du mode monochrome, que `docs/GLUE_SWEEP.md` ne couvre pas.

### a9. Mesure de Cyprian sur un STE réel, rapportée sur forum — [A] rapporté

- Source : atari-forum t=38994, « STE Blitter » (`TS/research/blitter-implementation.md` §4.3, réf. [36]).
- Citation : « the BLiTTER takes 65 on STE and 66 on Mega STE … only 63 bus cycles are for data the rest are
  for bus mastering », et « CPU part can take more bus cycles than 64 ».
- Côté NeoST : le mécanisme des 63 accès et les tests BLiTTER de Cyprian sont déjà là
  (`src/core/Blitter.cpp:35-43`, `docs/STBLITTER_BENCH.md`). Mais le fil n'est cité nulle part (grep `38994`
  vide), et `Blitter.cpp:42` garde « [F] La largeur reste sans relevé ».
- **À faire** : lire le fil. S'il donne le décompte par tranche, il ferme ou borne ce F. Sinon, il sert au
  moins de citation [A] pour 65 et 66.

### a10. Table BCD de flamewing — [A], hors ST

- Source : `TS/tests/680x0/CONFORMANCE.md` §1-3, `TS/tests/680x0/conformance/flamewing-bcd/bcd-table.bin`.
- Produite par `flamewing/68k-bcd-verifier` @ `39a01be` (GPL-3.0) : tables exhaustives ABCD, SBCD et NBCD, y
  compris N et V, que le manuel déclare « undefined ». Validée sur deux Mega Drive réelles.
- Côté NeoST : absent (grep `flamewing` ne trouve que `docs/archive`).
- Coût : quelques secondes contre Moira. Toute divergence deviendrait un patch Moira, à consigner dans
  `docs/CPU_SWAP_GATE.md` et `extern/moira/NEOST_VENDOR.md`.
- Récupérer la table depuis l'amont, pas depuis the-st.

### a11. Ordre au reset de l'IKBD avec touches tenues — [A] rapporté, via EmuTOS

- EmuTOS `bios/ikbd.c` (cité par `TS/research/ikbd-implementation.md` §9.7, réf. [65]) : avec Ctrl+Alt+Del
  tenues, l'IKBD envoie `$9D, $F1, $1D, $38, $53` « within about 100msec of the reset command (info courtesy
  Christian Zietz) ».
- NeoST (`src/io/Ikbd.cpp:128-135`, ROM [C] `$F0A3-$F0CD`) envoie **un** code de relâchement avant `$F1`.
  C'est cohérent.
- **À faire** : ajouter la citation [A] après l'avoir lue dans le source EmuTOS (pas de copie locale).

### a12. Documents de classe pour le lecteur de disquette — [B] pour la classe, pas pour le lecteur Atari

- TEAC FD-235HF, Chinon F-354C, ECMA-125, Motorola AN-0917 (`TS/research/floppy-drive-mechanics.md`).
- Ce qu'ils donnent :
  - impulsion d'index de 1,5 à 5 ms ;
  - READY au plus tard à 505 ms ;
  - pas de rotation sans disque ;
  - STEP ignoré au-delà de la piste 81.
- Côté NeoST : `INDEX_PULSE_LEN` vaut 3,71 ms [D] (`src/io/Fdc.cpp:172`), dans la plage, et `MAX_TRACK` vaut
  90 [D] (`src/io/Fdc.cpp:180`).
- On peut citer le TEAC comme borne de classe sans changer de valeur : les jeux qui lisent les pistes 82-83
  l'emportent.

### a13. Divers, de faible priorité

- **Crayon optique, feuille 33 du ST-4081 [B].** Compteur horizontal sur M2CLOCK (4 MHz) remis à zéro par
  IHSYNC, compteur vertical remis à zéro par IVSYNC, verrous figés au front du crayon. NeoST renvoie 0
  (`src/core/Bus.cpp:1582-1587`).
- **zerkman/zest (VHDL, ST seul, codeberg.org/zerkman/zest).** Seule reconstruction RTL **indépendante** de la
  lignée Zietz/Szombathelyi : `hdl/mmu.vhd` a une vidéo à phase fixe, sans rafale de 4 créneaux, et un DTACK à
  phase fixe (`TS/research/gstmcu-reconstructions.md` §5b). Grade D, mais c'est un second témoin pour le ST.
  Absent de NeoST.
- **Phrases de l'article ST Magazine n°44** (sept. 1990, HardmaSTer, traduit par DrCoolZic sur
  `info-coach.fr/atari/hardware/STE-HW.php`) : broche 73 = `LOWP` non utilisée, broche 51 = horloge couleur,
  SCLK en entrée. Article de magazine, donc [E] ; il peut au mieux orienter une lecture du schéma.

---

## (b) Affirmations qui contredisent NeoST, et quelle preuve l'emporte

### b1. Horloge CPU du STE : NeoST a raison

- **the-st** (`TS/docs/adr/0001-one-oscillator-one-time-domain.md`, correction du 2026-11-28 ;
  `TS/design/board-inventory.md` l. 182 et 842) met le 68000 du STE sur U303, à 8,010613 MHz.
- **NeoST** a des relevés HWTST de ljbk [A] (atari-forum t=24862 ; `CHANGELOG.md:3802-3815`, depuis le 2027-01-01 `docs/archive/CHANGELOG_0.6.md`, entrée du 2026-11-11,
  `src/gui/ConfigWindow.cpp:425`) : 8,021 MHz en PAL. U303/SCLK ne sert que le WD1772 et le son DMA
  (`src/io/Fdc.cpp:1296-1330`, schéma [B]).
- La table de the-st se contredit d'ailleurs elle-même (« 32.042454/4 »). **Ne rien changer.**

### b2. Répartition verticale en monochrome : NeoST garde son modèle

- **the-st** (`TS/design/video.md` §10.4) lit le SM124 comme 66 lignes au-dessus, 400 actives et 34 en
  dessous, et dit qu'Hatari « inverse ».
- **NeoST** : `src/core/Shifter.hpp:848` (`dispStartLine` 34, [D] Hatari) concorde avec
  `extern/mistery/gstmcu/hdl/gstmcu.v:934-1007 @ 4a6db7cc`. Le RTL, issu d'un schéma, met environ 35 lignes au
  dessus et 66 en dessous (`vde_set` 35, `vde_reset` 435, VSYNC à 510).
- C'est un manuel de moniteur lu par the-st contre le RTL et Hatari. L'écart vient probablement de l'origine
  des lignes. À trancher avec les manuels SM124 (a8), pas sur la seule foi de the-st.

### b3. Condensateurs du correcteur LMC1992 : the-st a tort, mais l'étiquette de NeoST est fausse

- **the-st** (`TS/research/lmc1992-implementation.md`, d'après ST Magazine n°44) : condensateurs de 6,8 nF,
  donc coins 17 % plus bas.
- **Schéma STE rév. A, feuille 5** : C528, C531, C534 et C536 valent **0,0082 µF**. Le schéma [B] l'emporte
  sur le magazine.
- **NeoST** (`src/core/DmaSound.cpp:577-579`, aussi vers 612 et 635) écrit « coupures MESURÉES 118.2763 Hz /
  8438.756 Hz ». C'est faux : ce sont des valeurs reprises de Hatari [D] (méthode Savinkoff), qui coïncident
  avec les fréquences d'inflexion de la fiche pour 8,2 nF.
- **À faire** : ré-étiqueter en « [B] fiche LMC1992 TL/H/10789 + schéma STE f. 5 (C528…C536 = 8,2 nF) » et
  supprimer « mesurées ». La forme de la courbe (une étagère du premier ordre) reste [F].

### b4. Code de mixage 00 du LMC1992 : NeoST suit le bon document

- **the-st** : fiche [B], code 0 = OPEN, donc YM coupé.
- **NeoST** (`src/core/DmaSound.cpp:509-519`) : addendum STE d'Atari de 1989 [B], « −12 dB ».
- Les deux sources sont [B]. L'addendum décrit la carte, la fiche la puce nue : NeoST a raison de suivre
  l'addendum.
- Pour trancher : le routage de la feuille 5 (AUDIOS/AUDIOI/GIL-GIR vers U508 et le sommateur U507D par R507
  de 1,8 kΩ).
- Au passage, `src/core/DmaSound.hpp:78-81` dit « le YM (GIL/GIR) », alors que la feuille 2 nomme AUDIOS la
  sortie du YM. À relire, [F].

### b5. Affirmations réfutées par NeoST, ou périmées

- **Diaphonie TAI→I4 en Timer A event-count.** `TS/design/timers-and-events.md` §3 la modélise d'après le
  MC68901 de 1984 et Steem. `src/io/Mfp.cpp:786-797` a déjà instruit le conflit avec le MC68HC901 § 6.1.3 et le
  MK68901 p. 13, et le laisse en [F] avec sonde et « Tranché par ». Rien de nouveau.
- **ADR 0001 de the-st** dit que NeoST « porte sciemment » l'erreur de −0,13 % sur le FDC. C'est périmé :
  SCLK vaut 8 010 613 Hz (`src/io/Fdc.cpp:1329`).
- **À ne jamais importer** : le wiki `TS/atari-st-hardware/` (généré le 2026-05-03) contient « GTia », un GST
  Shifter « C029145 » (c'est celui du TT), un statut DMA à `$FF8A02` et un mode « Super Hi-Res » sur STE.
  the-st le désavoue lui-même (`TS/research/ste-super-hires.md`, `TS/research/gst-shifter-implementation.md`
  §5.10). C'est du [E].

---

## (c) Méthode et processus à emprunter

1. **Registre des questions de mesure, avec leur état de fermeture.**
   - `TS/design/emulator-limitations.md` donne à chaque question un état : `documented`,
     `measured-elsewhere`, `read`, `ours`, `open`, `unmeasurable`, `derived`. Seuls `open` et `unmeasurable`
     demandent du matériel.
   - Le grade dit la force d'une preuve ; cet état dit comment fermer la question. Les deux se complètent.
   - Deux règles à reprendre : chercher si quelqu'un a déjà mesuré avant de poser un F (c'est ainsi qu'ils
     ont trouvé t=38994), et « une source dans une liste de sources n'est pas une source lue » (§9.4).
   - Chez NeoST, les « Tranché par : » sont dispersés (TODO, `docs/HW_VALIDATION.md`,
     `docs/MFP_IACK_MEASUREMENT.md`). Un index unique, généré par `grep "Tranché par"`, suffirait.
   - Pré-calculer les prédictions chiffrées (exemple LMC1992 : le point à +6 dB est attendu à 4,65, 5,87 ou
     3,4 kHz selon l'hypothèse) rend une mesure faite par un tiers immédiatement décisive.

2. **« Ce que ce plan ne prouve pas ».**
   - `TS/design/validation.md` §7 sépare le déterminisme (une empreinte par instant) de la fidélité (des
     valeurs attendues fixées d'avance).
   - Chaque contrôle y est bloquant, rapporté, ou reporté avec le nom de qui le rouvrira.
   - Un paragraphe de ce type par palier de `tools/run_all.py` prolongerait `docs/REFERENCE_LADDER.md` et
     répond directement à l'avertissement de CLAUDE.md sur le fast vert.

3. **Gardes lues dans l'OS invité (leur G6).**
   - `_frclock` (`$466`) doit avancer de N±1 sur N trames. Le 200 Hz doit donner 4 ticks par trame.
   - `_gl_apid` doit être non nul, et le PC doit passer par `_deskstart`. Les adresses viennent du `.sym`
     d'EmuTOS.
   - Elles attrapent une VBL perdue ou doublée, que le déterminisme ne voit pas. Peu coûteux à ajouter aux
     étalons de démarrage.

4. **Comptes fixes par trame (leur G5).**
   - 4 000 groupes vidéo, 200 Timer B, 625 HBL toutes les deux trames : des égalités arithmétiques qui
     détectent un événement qui ne se déclenche jamais.
   - À comparer avec `--arch-hash-every`.

5. **Référent WinUAE cputest compilé en natif.**
   - `TS/tests/680x0/CONFORMANCE.md`, note du 2026-12-09, et `scripts/build-winuae-referee.py` : WinUAE
     @ `1977af5` (GPL-2+) via `alewman/m68000-python` @ `c827cca`, construit en 18 s.
   - Face au corpus MAME : 308 004 accords sur 312 448 cas. Les 4 444 désaccords portent sur An après une
     erreur d'adresse en (An)+, sur JSR/DBcc vers une cible impaire, sur MOVE→-(An) en faute et sur CHK avec
     Dn<0.
   - `extern/moira/NEOST_VENDOR.md:841` avait écarté Cputester parce qu'il « s'exécute sur Amiga » : cette
     construction rouvre la question.
   - La liste des désaccords fait une bonne batterie de cas à passer sur `docs/FX68K_BENCH.md`.
   - Note : the-st classe ses références en T1 (silicium), T2 (émulateur corrigé sur silicium) et T3. Ce T2
     intermédiaire n'existe pas dans l'échelle de NeoST, et pourrait y entrer.

6. **Boucle fermée nommée.**
   - Des tests générés depuis la même transcription que la référence prouvent la cohérence, pas la fidélité.
   - NeoST le dit déjà pour `m68k_microcode_all.txt`. À étendre à MiSTery/gstmcu, transcription du
     `ST4081S.PDF` : un accord RTL↔netlist n'est pas deux témoins (`TS/research/recovered-asic-designs.md`).
   - Une netlist est un recensement, pas une carte : `4081.PIN` s'arrête à la feuille 29 sur 33, et son bus
     de données à D9. Vérifier que les conclusions tirées de `REGISTER.PIN` et `SYNC.PIN` ne dépendent pas
     des feuilles absentes.

7. **Registre central des sources.**
   - `TS/research/ledger.json` : 122 entrées, chacune un id stable, une URL, un titre et une date d'accès,
     rendues en annexe `TS/book/appendix/D-sources.md`. Mais ni grade ni empreinte : les sha256 de NeoST
     valent mieux.
   - L'idée à prendre : un identifiant stable par document, réutilisable d'une doc à l'autre, et une liste
     générée des documents cités mais non épinglés (voir la recommandation 4 de la synthèse finale).

8. **Divers.**
   - ADR avec options écartées et clause « Falsifier » (`TS/docs/adr/`).
   - Gabarit de chapitre (`TS/book/_template.md`) : résumé d'une page, sources par section.
   - Vocabulaire *modelled / approximated / stubbed / not modelled* (`TS/book/part-4/4.4`).
   - Chaîne de hachages avec paliers de bissection (`TS/tests/golden/boot-*-wakes.txt`), proche de
     `tools/cpu_swap_gate.py`.
   - Recette OCR des schémas (`TS/research/recovered-asic-designs.md`) : pivoter de 90°, relever la limite du
     détecteur, et la vision ne vaut que comme second avis, car elle invente des blocs-titres.
   - Le corpus de magazines a été déplacé vers `laurentprudhon/the-st-software` ; le clone ne contient que des
     renvois.

---

## (d) Ce que NeoST a déjà, ou fait mieux

**Tests et références**
- **Oracles exécutés** : Hatari headless, fx68k et stBlitter, RTL GSTMCU, étalons pixel, tests BLiTTER de
  Cyprian. the-st n'a aucun oracle (`TS/design/validation.md` D4).
- **Grades et références** : NeoST cite à une révision épinglée et avec empreinte. the-st n'a que des
  étiquettes `documented/derived/inferred`, sans révision pour Hatari.
- Le corpus SingleStepTests est déjà rejoué (`tools/run_moira_runner.sh`).

**Bus et horloges**
- **Bus et créneaux** : le contenu de `TS/research/memory-bus-slots.md`, `bus-arbitration.md`,
  `gstmcu-reconstructions.md` et `cpu-prefetch-and-interrupt-sampling.md` est déjà couvert par
  `docs/CYCLE_ACCURACY.md`, `docs/STCPU_BENCH.md`, `docs/GLUE_SWEEP.md` et le banc fx68k. `SNDEN` = HDE1 bas
  est déjà sourcé [B] (`src/core/DmaSound.cpp:310`).
- **Horloges** : NeoST utilise les quartz réels et des mesures [A]. the-st idéalise 32,000 MHz et accepte
  −0,13 % sur le son et le FDC, −0,27 % sur le PSG.

**Puces**
- **Blitter** : fenêtre 63/64, comptage depuis BUSY, INT = BUSY → GPIP3, `$FF8A3D`, reset à chaud
  (`src/core/Blitter.cpp`, `docs/STBLITTER_BENCH.md`). Dans the-st, le blitter n'est pas codé.
- **Microwire** : l'écriture du masque en plein décalage (Systematic Error) est déjà tranchée [B] dans
  `docs/CASE_STUDIES.md:38`. NeoST ignore l'écriture comme Hatari ; MiSTery arrête le transfert
  (`gstshifter.v:362-366 @ 4a6db7cc`).
- **Palette dans la ligne / Spectrum 512** : rendu au pixel près chez NeoST. the-st vient seulement de
  l'obtenir (`TS/research/palette-per-scanline.md`, qui cite le README de NeoST comme référence de la classe).
- **Ports STE** : paddles et joypads présents (`src/core/Bus.cpp:1533-1600`). the-st les recommande en bouchon
  (`TS/research/ste-analog-pads.md`).
- **Pas de RTC sur 1040STE** : `claimsRtc` est réservé aux Mega (`src/core/Bus.hpp:813`), comme le conclut
  `TS/research/schematic-evidence.md` §6.
- **IKBD** : NeoST suit déjà la ROM [C] (`src/io/Ikbd.cpp`, tampon de 21 octets en `$D9-$ED`). the-st
  transcrit la même désassemblée de Steem SSE.
- **MFP** : rechargement différé, verrou DS, front XOR d'AER/DDR, IER qui efface IPR, BERR sur octet pair,
  vecteur fallacieux, déjà en [B]. NeoST a en plus le mode largeur d'impulsion.

**Couverture et documents**
- **Couverture** : NeoST couvre du ST au Falcon, avec un TOS au choix. the-st vise un seul 1040STE / TOS 1.62.
- **Documents déjà présents** : NeoST a déjà épinglé `ASICs-new.zip`, le schéma STE rév. A,
  `STE_Developer_Addendum_1989.pdf` et le manuel HD6301.
- **Manuels ST encore non épinglés** : NeoST cite le FSM ST C026118-002 et le FSM STe C302481-001, sans les
  épingler. the-st en a des copies dans `TS/atari-st-hardware/docs/downloads/`, mais elles ne doivent pas être
  reprises ; `TS/research/blitter-implementation.md` réf. [37] donne une URL d'origine (meezenest.nl) pour le
  FSM 520/1040 STE.

---

## Note hors technique, pour l'auteur seul

- L'instantané `TS/neost/` (`da4eb23d`, 2026-10-28) contient `disks/BRUCE LEE - ATARI ST.zip`, une image de
  jeu commercial. NeoST l'a retirée depuis (`d076ca04`), mais elle reste publiée dans le dépôt de the-st.
- Le reste du dossier est cohérent avec la GPL-3.0 de NeoST : `LICENSE` est conservé, et le `NOTICE` de
  the-st déclare le dossier comme référence non distribuée.
- Aucune action n'a été entreprise. Ce point est à la discrétion de l'auteur.

## Ce qu'il faudrait faire en priorité

1. **a1** : lire la polarité sur la feuille 2 du schéma STE, puis activer le retard 74LS164 sur STE, et
   peut-être Mega STE. Ensuite `--tier full`.
2. **a3 et a4** : élargir le filtre unzip de `setup_silicon_refs.sh`, lire `SMOD.TXT` (largeur de SINT),
   `4021.pdf` et les pages 22 et 47 à 49 de `ST4081S.PDF`.
3. **a2, a6, a7 et a8** : épingler le manuel du BLiTTER, l'ACSI/DMA Guide, la fiche LMC1992 et les manuels
   SM124. Remonter `TODO.md:213` de [F] à [B] pour le principe.
4. **b3** : ré-étiqueter les « coupures MESURÉES » du LMC1992.
5. **c5, a10** : passer Moira contre la table BCD de flamewing, puis évaluer le référent WinUAE natif.
6. **c1 à c4** : index des « Tranché par », section « ne prouve pas » par palier, gardes `_frclock` et
   `_gl_apid`.
