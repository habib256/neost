# Changelog archivé — NeoST 0.8

Texte d’origine de la 0.8.0, avec ses liens adaptés à ce dossier.
[Version courante et index](../../CHANGELOG.md) · [Série précédente](CHANGELOG_0.7.md)

## 0.8.0 — Mesures de vrais Atari : Falcon, Mega STE et 68000 (2026-12-30)

### Mesures sur machine et documents d'Atari : passes d'ensemble

- **Mesures relevées sur de vraies machines (2026-12-28)**. Les captures logiques, tables et temps publiés
  sur Atari-Forum et Exxos ont été relus et confrontés à NeoST. Là où ils le contredisaient, le code a changé :
  - *Mémoire du Falcon* : la vidéo et le rafraîchissement retardent le processeur selon la loi lue dans les
    captures de redpixel. NemBench en True Color tombe à 1,3 % près du Falcon en lecture et en écriture, contre 11 et
    6 % avant. GEMBench 6 : douze essais sur quatorze à 2 % près, contre neuf. En sens inverse, VDI Enquire passe de +2,3 à +3,4 %.
    Jusqu’à la 0.7.9, NeoST comptait 8 horloges de rafraîchissement toutes les 250 [F]. Il suit maintenant la période relevée
    (192 horloges de 16 MHz en moyenne, 4 d’occupation) et la loi du retard. Depuis le 28 décembre 2026, une rafale vidéo est
    coupée à chaque multiple de 4 Kio et dure trois horloges de plus (`src/core/FalconRam.hpp`).
  - *Copies du 68030* : `MOVE.L (An)+,(An)+` recouvre une horloge de sa lecture, comme `MOVE.W` déjà. Les copies de NemBench
    tombent à 0,0 et 1,0 % du Falcon, contre 5,3 et 4,0 % trop lentes. Le TT ne change pas.
  - *Recouvrement du 68030* : une instruction servie par le cache commence pendant que la précédente finit d'écrire, comme le
    prévoit le manuel de Motorola. CoreMark sur Falcon gagne 2 à 3 % ; GEMBench 6 sur TT avec caches : huit essais sur quinze
    à 2 % près, contre trois. En sens inverse, son essai Blitting passe de −3,7 à −13,5 %.
    Le pas à pas exécute toujours une seule instruction, même quand le recouvrement la rend gratuite.
  - *Blitter du Falcon* : cinq horloges par accès au lieu de quatre, prise et restitution du bus aux dates
    relevées.
  - *VIDEL* : en modes à plans, l'image se place deux pixels plus à droite, et le signal DE dure la
    largeur affichée. Une couleur changée en cours de ligne apparaît au pixel qui sort à cet instant, 1 à 131 pixels
    derrière DE selon la profondeur, bordures comprises.
  - *Falcon à 8 MHz* : quatre horloges par accès mémoire au lieu de trois, et la loi du retard relevée à cette
    vitesse. CoreMark, qui tombait juste par compensation, est à 5 % sous le score publié, comme à 16 MHz.
  - *68000* : une erreur d'adresse coûtait quatre cycles de trop, une erreur de bus quatre de moins, et `TAS`
    empilait un mauvais PC sur une faute de lecture, un cycle trop tôt. Les tables que Dio a relevées sur un STE passent :
    957 durées et 1 719 exceptions rejouées (856 erreurs d'adresse, 863 erreurs de bus) ; 1 658 durées de faute concordantes
    (856 + 802), 61 hors compte, d'après `tests/dio_ste_cases.inc` et `tests/dio_ste_logic.cpp:113-116`. Ce journal annonçait
    « 1 657 exceptions » : décompte corrigé. Détail des trois défauts, apparus en rejouant ces tables
    (`tests/dio_ste_logic.cpp`, dans `neost-selftest` depuis le 28 décembre 2026) : l’attente d’une erreur d’adresse suivait
    la trame au lieu de la précéder, d’où quatre cycles de trop ; le PC empilé par `TAS` sur une faute de lecture comptait les
    mots d’extension ; le délai de l’erreur de bus était de 60 horloges d’attente au lieu de 64.
  - *Mega STE* : rien à corriger. Les 390 temps de BLITTIME relevés par DarkLord tombent à 0,33 % près au pire.
  Deux bancs permanents s'ajoutent : `tools/run_blittime.py` et `tests/dio_ste_logic.cpp`. Grades relevés en [A] pour le YM, les
  attentes du DSP, les cadences du SSI, le cache et le blitter du Mega STE.
  [Loi du retard](../BUS_FALCON_MESURES.md#loi-du-retard) · [Tables de Dio](../ATARI_FORUM_MESURES.md#résultats-de-neost-sur-les-tables-de-dio)
- **Le matériel d'après les documents d'Atari (2026-12-26)**. Une trentaine de
  schémas, fiches et manuels d'époque ont été relus en image, et leurs
  empreintes ajoutées à `tools/setup_silicon_refs.sh`. Là où ils
  contredisaient NeoST, le code a changé :
  - *Vidéo* : les lignes sous BLANK et VBLANK sortent noires, quelle que soit
    la palette (deux lignes en bas en 50 Hz, 34 en 60 Hz). En monochrome, seul
    le bit 0 de la couleur 0 inverse l'image. [B] Les valeurs de géométrie de trame du STE (cycles par ligne, lignes par
    trame, HSync, fin de BLANK horizontal, DE, lignes actives, lignes hors VBLANK) ont été relues porte par porte sur le plan
    d'Atari ST-4081 rév. A (27 octobre 1988, `ST4081S.PDF`, sha256 935c4dd9…) : feuille 26 pour HSYNC, 27 pour VSYNC, 29 pour
    DE et HBLANK, 30 pour la fenêtre verticale et VBLANK (2026-12-26 ; comparaison au modèle :
    [GSTMCU contre NeoST](../REFERENCE_LADDER.md#gstmcu-ste-contre-neost--géométrie-de-trame-et-cas-en-cours-de-ligne)).
  - *Son* : le YM du STE et du Mega STE tourne à 250 331 Hz au lieu de 250 663.
    Graves et aigus du LMC1992 suivent sa fiche ; ceux du Mega STE, ses
    condensateurs de 4,7 nF. Un accès au YM coûte un cycle d'attente, d'après les
    plans du STE, et non quatre par instruction : `CLR` et `TAS` retrouvent leur
    durée relevée sur STF. Chaque accès aux ACIA attend l'horloge E du 68000, et
    non le premier de l'instruction seulement.
  - *Cartes* : la ligne BUSY de l'imprimante atteint l'entrée du Timer A sur ST
    et Mega ST. L'instruction RESET n'atteint plus le clavier des Mega ST,
    Mega STE et TT. Une adresse vide du Mega STE coûte 128 cycles de bus.
    Le réglage « auto » donne au Mega ST son unique quartz.
  - *Disques* : après une lecture ACSI, les octets qui ne remplissent pas un
    bloc de 16 restent dans la FIFO. La bascule du sens efface l'erreur DMA.
    Le 5380 suit sa fiche sur la perte de BSY, RST et le mode DMA.
  - *Falcon* : la SRAM du DSP reste coupée après un reset jusqu'à la première
    écriture de l'hôte, et Y:$FFC0-$FFFF y retombe. Masque Microwire,
    `$FF893C-$FF893F` et `$FF82C2` en mono suivent les notes d'Atari.
  - *FPU* : les nombres « unnormal » du 68881 sont normalisés avant le calcul.
  - *Série* : CTS est au repos sans câble, /TRxCA n'a plus d'horloge fictive et le
    premier Zero Count du SCC part deux coups plus tard. L'interrupteur VME du
    Mega STE lève l'IRQ3.
  - *Périphériques* : codes de résultat, `ATZ`, `ATH1` et S25 du modem Hayes ;
    `ESC ! # % &`, DEL et CAN de la FX-80 ; CD-ROM, Nova, NetUSBee et MTC.
  Les affirmations sans source passent de 33 à 9 dans le code.
- **Le matériel au plus près du silicium, second passage (2026-12-26)**. Vingt-huit
  documents de plus, dont les équations d'Atari pour sept PAL du Mega STE. Le code change :
  - *Clavier et MIDI* : l'overrun du 6850 suit le schéma du HD6850 (Hitachi) : RDRF reste lu
    à 1 et la lecture de la donnée suffit à l'acquitter. Sur le vrai 6301, `CLI` et `TAP`
    n'ouvrent les interruptions que deux cycles plus tard.
  - *Disquette* : `WRITE TRACK` écrit tel quel l'octet qui suit un `$F7` ; `$FC-$FF` valent
    une marque d'ID et `$F8-$FB` une marque de données.
  - *Mega STE* : un octet lu en ROM remplit la ligne de cache, chaque accès au SCC coûte trois
    cycles d'attente, et tout reset remet le lecteur en double densité.
  - *Son du STE* : le mélange `00` du LMC1992 coupe le YM au lieu de le baisser de 12 dB.
  - *Série* : le SCC démarre bouclage coupé, ne répond plus à l'IACK si WR9 l'interdit, et
    enchaîne deux BREAK sans perdre le second.
  - *SCSI* : le 5380 quitte le mode DMA quand le bus se libère et rend LAST BYTE SENT.
  - *Périphériques* : une chute de DTR raccroche le modem et rend `OK` (défaut `&D2`, comme en
    0.7.9). Bouclage interne et TSR de la carte NE2000, `WAIT` du DSP, FX-80.
  - *Cadences, d'après les temps de GEMBench 6 relevés par exxos* : à 16 MHz, le Mega STE lit sa
    ROM et ses E/S au rythme du bus de 8 MHz (NeoST, comme Hatari, allait 20 à 40 % trop vite). Les
    instructions du 68881 et du 68882 du TT et du Falcon prennent enfin leur temps, d'après les
    tables de Motorola. ROM du Falcon, rafraîchissement de sa mémoire, ST-RAM, ROM et TT-RAM du
    TT, `MOVEM` du 68030. `tools/run_gembench.py` rejoue la comparaison.
  - *Niveau du son DMA* (2026-12-27) : 6,7 dB de moins face au YM sur STE, Mega STE et TT, d'après
    leurs schémas. Hatari garde l'ancien rapport.
  - *Forme de l'écran* (2026-12-27) : l'image couleur des ST, STE et Mega suit le SC1224 d'Atari, à
    1,40 au lieu de 1,60, sur le bureau, en borne, sur le Web, Android et libretro (« Monitor »). Le
    monochrome reste à 1,60 ; TT, Falcon, captures et vidéos ne changent pas.
- **Le matériel au plus près du silicium, troisième passage (2026-12-27)**. Équations des GAL du
  Falcon, manuel « Toolkit » v1.1 et ordres de modification d'Atari, norme du CD-R. Le code change :
  - *ACIA* : chaque machine a son horloge E, 2 MHz sur Falcon, 1 MHz sur TT, 1,6 MHz sur Mega STE à
    16 MHz. L'attente du processeur y est plus courte.
  - *Mega STE et TT* : le bouton reset garde les masques d'interruption du SCU ; seule la mise sous
    tension les efface.
  - *CD audio du Falcon* : 21 dB de moins par l'entrée micro, 6,5 dB de moins par la carte mère,
    d'après les niveaux publiés par Atari.
  Format d'état sauvegardé 102 ; les états antérieurs se relisent.

### ST et STE

- **STE et Mega STE, adresse DMA (2026-12-30)**. `$FF8609` garde ses 8 bits ; un DMA disque au-delà de 4 Mo se perd au lieu de
  revenir en bas de la RAM. Les autres registres du GSTMCU se relisent comme l'attendaient les tests d'Atari.
- **STE, scroll fin (2026-12-30)**. Relire `$FF8265` recale le préchargement de la ligne sur le décalage lu, comme le veut
  le plan du GSTMCU. Cela met fin, par exemple, au mode 336 pixels.
- **ST et STE, ligne de 14 octets (2026-12-30)**. Une bordure gauche ouverte puis refermée trop tard donne une ligne noire de
  14 octets, comme sur les STF de ljbk et de troed ; NeoST en comptait 186. [Relevé](../ATARI_FORUM_MESURES.md#la-ligne-de-14-octets-et-le-classeur-de-2013).
- **ST et STE, couleur 0 en haute résolution (2026-12-30)**. L'encre change une période après la chute de CS, et non à la fin du créneau :
  4 périodes de 32 MHz plus tôt, soit environ 3 pixels, dans les seules lignes de résolution mêlée. [Relevé](../ATARI_FORUM_MESURES.md#cs-et-load-du-shifter-sur-un-vrai-st).
- **ST et STE, HSYNC manqué (2026-12-30)**. Bordure droite ouverte, une impulsion haute résolution sur le HSYNC prolonge la lecture sur une ligne
  noire : 204 + 256 octets, comme sur le STF de ljbk ; NeoST en comptait 226 + 186. [Relevé](../ATARI_FORUM_MESURES.md#hsync-manqué).
  Valeurs d'avant le 2026-12-30 : droite fermée et bascule répétée, NeoST rendait des lignes vides (au lieu de vide, normale à
  160 octets, vide) ; droite ouverte et une bascule, 412 octets (226 + 186) au lieu de 460. Dans Enchanted Land, trois lignes
  en 6 000 trames depuis le démarrage sont passées de 226 à 228 octets, même image finale.
- **ST et STE, écriture dans la ligne affichée (2026-12-29)**. Un mot de l'écran réécrit après sa lecture par le MMU garde son
  ancienne valeur jusqu'à la trame suivante ; NeoST relisait la ligne à sa fin et montrait la nouvelle. La limite suit le relevé de
  ljbk sur 1040 STF, dans les quatre états de réveil. [Relevé et banc](../ATARI_FORUM_MESURES.md#écriture-en-ram-pendant-la-ligne).
  Avant ce correctif, NeoST plaçait déjà la couleur 0 au bon pixel (333 pour une écriture au cycle 416), mais montrait la
  nouvelle valeur du mot dans tous les cas.
- **ST et STE, attente du MFP (2026-12-29)**. Trois cycles pour un accès aligné sur l'horloge à 4 MHz du MFP, lus sur la capture d'un
  STFM par Dio, et quatre pour un départ décalé. Hatari compte toujours quatre. Rien ne change pour un programme en RAM.
- **Blitter du STE (2026-12-29)**. `BLiT_H6a4c` de Cyprian, comparé à la capture de son 1040 STE, rejoint le banc.
- **ST et STE** — Le YM2149 suit les cycles de la machine entre les trames,
  même si le tampon audio change de taille. Changer de modèle à chaud rétablit
  aussi la bonne horloge. Le filtre de sortie du YM sur STE suit désormais
  le circuit RC de U507. Le STE accepte les commandes
  Microwire dont le masque sépare adresse et données, dont celle de *Pacemaker*.
  [Contrôles sur les relevés ST Replay et Sync-Square](../ATARI_FORUM_MESURES.md#signaux-du-ym2149-sur-stfm-et-ste) ·
  [inversions avant et après](#ym2149--inversions-de-sync-square-avant-et-après-le-filtre-u507-2026-12-29).
- **STE et MIDI (2026-12-28)**. La synchro externe (bit 0 de `$FF820A`) rend l'écran noir sur STE et Mega STE, comme sur la
  machine de Steven Seagal. L'ACIA MIDI réglée en 7 bits plus parité rend D7 à 0 et signale l'erreur de parité, selon la fiche MC6850.

### Mega ST et Mega STE

- **Mega ST et Mega STE, horloge et décodage (2026-12-30)**. Lire ou écrire l'horloge attend le signal E du 68000, comme les ACIA.
  Sur Mega STE, écrire `$FF9200`, `$FF9210` ou `$FF9220` provoque une erreur de bus, comme sur STE : même puce, d'après
  les vecteurs de test d'Atari et les schémas.
- **Mega ST : carte SFP004 (2026-12-28)**. Un MC68881 à 16 MHz peut être posé sur le Mega ST (page Machine, `--fpu`, `fpu=1`). Le
  modèle livré reste sans coprocesseur.
- **Mega STE : octets impairs des ACIA (2026-12-28)**. Une écriture d'octet en `$FFFC01`, `03`, `05` ou `07` atteint la puce,
  comme sur STE : la carte porte le même GSTMCU.
- **Mega STE : instruction RESET (2026-12-28)**. Elle arrête le son DMA, remet le processeur à 8 MHz, coupe le cache et
  réinitialise le SCC, d'après le schéma et les équations des PAL.

### TT et Falcon

- **Falcon, bus du COMBEL (2026-12-30)**. La netlist de la puce, publiée par ijor, est maintenant simulée (`tools/combel_sim.cpp`). Elle fixe
  l'attente du PSG, du SCC, de l'horloge et du MFP, la durée des erreurs de bus et l'état de `$FF8007` au reset. Le bit 3 de ce registre
  coupe le blitter. [Résultats et limites](../COMBEL_NETLIST.md).
- **Falcon, VBL et base vidéo (2026-12-30)**. La VBL tombe au début de la synchro verticale (VSS), et non plus au VBB. La base écrite
  avant la première ligne affichée vaut pour l'image en cours. [Preuves](../COMBEL_NETLIST.md#base-vidéo-et-interruptions).
  Détail (`Videl::vblAtLine`) : la VBL tombe au début de la première ligne où le compteur vertical atteint **VSS**, le début
  de VSYNC ([B] schémas rév. A f. 3 et rév. L f. 4 ; [D] même netlist, front descendant de VINT), donc dans la trame qui
  précède ; au début de la trame si le champ n'atteint pas VSS. NeoST la donnait à VBB du 2026-12-09 au 2026-12-30, 3 lignes
  trop tôt en RGB et 11 en VGA. TOS RGB 50 Hz (VSS `$26B`) : ligne 310 sur 313. Une base, un LOF et un défilement fin écrits
  ensemble par la VBL valent pour la même image ([C] Sonolumineszenz, Electric Night : `docs/CASE_STUDIES.md`). Avant, la VBL
  tombait 64 cycles après le rechargement : la base attendait une trame de plus que le défilement fin. [F] Granularité de la
  ligne NeoST. VFC et HHC suivent le faisceau.
- **Falcon, `$FF9200` (2026-12-30)**. L'écriture d'un octet ne lève plus d'erreur de bus : le COMBEL la décode comme la lecture.
- **Falcon, enregistrement audio (2026-12-30)**. Le DMA d'enregistrement écrit toujours des mots de 16 bits, même quand la lecture est en 8 bits.
- **TT (2026-12-30)**. `$FF9000` déplace la cartouche en `$D80000`, comme sur STE. `$FF8609` garde ses 8 bits.
- **TT et Mega STE, SCU (2026-12-30)**. Le premier registre général vaut 0 à la mise sous tension, et les bits 0 inutilisés se relisent
  comme Atari les décrit.
- **Falcon, doublement des lignes en cours de trame (2026-12-30)**. NeoST ne lisait `$FF82C2` bit 0 qu'au début de la trame. Le plasma
  d'Enraged, qui double le haut de l'écran puis arrête, est maintenant centré comme sur un vrai Falcon ;
  le carré bleu de Chaos A.D. n'est plus écrasé.
- **Falcon, flux de mots vers le DSP et démos figées (2026-12-29, 2026-12-30)**. Le recouvrement entre deux
  écritures successives tient compte de la lecture en cache. Le recalage à 2,5 horloges par paire a été retiré le
  30 décembre : trop rapide, il perdait un mot et figeait Warum et Autowaschen Verboten, qui n'en perdent plus.
  À 2 horloges, DSPBench 3.0b donne 2,278 Mo/s en émission (2,343 sur Falcon) et 2,735 Mo/s en réception.
  Knockout avance de nouveau aussi. Le corpus des démos rejoint le palier complet.
  Le format 112 garde son octet, désormais inutilisé. [Essais et limites](../archive/PERFORMANCE_PORT_DSP_2026-12.md#flux-séquentiel-de-mots-vers-le-dsp).
- **Falcon, port hôte du DSP (2026-12-29)**. INIT rétablit immédiatement TRDY
  quand l’émission est vidée. Le 68030 et le DSP voient tous deux le mode DMA.
  La désactivation du port B annule les commandes en attente et conserve les
  données, HCR et IVR. [Contrôles des registres](../DSP56001_HI.md) ·
  [sonde, contrôle différentiel et banc](#falcon-port-hôte-du-dsp--sonde-hiprobe-contrôle-différentiel-et-banc-dsp_lockstep-2026-12-29).
- **Falcon, SCI du DSP56001 (2026-12-29)**. Une impulsion BREAK attend la fin
  du préambule. Une réception engagée se termine même si RE retombe. Le réveil
  tient compte du format et du sens de transmission. Le format 110 conserve
  le départ de la trame et le BREAK en attente. [Dix contrôles](../DSP56001_SCI.md).
  Contrôle différentiel du 29 décembre, avant les changements du port hôte : avec Hatari
  `36a8acf0`, le banc `tools/dsp_lockstep/build.sh` puis
  `build/dsp_lockstep/dsp_lockstep --seeds 150 --insns 5000` relève 2 703 instructions
  divergentes sur 37 749. Le rapport est identique à celui du cœur NeoST `5dc51117b` compilé
  avec le même script de liaison.
  [Comparaison différentielle](../DSP56001_SCI.md#comparaison-différentielle).
- **Horloge du TT (2026-12-29)**. Les trois diviseurs du MC146818A fonctionnent
  avec le quartz du TT. SET annule la mise à jour en cours, y compris après
  reprise d’une sauvegarde au format 108. Le transfert normal dure 65 tics.
- **Falcon030 (2026-12-29)**. Le banc du Crossbar vérifie les onze prédiviseurs
  documentés de l’horloge externe et la cadence des paires stéréo du DMA.
- **Falcon030 (2026-12-28)**. En ST haute sur moniteur monochrome, le VIDEL demande la mémoire
  sept horloges plus tôt, conformément au [relevé de redpixel](../BUS_FALCON_MESURES.md#dates-de-vreq-par-rapport-à-ras0-et-à-de) :
  l’avance en ST haute monochrome passe de 97 à 104 horloges de 16 MHz.
  Les tests couvrent aussi les accès aux registres du VIDEL et les écritures longues au port DSP.

### 68000 et 68030

- **68030 : champs de bits, CHK, CHK2, CMP2, CAS, CAS2 et MOVES (2026-12-28)**. Leurs durées suivent les tableaux du manuel de Motorola, sur TT et
  Falcon. Elles gardaient celles du 68020 : `BFTST` sur registre prenait 6 horloges au lieu de 8. Le manuel indique un maximum de 24 horloges en cache pour `CAS2`, que la comparaison réussisse ou échoue.
- **68030 : adressages complets à déplacement de 16 bits (2026-12-28)**. `(d16,An,Xn)` et `([d16,An]…)` coûtaient deux horloges de
  trop sur TT et Falcon, d'après les tableaux du manuel de Motorola.
- **68000 : `STOP` pas à pas (2026-12-28)**. Un `STOP` exécuté sous trace, ou qui quitte le mode superviseur, prend son exception
  aussitôt. Il attendait le prochain événement de la machine.
- **Durées du 68030 au tableau du manuel (2026-12-27)**. Après MOVE, les autres
  instructions courantes du TT et du Falcon quittent la colonne du 68020, qui
  comptait une horloge de trop par accès mémoire : ADD, SUB, AND, OR, EOR, CMP,
  TST, CLR, NEG, NOT, Scc, LEA, PEA, MOVEM, manipulations de bits. Les décalages ne
  s'allongent plus avec le nombre de bits. GEMBench 6 sur TT : le blitting passe de
  +13 et +17 % à +3 et −4 % du temps réel ; sur Falcon, VDI Graphics de +7 à +2 %.
  Multiplications et divisions suivent les maxima du manuel, DIVS.L et DIVU.L
  séparées. Quelques essais s'éloignent un peu du fer et CoreMark perd 1 % sur Falcon.

### Clavier, MIDI, série et réseau

- **ACIA MIDI (2026-12-29)**. Les changements de longueur, de parité et de
  stops modifient les bits restant à émettre. La parité du caractère reçu
  survit à la reprogrammation du contrôle. Le format 111 conserve ces deux
  informations. [Dix contrôles du MC6850](../MC6850_MIDI.md).
- **EtherNEC et NetUSBee (2026-12-29)**. Le pilote peut lire la FIFO des
  diagnostics de bouclage, produire ou vérifier le CRC et masquer une demande
  d’interruption en attente. La réception conserve les quatre octets de FCS
  dans l’anneau. Le format 109 reprend une lecture de FIFO en cours : FIFO de diagnostic de la RTL8019AS (huit cases et
  position de lecture, bloc de taille fixe).
- **Clavier avec ROM (2026-12-29)**. Le HD6301V1 respecte la désactivation de
  la RAM, les accès au compteur et la sortie P21 du timer. Une erreur de trame
  conserve le dernier octet reçu. Le débit et le réveil série suivent RMCR.
  Le format 107 préserve une écriture du compteur en cours.
- **MFP et disquette (2026-12-29)**. L’USART cadence les mots synchrones selon UCR,
  reconnaît le mot de synchronisation aligné, répète SCR quand le tampon d’émission
  se vide et conserve le mot en vol au format 106. Elle signale un BREAK même pendant un
  débordement. Le banc WD1772 vérifie les cinq impulsions d’index avant l’erreur
  de secteur introuvable en lecture et en écriture.
- **USART synchrone du 68901 (2026-12-30)**. La sonde `MFPSYNC.PRG` (`tools/make_mfp_sync_probe.py`) a été vérifiée sous EmuTOS
  dans NeoST le 29 décembre 2026. Le 30 décembre 2026, la fiche du concepteur ([B] Mostek MK68901, décembre 1982, p. 12-13,
  `Mostek_MK68901_1982-12.pdf`, SHA-256 `3598c321d8530bcbbac26843dadeb308711463ce63e5130d576b226439b9ab15`) a réglé les deux
  questions laissées au grade [F] : SS à un élimine les répétitions du mot de synchronisation, et une donnée différente ne
  remet pas le récepteur en recherche. [Protocole et relevé](../MFP_SYNC_MEASUREMENT.md)
- **SCC (2026-12-28)**. Sur le TT, le port LAN reçoit aussi les trames SDLC dont le champ d’information
  se termine au milieu d’un octet. RR1 et la FIFO de statut indiquent le résidu. Sur les deux voies du SCC,
  RR2B signale les erreurs en scrutation et la commande de remise à zéro de fin de message distingue
  l’état interne de l’émetteur coupé de celui que lit le processeur.
- **Modem : registres S2 à S5 et S12 (2026-12-28)**. Caractère d'échappement, fin de ligne, saut de ligne, effacement et temps de garde
  agissent comme dans le manuel Hayes ; ils étaient seulement relus. `neost-modem-test` les vérifie.
- **ACIA MIDI : parité en 8E1 et 8O1 (2026-12-28)**. Un octet MIDI reçu dans ces formats signale l'erreur de parité quand la fiche MC6850
  l'exige.
- **SCC en mode synchrone (2026-12-28)**. Sur Mega STE, TT et Falcon, le récepteur cherche le motif Monosync ou Bisync
  bit par bit. En synchronisation externe, il se cale sur le front descendant de `/SYNC` ou, selon le mode, sur WR7.
  Le modem pilote cette entrée par DSR. Le SCC émet les caractères de remplissage et calcule les CRC en émission et en
  réception. Sur la voie A du TT, un front de `/SYNC` peut aussi commencer ou terminer une trame SDLC. Le format d'état 104
  conserve la position dans le flux et les CRC. Les états 103 restent lisibles.
- **Clavier : touches tenues pendant le reset (2026-12-28)**. Après `$F1`, l'IKBD renvoie l'appui des touches encore tenues, comme
  la ROM du 6301 et le relevé de Christian Zietz.
- **Clavier : joystick en touches, `$19` (2026-12-28)**. Un feu déjà tenu quand la commande arrive repasse par l'anti-rebond, comme
  dans la ROM du 6301 ; il sortait 10 ms trop tôt. Sur Android, une frappe brève tient trois trames au lieu de six.
- **Joystick : anti-rebond de la ROM du clavier (2026-12-28)**. Une direction part 4 à 5 ms après l'appui, un feu 9 à 10 ms
  (de 0 à 19 ms auparavant, selon la phase), et un appui plus court est filtré, comme avec le vrai 6301. L'émission immédiate
  propre à Utopos et Double Bubble 2000 disparaît. Format d'état 103 ; les états des versions publiées se relisent.
- **Falcon : sonnerie du modem (2026-12-28)**. Un appel entrant sur le port série lève GPIP6 du MFP, comme le câble le Service Guide.
  Sur Mega STE la broche n'est reliée à rien : aucun effet, d'après son schéma.
- **SCC : parité en fin de BREAK (2026-12-28)**. En parité impaire, le caractère nul laissé par un BREAK porte Parity Error (UM0109, p. 98).
- **Clavier : cadence de la liaison (2026-12-28)**. Un octet du clavier met 10 267 cycles du bus à arriver, selon le quartz de
  4 MHz du 6301, au lieu de 10 240.

### Disquette, disques durs et CD-ROM

- **Disquette (2026-12-30)**. READ TRACK rend `$14` pour le premier octet de synchro, comme les disquettes relevées ; quatre
  synchros de suite cachent l'ID d'un secteur, sept le montrent.
- **Veille IDE du Falcon (2026-12-29)**. Chaque disque répond à CHECK
  POWER MODE selon son état et peut passer en veille après inactivité.
  SLEEP libère le bus après acquittement. Le format 113 conserve le délai
  et la phase du sommeil. Les états antérieurs restent lisibles.
  Le 29 décembre 2026, les nouvelles assertions de veille dans
  `tests/falcon_ide_logic.cpp` ont reproduit 25 échecs avant correction.
- **Lecture CD-ROM (2026-12-29)**. Deux commandes visant le même secteur
  peuvent désormais demander des champs différents sans récupérer les
  octets de la commande précédente. READ CD sait interroger la position
  pendant la lecture audio. Le lecteur distingue les champs réservés
  ATAPI des options SCSI et refuse les transferts de format incompatible.
- **Tiroir du lecteur CD (2026-12-29)**. Après rechargement du disque
  par le pilote, une notification `06 28 00` signale le passage à l’état
  prêt. MECHANISM STATUS distingue le tiroir vide fermé du tiroir ouvert.
- **CD-ROM (2026-12-29)**. Une liste MODE SELECT invalide conserve le
  volume précédent. MODE SENSE distingue maintenant le tiroir ATAPI vide
  du tiroir ouvert. Une limite de transfert d’un octet ne bloque plus le
  pilote. Le 29 décembre 2026, le banc `tests/cdrom_logic.cpp` a été étendu pour
  réinjecter les paramètres annoncés par MODE SENSE dans MODE SELECT, puis
  relire les réglages. Le premier passage sur l’ancien lecteur a produit
  16 échecs. Deux autres contrôles ont ensuite reproduit une demande de
  transfert de zéro octet sur le port IDE. [Dix contrôles et sources](../CDROM_MODE_PAGES.md).
- **IDE du Falcon (2026-12-29)**. SET FEATURES refuse les modes de transfert
  absents du disque et du CD. Le CD refuse également les commandes ATA de
  cache et d’énergie non annoncées. Un transfert DMA ou avec recouvrement
  est refusé après les 12 octets du paquet, sans exécuter la commande. [Protocole](../FALCON_BRINGUP.md#disque-ide).
- **STE (2026-12-28)**. En écriture, le DMA précharge les 32 premiers octets en mémoire
  avant la commande ACSI. Un changement du tampon en RAM ne les écrase plus. Les sauvegardes
  au format 105 conservent ces octets et NeoST relit les états précédents.
- **Falcon : DMA disque (2026-12-28)**. `$FF8606` rend l'état que décrit Atari (FIFO non vide, sens, bits hauts nuls), et son
  bit 5 écrit en mémoire une FIFO incomplète.
- **Disquette sur STE, Mega STE et TT (2026-12-28)**. Un octet dure 256,34 cycles du bus, selon l'horloge du schéma, au lieu
  de 256 : le reste de chaque conversion passe à l'événement suivant, comme déjà sur Falcon.

### Bureau, page web et libretro

- **Version web, Enraged (2026-12-30)**. La démo d'Avena et Digital Chaos (1995) rejoint la liste, archive d'origine inchangée.
- **libretro, `.gemdos` (2026-12-30)**. Le cœur ouvre un dossier `.gemdos` ou son archive comme disque dur GEMDOS.
  [Mode d'emploi](../LIBRETRO.md).
- **Windows : rasters à 8-30 images par seconde (issue n° 49, 2026-12-29)**. Huit traces de diagnostic relisaient l'environnement de
  l'hôte pendant l'émulation, à chaque écriture de palette ou de synchro, à chaque ligne ou trame. Sous Windows, ce coût croît avec
  le nombre de variables. Elles le lisent une fois. Reproduit sur Mac avec 1 000 variables : 94 images par seconde avant, 552 après,
  comme avec deux variables. `tests/env_lookup_logic.cpp` refuse toute lecture pendant l'émulation, sur les six modèles.
- **Clavier à l'écran (2026-12-28)**. F1 à F10 sont des parallélogrammes penchés, comme sur l'Atari, dans la fenêtre Keyboard et dans
  RetroArch. La fenêtre Keyboard prend aussi les largeurs de touches du dessin d'Atari.
- **Langue du TOS et clavier (2026-12-28)**. À droite du modèle, un menu choisit la langue parmi les images TOS et EmuTOS
  présentes, et parmi les langues que TOS 4 contient. NeoST change d'image ou écrit la NVRAM, puis redémarre. Changer de modèle
  garde la langue. La fenêtre Keyboard porte les légendes lues dans le TOS chargé, au lieu de celles d'un clavier américain.
  Chaque touche a été frappée, sans puis avec Shift, dans 46 images TOS et EmuTOS, et le caractère tapé est celui affiché.
  Corrigé en passant : EmuTOS français gardait un clavier américain sur Falcon, et avec TOS 4 le clavier de l'hôte ignorait la
  langue choisie. Le clavier virtuel de RetroArch montrait toujours la première table de la ROM, l'américaine, avec TOS 4 et
  EmuTOS 512 Ko.
- **Bureau : forme de l'image au choix (2026-12-28)**. Le menu Display › Picture shape et la page Screen proposent sept formes pour
  l'image couleur des ST, STE et Mega : SC1224 (1,40, par défaut), téléviseur NTSC (1,22) ou PAL (1,47), 4:3, 1,50, pixels carrés (1,60)
  et 16:9, plus un curseur de 1,20 à 1,80. L'image reprend toute la place à chaque choix, avec Auto zoom ou sans, en borne aussi.
  Réglage gardé dans `neost.cfg` (`picture_ratio`). Parcours `picture-shape` de `run_gui_windows.py`.
- **Windows : cadence du bureau (2026-12-28)**. NeoST demande une résolution de 1 ms au minuteur pendant toute la
  session, et non plus seulement quand une sortie MIDI est ouverte. Sans elle, une image sur deux pouvait sauter :
  environ 30 images par seconde sans sortie MIDI (issue n° 48, signalée par copsonit).

### Linux/m68k

- **NatFeats : adresses physiques du noyau (2026-12-27)**. NeoST traduisait par la
  MMU des pointeurs que Linux/m68k donne déjà en physique ([D] ARAnyM
  `NATFEAT_PHYS_ADDR`). Sur TT et sur Falcon à 68040, où le noyau loge en TT-RAM,
  la console `debug=nfcon` se taisait ; elle suit maintenant le démarrage jusqu'à
  `/init`. `--nat-forwards` et les ports publiés du bureau atteignent aussi
  l'Ethernet NatFeat, qui les ignorait.
- **Linux/m68k : Ethernet NatFeat (2026-12-27)**. Le noyau fourni active
  `CONFIG_NFETH` et `run_linux.py --net` s'en sert à la place de l'EtherNEC :
  réception par interruption, port cartouche libre. SSH vérifié sur Falcon030,
  Falcon à 68040 et TT.
  Essai du 2026-12-27 sur `falcon040`, 512 Kio par SSH en temps Atari : 7 à 12 s en émission et 8,5 s en
  réception par NatFeat, 8 s et 8 s par l'EtherNEC (`CONFIG_ATARI_ETHERNEC`, NE2000 interrogée par le timer,
  `--ethernec --nat`) ; ping moyen 11 ms par NatFeat contre 17 ms par l'EtherNEC.

### Bancs, sources et CI

- **Banc des lignes truquées (2026-12-30)**. `tools/check_ljbk_lines.py` rejoue les programmes de ljbk et juge 174 verdicts, tirés de ses
  relevés sur STF et de ceux de MiggyMog sur STE.
- **Fiches relues (2026-12-30)**. MFP, YM2149, HD6301, Shifter et FIFO DMA : plusieurs hypothèses remplacées par la fiche d'origine
  ou un schéma relevé sur la puce.
- **Sortie WAV headless (2026-12-29)**. La première trame après chargement
  reprend la fraction d’échantillon à partir de l’horloge émulée. Le banc
  CD du TT compare maintenant tous les échantillons des deux canaux.
- **Sources et sonde SDMA (2026-12-29)**. Les 26 citations D encore sans
  révision indiquent désormais leur source précise. Le contrôle automatique
  refuse aussi le retour des anciennes lacunes. La [sonde SDMA](../FALCON_BRINGUP.md#octets-pairs-du-compteur-sdma)
  compare les lectures par octet, mot et long du compteur sur Falcon.
- **Banc différentiel du DSP (2026-12-29)**. Une exécution isolée retrouve
  désormais la trace obtenue en série. L’option `--tos-bcr` reproduit le
  réglage initial du registre d’attente par les chargeurs de TOS 4.04.
- **Tests silencieux (2026-12-28)**. Les parcours pilotés du bureau avec `--run-frames` ou `--heat-at` ne jouent
  plus les bruits de disquette sur les haut-parleurs. Les sorties MIDI de l’hôte restent fermées et les captures
  vidéo conservent le son de l’Atari.
- **Étalons reposés (2026-12-28)**. Causes isolées en remettant chaque ancien modèle seul. L'octet du contrôleur de disquette, à 256,34 cycles au
  lieu de 256, déplace la phase de `dmasnd_poll` et une trame de Vroom (TOS 1.62). Le rythme du clavier change Vroom (TOS 2.06) et Rainbow Islands :
  joystick daté une trame plus tard, la partie s'accorde avec Hatari à 0,00 %, contre 0,02 %.
- **CI de la page web (2026-12-27)**. Le contrôle des menus attendait huit démos
  dans `/disks/` ; la Megademo est passée à un lien le 24 décembre et la CI échouait
  depuis. La liste attendue vient maintenant du manifeste livré. L'étape portait le nom
  de FreeMiNT, dont le disque démarrait pourtant : elle dit maintenant ce qu'elle teste.
- **CI Steem SSE (2026-12-27)**. SourceForge a remplacé le module libretro 4.2.1 R2 par
  le R4 : adresse et SHA-256 mis à jour. Les mesures publiées restent celles du R2.
- **Trois questions closes sans changement (2026-12-27)**. NFSR du blitter : le
  schéma ST-4082 donne raison à NeoST contre le manuel. *Infinite Live of the
  Blitter* : le nuage de points et le scroll qui clignote viennent d'une
  interruption de la démo. *Punish Your Machine* : le logo devant le texte est
  voulu.

### Relevés d'avant et d'après, par banc

Valeurs d'avant et comptes rendus de banc retirés des documents de sous-système, qui ne gardent que l'état courant. Chaque
titre nomme l'entrée qu'il complète.

#### YM2149 : inversions de Sync-Square avant et après le filtre U507 (2026-12-29)

Inversions par demi-seconde de la voie A (Sync-Square de Tattersall), trois fenêtres consécutives de NeoST, avant et après ce
correctif (29 décembre 2026) :

| Machine et période | Prise [A] | Avant | Après |
|---|---:|---|---|
| STFM / ST `$F1` | 194 | 194, 196, 193 | 194, 194, 194 |
| STFM / ST `$F2` | 420 | 420, 421, 423 | 420, 420, 420 |
| STE `$F1` | 252 | 258, 259, 257 | 250, 251, 250 |
| STE `$F2` | 500 | 509, 510, 509 | 504, 503, 503 |

[Relevés](../ATARI_FORUM_MESURES.md#signaux-du-ym2149-sur-stfm-et-ste)

#### Falcon, port hôte du DSP : sonde HIPROBE, contrôle différentiel et banc dsp_lockstep (2026-12-29)

Lectures d’ISR de la sonde `HIPROBE.PRG` sous TOS 4.04 dans NeoST, même disquette, avant et
après la correction (rejeu dans l’émulateur, pas une mesure sur Falcon) :

| Rejeu | Repos | TXL 12 | TXL 34 | INIT | INIT et TREQ | HM 01 | HM 10 | HM 11 | Retour HM 00 |
|---|---|---|---|---|---|---|---|---|---|
| Avant correction | 06 | 02 | 00 | 00 | 82 | 02 | 02 | 02 | 02 |
| Après correction | 06 | 02 | 00 | 00 | 86 | 46 | 46 | 46 | 06 |

Le bit 2 distingue TRDY de TXDE (bit 1). Le bit 6 est DMA. Le bit 7 est HREQ.
[Sonde du port hôte](../DSP56001_HI.md#sonde-du-port-hôte).

Contrôle différentiel contre Hatari `36a8acf0`
(`build/dsp_lockstep/dsp_lockstep --seeds 150 --insns 5000`), par variante temporaire du
modèle. Les instructions exécutées changent quand une lecture, une condition de branchement
ou une interruption diffère.

| Variante de contrôle | Instructions comparées | Divergences |
|---|---:|---:|
| Avant les changements du port hôte | 37 749 | 2 703 |
| Modèle actuel | 37 015 | 2 729 |
| Sans le masque de PBC | 37 016 | 2 728 |
| Sans les deux indicateurs DMA | 37 748 | 2 707 |
| Sans le masque de PBC ni les indicateurs DMA | 37 749 | 2 706 |
| Sans ces deux changements, le reset individuel et la correction de TRDY | 37 749 | 2 703 |

La dernière variante reproduit le rapport initial octet pour octet.
[D] Hatari `36a8acf0`, `src/falcon/dsp_cpu.c:1381–1388` conserve tous les bits
de PBC (graine 6, instruction 6). Son `src/falcon/dsp_core.c:1065–1092`
ne propage pas HM aux indicateurs DMA (graine 64, instruction 715).
Ces variantes temporaires isolent les causes de changement du rapport.
Elles ne justifient aucune promotion au grade A.
[Contrôle différentiel](../DSP56001_HI.md#contrôle-différentiel).

Banc `dsp_lockstep` : les deux DSP sont recréés avant chaque graine. Le reset seul laissait
des valeurs du SSI influencer le cas suivant. Avant correction, les traces 84 et 85
différaient selon que les essais précédents avaient tourné ou non.
[Rejouer une graine isolée](../DSP56001_HI.md#rejouer-une-graine-isolée).

#### Falcon : cycles de bus du 68030, valeurs d'avant (2026-12-05 → 2026-12-31)

Histoire retirée de [`docs/FALCON_BRINGUP.md` § « Cycles de bus du 68030 »](../FALCON_BRINGUP.md#cycles-de-bus-du-68030) :

- Rangée « ST-RAM et ROM, processeur à 8 MHz » : 4 horloges de 8 MHz ([A] captures de redpixel, ID 8, 9 et 11) ; 3 avant le 2026-12-28.
- NemBench, rapport True Color sur monochrome après la loi du retard (2026-12-28) : 0,767 en lecture, 0,756 en écriture et
  0,760 en copie, contre 0,748 à 0,751 sur la machine (0,831, 0,789 et 0,799 avant). Les débits eux-mêmes sont à 1,3 % près,
  sauf la copie, 4 à 5 % trop lente (juste depuis le 2026-12-31 :
  [`docs/PERFORMANCE.md` § « Recouvrement des instructions du 68030 »](../PERFORMANCE.md#recouvrement-des-instructions-du-68030)).

Reste également [F] le recouvrement d'une écriture par l'instruction suivante
([B] UM § 11.5 règle 3a, compté en entier). Deux opérandes consécutifs en mémoire (MOVEM,
CMPM `(An)+,(An)+`) comptent chacun leurs deux horloges de table depuis le 2026-12-05 : le
cœur numérote ses transferts d'opérande (`Moira::operandSeq`) ; avant, le second passait pour
la suite du premier, 2 horloges de trop.

MOVEM suit sa ligne du manuel depuis le 2026-12-26 ([B] UM § 11.6.7, p. 11-39) : 8 + 4n en lecture, deux
attentes par registre absorbées par le calcul interne ; 4 + 2n plus les attentes en écriture. Moira compte
4 + 4n : l'adaptateur corrige les attentes du bus. Le calcul d'adresse est dans la table du cœur depuis le 2026-12-27.

#### Falcon : coprocesseur et GEMBench 6, avant et après (2026-12-26 → 2026-12-28)

Jusqu'au 2026-12-26, une instruction du MC68881 ou du MC68882 ne coûtait que ses cycles de bus. `src/io/FpuTiming.hpp`
applique maintenant le chapitre 8 du manuel ([B] MC68881/MC68882 UM, 1987).
[A] rapporté, « Float Math » de GEMBench 6 : 7,33 s sur le Falcon d'exxos, 7,19 s dans NeoST (0,15 s avant).

`python3 tools/run_gembench.py` joue GEMBench 6.08 sous les ROM d'Atari et compare ses temps à ceux d'exxos ([A] rapporté,
[sources](../HARDWARE_SOURCES.md#gembench-6--les-machines-dorigine-dexxos)). Falcon de série, TOS 4.04, 2026-12-28
(« avant » : 2026-12-27, sans la loi du retard ni le
[recouvrement des instructions](../PERFORMANCE.md#recouvrement-des-instructions-du-68030)) :

| Essai | Fer | NeoST | Écart | Écart avant |
| --- | ---: | ---: | ---: | ---: |
| ROM | 47,88 s | 48,34 s | +1,0 % | +1,0 % |
| RAM | 18,83 s | 18,55 s | −1,5 % | −4,7 % |
| Virgule flottante | 7,33 s | 7,19 s | −2,0 % | −2,0 % |
| GEM Dialog Box | 9,37 s | 9,18 s | −2,0 % | −2,4 % |
| VDI Text | 9,70 s | 9,50 s | −2,1 % | −2,2 % |
| VDI Graphics | 10,72 s | 10,76 s | +0,4 % | +2,1 % |
| VDI Enquire | 13,22 s | 13,67 s | +3,4 % | +2,3 % |
| Sept autres essais | | | 2 % au plus | 2 % au plus |

#### TT : cadences de GEMBench 6, avant et après (2026-12-26 → 2026-12-31)

[A] rapporté, GEMBench 6 d'exxos (`python3 tools/run_gembench.py`). « Sans cache » : jeu TTNOCACH ; « avec » : TT16MED,
programme en TT-RAM. Écarts de NeoST au fer, relevé du 2026-12-28, et entre parenthèses relevé du 2026-12-26 (« avant ») :

| Essai | Sans cache : écart (avant) | Avec caches : écart (avant) |
| --- | ---: | ---: |
| Texte, effets, petits caractères, graphiques, défilement, texte justifié | −2,6 à −4,2 % (−32 à −39 %) | −3,6 à +1,2 % (−11 à −32 %) |
| RAM | +3,9 % (+39,8 %) | +3,0 % (+13 %) |
| ROM | +12,2 % (−36,9 %) | −9,0 % (−58,6 %) |
| Fenêtres GEM | −7,4 % | +0,3 % (+20,7 %) |
| Blitting | +3,3 % (+13,1 %) | −13,5 % (+17,2 %) |
| ALT-RAM | | −15,1 % (−30 %) |
| Virgule flottante | −22 % (−67 %) | −51 % (−99 %) |

Le lot du 2026-12-31 (queue des copies de mémoire à mémoire) a déplacé trois écarts du TT avec caches : VDI Enquire
−3,2 → −4,8 %, VDI Graphics −3,6 → −4,3 %, Blitting −13,5 → −15,0 % (`KNOWN` de `tools/run_gembench.py`). Le tableau de
[`docs/TT_BRINGUP.md` § « Cycles de bus du 68030 »](../TT_BRINGUP.md#cycles-de-bus-du-68030) ne garde que les valeurs courantes.

#### TT : banc BUS030, avant et après les cycles de bus du 68030 (2026-12-26)

Banc `BUS030.PRG` sous TOS 3.06 (programme en TT-RAM par les drapeaux de l'en-tête), horloges par tour :

- à l'arrivée des cycles de bus du 68030 : 4 lectures de ST-RAM, cache de données coupé, 37,8 → 111,8 ; `move.l (a3),(a4)` en TT-RAM 21,9 → 22,9 ;
- `python3 tools/run_bus030_bench.py --machine tt` (2026-12-26, TOS 3.06, 60 Hz) : 4 lectures de ST-RAM 105,1 (112,9 avant) ; `move.l (a3),(a4)` en TT-RAM 26,3 (23,2 avant).

`docs/TT_BRINGUP.md` ne garde que les valeurs du 2026-12-26 (105,1 ; 26,3 ; 38,3 ; 20,1).

#### TT : juge NetBSD, recalages (2026-12-04 → 2026-12-30)

L'[archive de la série 0.7](../archive/CHANGELOG_0.7.md) dit déjà « Le juge NetBSD du TT, en échec depuis 4e7be68e, est
recalé », sans les chiffres.

- Résultats des juges de `tools/run_os_judges.py` relevés le 2026-12-04 (HDDRIVER 13.02 démo, FreeMiNT 1.19, NetBSD 11.1/atari) ; Linux 7.3 sur TT le 2026-12-09.
- NetBSD 11.1/atari sur TT : il a fallu corriger le 68030, une faute de prefetch sur la cible d'un RTE ne portait ni le bon SR ([C] contrat de NetBSD) ni l'adresse de l'étage B ([B] MC68030 UM § 8.2 ; `extern/moira/NEOST_VENDOR.md`, `docs/CASE_STUDIES.md`).
- Depuis les cycles de bus du 68030 (4e7be68e), le root device arrive vers la trame 2 650 au lieu de 2 020 et le ramdisk se lit en ~80 s au lieu de 24 : le pilote relance READ SECTOR 0,54 ms après l'IRQ, contre 0,9 ms entre deux secteurs, et un secteur sur douze environ attend un tour (interruptions intercalées).
- Juge recalé le 2026-12-05 (10 300 trames), puis le 2026-12-30 (14 000) : le ramdisk se lit désormais en ~119 s d'après les dates du noyau (16,95 à 135,59), sans panne. Cause non recherchée (`TODO.md`, « NetBSD sur TT : lecture de disquette ralentie »).
