# Cas tranchés — diagnostics de terrain

(c) 2026 VERHILLE Arnaud.

Les cas dont le comportement est **expliqué** (jeux, démos, TOS, systèmes, programmes de test), avec la recette pour les
reproduire. À ouvrir **avant d'instrumenter un titre** : il est peut-être déjà tranché.

- Chercher le titre : `rg -n -i NOM docs/CASE_STUDIES.md`. L'[index](#index-des-cas) donne le verdict en une ligne et
  renvoie à la section quand le cas est long. Il ne couvre pas tout : Lemmings (menu et parcours), Cubase Lite, Magic
  Pockets, Fuzion, Lethal Xcess sur STE, shforstv, Ika, Infinite Live, Punish Your Machine, Beams sur le web et Monkey
  Island n'ont que leur section (`grep -n '^#' docs/CASE_STUDIES.md`).
- Ce qui reste ouvert est dans [`../TODO.md`](../TODO.md).
- Les traces, captures, scripts et sources instrumentées des passes antérieures au 2026-12-09 n'existent plus (purge de
  `build/`). Les recettes citées les refont quand le cas en donne une.

Verdicts, liste fermée (quelques lignes de l'index disent « sans verdict de la liste »). Hors « corrigé », ces cas sont les plus coûteux à re-diagnostiquer, d'où leur place ici plutôt
qu'à la corbeille :

- **corrigé** — c'était un bug de NeoST, il ne l'est plus ;
- **fidèle** — ce n'était pas un bug : Hatari ou le vrai matériel font pareil, le programme ou la ROM sont en cause ;
- **défaut du média** — image abîmée, tronquée, incomplète, ou binaire mal construit ;
- **défaut de recette** — machine, RAM, ROM, disquette ou entrée inadaptées dans l'essai, ou comparaison mal posée ;
- **non reproduit** — le symptôme rapporté ne revient pas ; la ligne dit à quelle condition rouvrir.

## Index des cas

| Cas | Verdict | Piste / renvoi |
|-----|---------|----------------|
| **what.if.game (Sync, Silly Venture 2022)** : écran « This is a preview » sans fin (2026-12-26) | **Corrigé avant publication : la démo l'emporte sur la fiche du YM2149.** Son chargeur met R7 à 0, puis choisit le lecteur par R14 ($FD, $FB). La fiche dit alors le port A en entrée, lignes hautes ([B] § (3) p. 6). Appliquée, cette règle ne laisse aucun lecteur choisi : la démo attend encore à la trame 15 000. Or elle est faite pour le fer. NeoST pilote donc les lignes quel que soit R7. | Garde : étalon `whatifgame` et `tests/psg_reset_logic.cpp`. [F] Mécanisme électrique : à trancher par la tension d'IOA1 sur un vrai ST, R7 = 0 et R14 = $FD. `overscan_demos` changeait aussi avec cette règle. |
| **Snork (Futur Minds), écran *T.S.K.*** (disque 2 ; 2026-12-17) | **Défaut du média** : fichier 7 abîmé dans l'image, le dépacteur sort de sa plage | [Détail et recette](#snork-écran-tsk--fichier-abîmé-dans-limage-2026-12-17) |
| **Delirious Demos IV (M.C.S.), écran *Vodka*** (disque A ; 2026-12-16) | **Défaut du média** : octets de Vodka abîmés, Hatari plante au même endroit | [Détail et recette](#delirious-demos-iv-écran-vodka--octets-abîmés-dans-limage-2026-12-16) |
| **Tests BLiTTER de Cyprian** (STE ; 2026-12-10) | **Corrigé** : écritures palette du blitter datées au milieu de l'accès | [Détail et recette](#tests-blitter-de-cyprian--écritures-palette-du-blitter-datées-au-milieu-de-laccès-2026-12-10) |
| **Beams** (tSCc 2005, Falcon030 ; 2026-12-09) | **Corrigé** : l'horloge du 68030 restait figée après chaque blit HOG | [Détail et recette](#beams--horloge-du-68030-figée-après-un-blit-hog-2026-12-09) |
| **Barbarian II (Palace), Automation 69 partie 2** (`A_069_2.ST`, CRC32 `ac67b8a2`, 2026-12-06) | **Fidèle.** Sur **STE, TOS 1.62 UK, 1 Mo**, l'option **1** rend la main au bureau GEM, avec ou sans disque GEMDOS. Même résultat [D] sous Hatari `36a8acf0`. Sur **ST, TOS 1.04 UK, 1 Mo**, NeoST atteint le niveau 1 environ 35 secondes après la sélection. [F] La cause exacte du retour au bureau reste inconnue. | La fiche **Compatibility** dans **Floppies** propose le profil testé sur STE avec TOS 1.62 UK. Reproduction : `neost-headless roms/tos104uk.img --machine st --mem 1m --disk IMAGE --disk-ro --keys-at 1800 1 --key-hold 8 --frames 3600`. |
| **Beach Volley, Automation 274** (`A_274.ST`, CRC32 `17f2b862`) | **Défaut de recette.** L'entrée **1** ouvre l'intro « Vapour presents », qui attend une touche. Même écran à la trame 3 600 sous Hatari [D] `36a8acf0`, en ST, TOS 1.04 FR et 1 Mio. Le bouton de tir ne quitte pas cet écran lors de l'essai. | **Espace** ou **Entrée** quitte l'intro. Attendre le choix **F1** (un joueur) ou **F2** (deux joueurs). Match vérifié avec `--scancode-at 1500 2 --scancode-at 3800 39 --scancode-at 7000 3b --joy-at 8500 80 --joy-at 8510 00 --key-hold 8 --frames 10500`. |
| **Operation Wolf, Automation 37** (`A_037.ST` LGD, CRC32 `5717580c`) | **Défaut du média.** Le logo Ocean reste à l'écran pendant que le chargeur tente de lire les pistes 80 à 82. Cette image de 720 Kio contient les pistes 0 à 79 (9 secteurs, deux faces). Hatari [D] `36a8acf0` renvoie aussi « record not found » dès la piste 80 et montre le même logo aux trames 5 000 et 9 000. | **Floppies → Compatibility** signale les pistes absentes. La [réédition Automation 37 v2 de D-Bug](https://d-bug.me/news.php), convertie en ST (CRC32 `85ec441d`, 82 pistes), atteint l'écran titre dans NeoST sur ST, TOS 1.04 FR et 1 Mio. Au premier menu, choisir le jeu avec **Maj+1** ou **1 du pavé numérique**. Au nouveau menu Automation, appuyer sur **1** en haut du clavier. Reproduction du blocage avec l'image LGD d'origine : `--disk-ro --scancode-at 1500 6d --scancode-at 3600 39 --key-hold 8 --frames 9100`. |
| **NetBSD 11.1/atari (TT) : « panic: MMU fault » au premier `init`** (2026-12-04) | **Corrigé : le 68030 de Moira datait mal un défaut de prefetch.** Le RTE de `rei` (PC `$25AE`) rend la main à `init` sur une page pas encore établie ; le prefetch faute. [B] MC68030 UM § 8.2 p. 8-27 : la trame longue porte l'adresse de l'étage B en SP + $24 ; le SR et le PC empilés (SR chargé par le RTE, PC = cible) sont [C], contrat du gestionnaire de NetBSD, le manuel ne les fixant pas. Moira y mettait 0 et remettait les registres d'avant le RTE (SR superviseur) : NetBSD (`atari/locore.s`, `Lbe4`) prenait la faute pour une faute du noyau à l'adresse 0. Après : `init`, l'installeur et un shell. Avant, une autre panique (v = 4, `fddone`→`bufq_peek(NULL)`) vient de NetBSD lui-même quand deux lecteurs de disquette répondent : `--drive-b off`. | `extern/moira/NEOST_VENDOR.md` ; selftest `tt_mmu030`, cas 3 ; `tools/run_os_judges.py --only netbsd-tt` ; [guide TT](TT_BRINGUP.md#systèmes-et-pilotes-réels) |
| **NetBSD 11.1/atari (Falcon) : ramdisk de sysinst chargé à un secteur par tour** (2026-12-05) | Sans verdict de la liste : intervalle entre secteurs égal au formatage de TOS [C] et à Hatari (source lue, oracle non lancé) ; [F] sur un vrai Falcon. | [Détail et mesures](#netbsd-sur-falcon--ramdisk-à-un-secteur-par-tour-2026-12-05) |
| **TOS 4.04 sans horloge** : retour au reset pendant l'attente du bit UIP | **Corrigé** par l'horloge DS1287 | [Détail](#tos-404-sans-horloge--attente-du-bit-uip-et-reset-par-le-pilote-du-curseur) |
| **EPlay 1.69** (AERA, Falcon ; 2026-12-04) et **SSI du DSP** (Hmmm, Lockup, Chaos A.D. ; 2026-12-05) | **Corrigé** : émission du SSI chargée au début du créneau ; demandes en niveau, premier mot sur la voie gauche | [EPlay](#eplay-169--émission-du-ssi-chargée-au-début-du-créneau-2026-12-04) ; [SSI](#ssi-du-dsp--demandes-en-niveau-et-ordre-des-voies-hmmm-lockup-chaos-ad--2026-12-05) |
| **Démos Falcon et TT, critère de l'auteur (« démos rasters complexes sans erreurs »)** (2026-12-04) | Bilan de 39 titres : § [Démos Falcon et TT](#démos-falcon-et-tt--verdicts-titre-par-titre). 36 sans défaut visible (Monscape compris), dont cinq balayages que Hatari rend faux ; sept défauts corrigés (lecteur courant GEMDOS sous TOS 4, largeur du VIDEL, handshake DMA → DSP tenu, octets pairs du DMA à $00, Fread non signé sous TOS 4, NVRAM et INF du Falcon, TT-RAM de tiers) et un outil (`--desk-mode`, Cycedelic Knockout) ; Dynamite (TT) et TT-Highres fidèles ; musique de Lockup résolue le 2026-12-05 (premier mot du handshake à 32 MHz) ; Entracte (cycles du 68030) non résolue. | `tools/run_falcon_demos.py --corpus DIR` |
| **Monscape (Escape, TT, ECL) : « unknown word 'ß´penter' » au lancement** (2026-12-04) | **Fidèle : la démo échoue quand sa basepage tombe à `$01007A2E` (2 modulo 4) en TT-RAM, Hatari aussi.** Lancée par le bureau (INF), elle passe après les allocations du bureau en TT-RAM ; même échec lancée depuis la disquette par le bureau, donc indépendant du disque GEMDOS hôte. Depuis `AUTO` (basepage `$01000004`) ou sans TT-RAM, le paysage voxel tourne, chez NeoST comme chez Hatari. [F] Hypothèse : le Forth de la démo suppose une basepage alignée sur 4 ; non vérifié dans ses sources. | `neost-headless roms/tos306uk.img --machine tt --mem 4m --tt-ram 4m --mono --scancode-at 800 57 --disk COPIE.st` (MONSCAPE.PRG dans AUTO) |
| **Warum** (Lazer 1993, démo Falcon ; 2026-12-04) | **Corrigé** : le 68030 écrivait au port hôte du DSP plus vite que sur la machine | [Détail et recette](#warum-et-cinq-autres-démos-falcon--le-68030-écrivait-trop-vite-au-port-hôte-du-dsp-2026-12-04) |
| **Autowaschen Verboten**, **Hmmm**, **Papa Was A Bladerunner**, **EKO System**, **Sonolumineszenz 1.2** (démos Falcon ; 2026-12-04) | **Corrigé, même cause que Warum** : Autowaschen 34 mots écrasés → 0 ; Hmmm un mot écrasé par trame → 0 ; Papa un écrasement → 0 ; EKO System, aucun écrasement relevé, écran en bandes → net ; Sonolumineszenz 14 725 écrasements → 0 | [Détail et recette](#warum-et-cinq-autres-démos-falcon--le-68030-écrivait-trop-vite-au-port-hôte-du-dsp-2026-12-04) |
| **Sonolumineszenz 1.2** (titre défilant après le logo Avena) et **Electric Night** (Dune 2016, 3D et remerciements) : saccades, objets qui scintillent, texte en double (2026-12-09, précisé le 2026-12-30) | **Corrigé : la VBL du VIDEL part de VSS, avant le rechargement du compteur vidéo** (`Videl::vblAtLine` ; elle était posée à VBB du 2026-12-09 au 2026-12-30). NeoST donnait la VBL 64 cycles après le repli du compteur vertical, où la base est relue : la base écrite par la VBL attendait une trame, le défilement fin et LOF non. Sonolumineszenz sautait de 16 pixels en arrière une trame sur 16 ; Electric Night affichait une image sur trois en cours de dessin. | § [Sonolumineszenz et Electric Night](#sonolumineszenz-et-electric-night--vbl-du-videl-datée-de-vss-2026-12-09-précisé-le-2026-12-30) ; modèle : [VIDEL](FALCON_BRINGUP.md#videl) |
| **MetaDOS sur le SCSI du TT** : un mot long périmé lu sur le CD-ROM sous TOS 3.06 (2026-12-04) | **Corrigé** : cache de données rempli en rafale depuis la ST-RAM | [Détail et recette](#metados-sur-le-scsi-du-tt--cache-de-données-rempli-en-rafale-depuis-la-st-ram-2026-12-04) |
| **CD LGD Automation `A_195`, entrée 3** : 24 bombes en boucle sur le menu (2026-11-26) | **Fidèle** : interruption parasite du MFP, course d'un cycle, conforme à la fiche | [Détail et recette](#automation-a_195-entrée-3--interruption-parasite-du-mfp-vecteur-24-2026-11-26) |
| **CD LGD, arrêts du CPU au lancement d'une entrée** (Automation 066, 124, 131, 206, 224, 258, 283, 290, 304, 338, 412, 481 ; Medway 017, 104 ; 2026-11-26) | **Fidèle** : le programme lancé plante, double faute comme Hatari | [Détail et recette](#cd-lgd--arrêts-du-cpu-au-lancement-dune-entrée-2026-11-26) |
| **CD LGD, menus quittés vers le bureau** (Medway `MED_054`, Automation 093, 113, 146, 154, 163, 305… ; 2026-11-26) | **Fidèle** : bureau lancé en superviseur, pile sur les tampons de GEMDOS | [Détail et recette](#cd-lgd--bureau-gelé-ou-vide-après-un-menu-quitté-2026-11-26) |
| **CD LGD Medway `MED_023`, entrée 2 (Gilbert – Escape from Drill) : arrêt du CPU (double faute)** (2026-11-26) | **Fidèle : le jeu plante aussi sous Hatari, au même instant.** Écrans identiques jusqu'à la trame 3200 ; vers 3340, une division par zéro dans le VDI ([C] TOS 1.04 UK `$FCBA46 divs.w $28FC`, mot nul) part vers les vecteurs que le jeu a installés (talons `$B3C4-$B3CE`, `jmp` via `($93C,A5)`), pointeur mort des deux côtés (0 chez NeoST, `$26E82300` chez Hatari). NeoST boucle `jmp 0` → `ILLEGAL` → talon jusqu'à épuiser la pile : double faute. Hatari boucle sur des bus errors. Seule l'issue du plantage diffère. | `compare_titles.py OUT MED_023.ST --frames 2600,2900,3200,3340 --window 2 --key 2500:3` : 0 % jusqu'à 3200. Trace `--trace-from 3300` : premier talon atteint depuis `$FCBA46`. |
| **Pompey Pirates n° 1 v2** (CD LGD `PP_001V2`) : bas de l'écran gris-rose (2026-11-26) | **Corrigé** : la passe live démarrait la ligne 263 avant la dernière écriture de la 262 | [Détail et recette](#pompey-pirates-n-1-v2--ligne-263-démarrée-avant-la-dernière-écriture-de-la-262-2026-11-26) |
| **CD LGD : 11 bombes puis bureau GEM au boot** (Automation 388A/388B, 429, 439, 463A, 464C ; 2026-11-26) | **Défaut du média** : programmes `AUTO` tronqués d'un octet | [Détail et recette](#cd-lgd--11-bombes-au-boot-programmes-auto-tronqués-2026-11-26) |
| **Plein écran : toute l'image 4 px à gauche** — Transbeauce 2, The Overscan Demos, Suretrip 49 %, shforstv (2026-11-18) | **Corrigé** : le retrait gauche standard comptait deux fois le scroll d'Hatari | [Détail et recette](#plein-écran--toute-limage-4-px-à-gauche-2026-11-18) |
| **Pacemaker (Paradox)** sur STE : sept pixels de la ligne 268 (2026-11-28) | Sans verdict de la liste : évolution vidéo antérieure au port Moira 6, sans mesure de la scène sur STE réel. | [Détail](#pacemaker-sur-ste--sept-pixels-de-la-ligne-268-entre-la-065-et-la-base-du-port-moira-6-2026-11-28) |
| **ACIA 6850 : RDRF après overrun** — Enchanted Land, Lemmings, Dynamite Dux, Lethal Xcess, Magic Pockets bloqués à l'essai du 2026-11-04 | Réglé le 2026-12-26 : la phrase du MC6850 était mal lue ; montage du HD6850 d'Hitachi | [Détail](#acia-6850--rdrf-après-overrun-une-fiche-mal-lue-qui-bloquait-cinq-jeux-2026-11-04-réglé-le-2026-12-26) |
| **Logithèque jouée : essais du 2026-11-10** (Rick Dangerous, Pang, Bombjack, Rainbow Islands, CarVup…) | Verdicts par titre dans la section | [Détail](#logithèque-jouée--essais-du-2026-11-10) |
| **STinG**, premier run en échec DNS (`err -17`, 2026-11-04) | **Non reproduit** (2026-11-12) ; à rouvrir si l'échec revient, avec `NEOST_SLIRP_TRACE=1` | [Détail](#sting--premier-run-en-échec-dns-non-reproduit-2026-11-04) |
| **Systematic Error (Imagina, 1993)**, STE : masque Microwire écrit pendant un décalage (2026-11-11) | **Fidèle, tranché [B] (2026-11-27) : l'écriture est ignorée.** La boucle d'init `$F1AC` écrit `$FF8924` 28 cycles après la donnée précédente, en plein décalage, puis attend que le masque relise `$7FF`. La démo tourne sur le fer : une puce qui prendrait le masque sans arrêter ni relancer le transfert la bloquerait (masque tourné de 13 crans). Ignorer (Hatari, NeoST) et arrêter (MiSTery) la laissent tourner tous deux ; seule la commande interrompue `$048C` (aigus +12 dB) diffère : appliquée chez Hatari et NeoST, perdue chez MiSTery. | [Recette et contre-épreuve](#systematic-error--le-masque-microwire-écrit-en-plein-décalage-2026-11-11). |
| **Vroom**, écran bruité sous TOS 2.06 (2026-11-04) | **Fidèle, cause isolée : la VBL du jeu désélectionne le lecteur pendant le chargement.** Erreur ignorée, tampon périmé copié sur l’écran. Un octet neutralisant l’arrêt automatique fait passer le même état. Cœur inchangé, fréquence réelle inconnue. | [Recette et contre-épreuve](#vroom-sous-tos-206--la-vbl-désélectionne-le-lecteur-pendant-le-chargement-2026-11-04). |
| **Vroom (1991)** `[cr Elite]`, intro plein écran sur STE | **Corrigé (2026-11-04), le jeu l'emporte sur le modèle RTL.** La VBL `$C006` tient presque toute la trame. Si elle entre quelques cycles trop tard, `clr.b $820A` manque la bordure haute, le gestionnaire déborde sur la VBL suivante, et le programme principal, qui lit le clavier en `$D740`, ne tourne plus : SPACE reste sans effet. Deux corrections : l'attente E-clock de l'ACIA se date au début du cycle bus, 2 cycles plus tôt, [D] `m68000.c:810-822 @ f0736b24` ; hors STOP, la VBL du STE se prend au dispatch et non à la broche. Après correction : histogramme d'entrée de 268 à 308 comme Hatari, titre à 0,0 %, et bancs RTL et sondes de timing inchangés. | Partie `vroom_elite_ste`. Aucun relevé réel : le modèle fx68k + GSTMCU reste contredit sur la VBL hors STOP. Règle : [date d'écriture du RTL contre logiciel réel](REFERENCE_LADDER.md#règle--date-décriture-du-rtl-contre-logiciel-réel). |
| **Vroom (1991)** (Lankhor), image sans suffixe (2026-11-04) | **Défaut du média** : relocation tronquée d'`AUTO\VROOM.PRG` ; ⚠ contradiction avec le fer non levée | [Détail et recette](#vroom-lankhor-image-sans-suffixe--relocation-tronquée-de-vroomprg-2026-11-04) |
| **TOS 2.06 UK**, double faute au démarrage (2026-11-04, jugé le 2026-11-10) | **Fidèle : course réelle de la ROM ; fréquence due au tirage discret (2026-11-10).** NeoST 3/256, Hatari 0/1024 : une seule trajectoire de boot touche une fenêtre de 16 cycles, le réseau des trajectoires étant figé par le rapport exact des horloges MFP/CPU. Mesuré le 2026-11-12 : la phase MFP tirée au reset n'y change rien (3/256 sur 7 phases), un autre quartz si (0/256 à 32,0424 et 32,215905 MHz). **Cause démontrée dans NeoST : collision de pile et de contexte GEMDOS.** Reproduite avec `diskA.st`, sans Vroom ; masquer la fenêtre de changement de pile débloque le même état. Cœur inchangé, datation matérielle non établie. | [Trace et recette publique](#tos-206--la-vbl-écrase-le-contexte-sur-la-pile-temporaire-2026-11-04). |
| **TOS 2.05 FR**, écran uniforme avec le profil ST/Mega ST (2026-11-04) | **Corrigé par le choix du profil compatible, sans patch TOS.** `$E00096` accède au son DMA STE avant l'installation des vecteurs. Le profil ST partait ensuite en RAM vide. NeoST sélectionne désormais STE ; STE/Mega STE déjà choisis sont conservés. Hatari contourne cette incompatibilité par les patchs `TP_ANTI_STE`. | `tos205fr.img`, ST demandé, 1 Mo, `diskA.st`, SPACE 100/300 tenu 8 trames, capture 2000 : bureau, 0 pixel d'écart avec STE explicite et Hatari STE sans patch. Audit détaillé : [Patchs TOS d'Hatari : ce qu'ils contournent](HATARI_DIVERGENCES.md#14-tos-et-configuration--machinecpp--tosc) (tableau et chronologie) ; [commandes de capture et d'audit](HATARI_AUTOMATION.md#patchs-tos--capturer-le-démarrage-et-auditer-les-rom). |
| **Switchblade** `[cr Replicants][t +2]`, écran noir rare (2026-11-04) | **Corrigé : graine 8 débloquée par la correction de cadence FDC/DMA.** Le flux disque ne ralentit plus pendant le DMA RAM. Le chargeur laisse toujours `flock` nul ; aucun patch logiciel. Fréquence réelle des collisions inconnue. | [Trace, contre-épreuve et recette](#switchblade--une-vbl-du-tos-acquitte-le-read-track-du-chargeur-2026-11-04). |
| **Barbarian (Psygnosis, 1987)** — souris ET joystick actifs ensemble (2026-10-22) | **Fidèle, par la ROM 6301 et non plus par un hack.** Le jeu envoie `$80 $01 $08 $0B 03 03 $14` d'un seul trait : tout arrive pendant l'initialisation de la ROM (sei `$F010` … cli `$F139`). `$08` reste dans le RDR, l'octet suivant déborde et la routine `$FF40` jette tout ([C] ROM HD6301V1 du clavier, désassemblage MiSTery `ikbd/rom/IKBD.ASM @ f45c953`). Il reste les défauts : souris relative (seuil 1) + joystick 1 en événement. Hatari obtenait le même résultat par un quirk « `$08+$14` pendant le reset », qui laissait en plus passer le joystick 0. Vérifié : joystick 1 → le barbare avance, souris → le pointeur bouge, depuis le même état. | `--server` : `run 2800`, `insert A …(Disk 2).STX`, `run 1500`, `key make 39`/`break 39`, `run 800`, `save 1`, puis `joy 08` ou `mouse 6 3 0` ×30. Trace : `NEOST_KBD_TRACE=1` (`reset-window … held/overrun`). |
| **International Karate + (IK+)** sur STE / TOS 256 Ko : bus error à `$FC000C` (2026-10-22) | **Fidèle** : rien ne décode `$FC0000` avec un TOS en `$E00000` | [Détail et recette](#ik-sur-ste-avec-un-tos-en-e00000--bus-error-en-fc000c-2026-10-22) |
| **Froggies Over The Fence** (3 disquettes ; 2026-10-20) | **Fidèle** sous EmuTOS (TOS Atari exigé) ; **corrigé** : menu inerte sous TOS 1.02 | [Détail et recette](#froggies-over-the-fence--tos-atari-exigé-programme-6301-non-reconnu-2026-10-20) |
| **Cuddly — The Fullscreen Demo (TCB)** : double faute, faux diagnostic blitter (2026-10-19) | **Corrigé** : VBL anticipée de 48 032 cycles | [Détail et recette](#cuddly-the-fullscreen-demo--vbl-anticipée-de-48-032-cycles-2026-10-19) |
| **Captain Blood (1988)** (ERE) | **Fidèle (2026-07-09) : jouable en TOS US ; le cas du TOS FR est celui d'Hatari.** « KEYBOARD PROBLEM » en TOS FR : oracle Hatari TOS FR montre EXACTEMENT le même écran (diff visuel identique). Le jeu n'envoie AUCUNE commande IKBD spéciale (flux IKBD US==FR : $08/$0F/$12/$80 init standard) → détection purement logicielle (lecture table clavier TOS) ; NeoST fait tourner la même ROM FR que Hatari → même résultat. La version crackée `[cr 42-Crew]` (crack anglais) rejette la table AZERTY : au chargement, le jeu scanne la ROM TOS à la recherche de la chaîne `AZER` (code en RAM `$1d69a`) ; TOS français détecté, il affiche « KEYBOARD PROBLEM » par Cconws (VT52), attend une touche et **reboote**. Rien à corriger. | Vérifié à l'oracle (cmd-fifo+SPACE, tos102fr), trame à trame : Hatari FR == NeoST FR. **Lancer ce crack avec un TOS US/UK** (`tos102uk`) : le jeu démarre (écran planète) et se joue normalement. |
| **Shadow Warrior (1990)** (Ocean) | **Défaut de recette (2026-11-04).** Le titre attend la touche 1 (« PUSH 1P OR 2P BUTTON »), pas le tir, sous NeoST comme sous Hatari. Séquence : ESPACE sur l'écran de crack, 1 sur le titre, ESPACE au disque 1, disque 2 puis ESPACE. Identique à Hatari jusqu'au début du combat, où ennemis et coups divergent. | `tests/replays/replays.json`, `shadow_warrior_st`. |
| **Eliminator-Nebulus** (A-Ha, menu) | **Défaut de recette (2026-11-04) : pas un défaut établi.** Le dégradé change à chaque trame. `compare_titles` donne de 0,16 à 69,9 % sur la même machine selon la seule liste de trames demandées, et chaque commande se reproduit à l'identique. Le texte et le menu concordent. Ne pas juger ce titre à la trame. | Passes `--joy` du 2026-11-04. |
| **Pirates (1989)** (MicroProse) `[cr Delight]`, écran d'intro (2026-11-04) | **Non reproduit** (bruit d'Hatari) ; écarts du logo : tirage `Random` du jeu | [Détail et recette](#pirates-écran-dintro--bruit-non-reproduit-logo-tiré-au-hasard-par-xbios-random-2026-11-04) |
| **Great Giana Sisters** (`Great Giana Sisters.st`, `GIANA.PRG`), bureau après le lancement (2026-11-25) | **Fidèle : même bureau chez Hatari.** Lancé par `--auto A:\GIANA.PRG` (TOS 1.04 UK, ST 1 Mo, Espace à la trame 1500), le programme rend la main et la fenêtre de A: reste ouverte, à 0,0 % d'Hatari aux trames 1000, 2000 et 3000 ; sous EmuTOS, même bureau. Cause dans le programme non cherchée. | `compare_titles.py … --machine st --rom roms/tos104uk.img --mem 1 --auto 'A:\GIANA.PRG' --key 1500:57`. |
| **Great Giana Sisters** (chargeur D-Bug) | **Fidèle — entrée non trouvée (2026-08-25), dossier clos.** Le menu ignore le joystick chez NeoST **ET** chez Hatari (oracle avec vrai tir sur le port ST 1, `[Joystick1] nJoystickMode=2` : même menu, flèche au même pixel). La chaîne IKBD→ACIA de NeoST est prouvée fonctionnelle sur ce titre : `NEOST_DEBUG_ACIA=1` montre 205 en-têtes `$F8`, **22 paquets `$FA` = clic gauche**, 45 `$08` et 202 `$00` de deltas — le programme REÇOIT tout. | Remontée joystick portée à l'identique de [D] Hatari `ikbd.c:1447-1473 @ f0736b24`. |
| **Chessmaster 2000** (STX, Electronic Arts France), TOS 1.62 | **Fidèle : plante aussi sous Hatari (2026-11-04).** Sous TOS 1.04 sur ST, `--auto A:\CMASTER.PRG` et le disque 2 en B mènent à l'échiquier, à 0,0 %. Sous TOS 1.62 sur STE, la même erreur de bus part chez les deux, en `$E1FC98`, `cmpi.w #8,($22,A0)` avec `A0=$455288D0`. La suite dépend de la graine : 2 ou 4 bombes sous NeoST selon `--fdc-seed`, 4 bombes ou d'autres fautes sous Hatari selon `HATARI_SEED`. Après le plantage, TOS efface une zone où vit encore la routine VBL du jeu, ce qui explique ces variations sans les démontrer en détail. | Lancer sous TOS 1.04. Aucun relevé réel sous TOS 1.62. |
| **Xenon 2 (1989)** (Image Works) | **Défaut de recette — la durée dépend de l'angle de la disquette (2026-11-04).** Écran « LOADING LEVEL 1 », STF, TOS 1.02 UK, 1 Mo. Mêmes 136 lectures, sur les mêmes secteurs, chez les deux émulateurs. De la première à la dernière : 348 à 692 trames sous Hatari sur 6 valeurs de `HATARI_SEED`, 332 à 684 sous NeoST sur 24 valeurs de `--fdc-seed`. L'écart de 660 contre 930 trames relevé d'abord venait donc de deux tirages. La cause probable reste la collision entre un secteur de 1,02 VBL et le gestionnaire de VBL, non démontrée. | Comparer une durée de chargement sur plusieurs graines, jamais sur un seul tirage. Aucun relevé réel de cette durée. |
| **Xenon 2 Megablast (1989)** (Image Works) | **Défaut de recette — repro invalide (2026-08-25).** « Figé sur GET READY PLAYER 1 » : `--joy-script` n'était **pas répétable** (scalaire à l'époque ; répétable depuis `4b32a36`, le même jour) ; les quatre scripts de la ligne d'origine se réduisaient au dernier, qui était la *validation du menu*, pas un feu. Preuve indépendante : aucune activité FDC entre les trames 2000 et 26000. | Avec **UN** script joystick continu : niveau 1 joué puis table HIGH SCORE (0000600). Les 7 configurations testées jouent (512k→4M, tos102fr/uk, tos104uk, st et ste). |
| **Enchanted Land (1990)** (Thalion) | **Corrigé (2026-07-02) : double comptage du saut STOP dans la comptabilité de quantum.** `sched.now()` et la datation vidéo avançaient de δ ∈ {4..26} sur l'horloge CPU ; quand δ ≡ 2 mod 4, le calibrateur `$8209` déverrouillait. Après : 12402/12402 écritures de fréquence à la position d'Hatari, plein écran verrouillé à 100 %, micro-sauts éliminés, son Thalion rétabli par la même correction (confirmé dans le GUI le 2026-07-02). Jeu complet. | `quantumStartBus_` rebasé au saut STOP (`Cpu68k::run`) : `docs/MOIRA_WINUAE_CONVERGENCE.md` (5ᵉ passe). Le verrou, le commit VBL et IPLFETCH face au chargeur avaient cette même cause, pas la reconnaissance IPL. Sur STE, plusieurs SPACE pendant l'intro peuvent mener à un écran noir tenu par le moteur plein écran, chez NeoST comme chez Hatari (2026-11-04) : `compare_titles` avec SPACE à 900, 1200, 1600 et 2000 donne 0,0 % de 2600 à 5600. Ce n'est pas un défaut propre à NeoST. |
| **Lethal Xcess** (`.STX`, TOS 1.62) | **Corrigé en jeu (2026-07-12) ; titre « buggé à ~8 % » non reproduit (2026-10-20).** En jeu : la régression « commit scanline au HBL » (617d030) faisait valider les 29 lignes de bordure haute sur l'ancre `glue_.liveStartHBL` = 34 (paire 60/50 de calibration ligne 32, qui n'ouvre pas le haut) ; le poll `$8209` de fin de trame était faux de +29×160 octets : écran déchiré en jeu et chargements en échec. Correctif `commitAnchor()` (fenêtre Glue live, latchée) : pixel-identique à l'avant-régression, flux `$8209` identique à l'octet (~3 M lectures). Titre : le rapport du GUI (2026-07-02) ne revient pas, écran titre (60 couleurs) à 0 px de l'oracle Hatari aux trames 2000 et 2800 (STE, TOS 1.62 UK, 512 Ko, disques 1 et 2). | Recette in-game headless : `--disk Disk_1.STX --diskb Disk_2.STX --keys-at 3000 " " --joy-script 16500 "FFFF" --joy-at 21000 0x80` → jeu ≈ trame 21900 (⚠ le jeu NE DÉMARRE qu'avec le disque 2 monté : titre→SPACE→music select→FEU→briefing→FEU tenu). Oracle Hatari : mêmes disques, Xvfb+xdotool, feu=Control_R tenu pendant chargement+briefing. |
| **The Cuddly Demos** (TCB) | **Corrigé (menu robot, 2026-07-03, commit `125388b`) ; étalon de la trame 3400 réactivé (2026-08-19).** Menu robot : clignotement vertical de 10-47 % → **0** (250/250 trames verrouillées, mur régulier comme Hatari), 1ʳᵉ page OK. Étalon : désactivé le 2026-08-01 pour « phase d'animation différente » (16023 px au mieux), il est identique à l'oracle à l'octet, 0 px / 114766 sur 220 trames consécutives, une fois choisie la bonne trame d'Hatari (glissement mesuré : n+61 dans un run, n−2 dans un autre). Cause et remède `oracle_scan` : [Hatari n'est pas déterministe](HATARI_AUTOMATION.md#hatari-nest-pas-déterministe--graine-et-oracle_scan). | Cause : datations lecture (`−14`) / écriture (`−6`) du compteur vidéo co-calibrées autour d'une « origine −8 » devenue artefact après le fix STOP — ramenées ENSEMBLE aux valeurs fidèles §8 (**read −6, write +2**). Le synchroniseur (pc=f264, sortie sur octet bas `$8209` > `$40` SIGNÉ) lisait 4-6 octets de moins qu'Hatari au même instant → sortie L34→L36 → paire 60/50 une ligne trop tard. ⚠ Ne bouger ces offsets que PAR PAIRE (read seul casse EL). Repro : `--fastfdc --keys-at 3000 " "`, ≈ trame 6000. → `docs/MOIRA_WINUAE_CONVERGENCE.md`. |
| **Rick Dangerous II (1989)** (Core) | **Non reproduit** : jouable, l'ancien plantage « 4 bombes » ne revient plus. | — |
| **Epic (1992)** `[cr Elite]` et **Golden Axe** `[2Hot2Handle]`, disque 1, « écran noir » dans le cœur libretro | **Défaut de recette (2026-11-26) : ils demandent le disque 2.** La campagne (`tools/libretro_corpus.py`) les classait « noir » sous TOS 1.04 et EmuTOS. Oracle : `tools/compare_titles.py`, TOS 1.04, 1 Mo, trames 1000 à 4000, **0,0 %** sur les deux (écran du crack d'Elite qui attend une touche ; titre, générique et choix du personnage de Golden Axe). Dans le module, avec Espace et un tir : l'intro d'Epic puis « INSERT DISK B INTO DRIVE AND PRESS RETURN » ; Golden Axe lance la partie puis « INSERT DISC B IN DRIVE A ». Le classement voit un écran presque noir à texte sombre. | Dans RetroArch : R3 (disquette suivante de la liste), puis Return ou le tir. |
| **Stardust (1994)** (Daze) | **Fidèle** : jeu STE seulement, double faute sur ST comme Hatari | [Détail et recette](#stardust--jeu-ste-seulement-double-faute-sur-st-comme-hatari-2026-07-09-clos-le-2026-08-25) |
| **Spectrum 512 — palettes « foirées » sur STE** (2026-07-09) | **Fidèle** : l'auto-diapo scramblait les palettes sur STE/Mega STE (parfait sur ST). Diag : le viewer spec512 est calibré timing **STF** → sur STE il se désynchronise **sur vrai matériel aussi** ([E] aucun relevé d'un vrai STE cité ; tranché par ce diaporama filmé sur un STE). NeoST STE == **oracle Hatari STE byte-exact (0 px, plage f1645-1660)** → NeoST reproduit fidèlement, ce n'est pas sa faute. La vraie lacune était l'**absence de détection** (rien ne disait « fidèle » vs « bug »). | ✅ Étalon `spectrum512_diapo_ste` ajouté (épinglé à l'oracle Hatari STE `tests/reference/spectrum512_diapo_ste.png`). ⚠ `9f0d2bc` (res-tricks) écarté : ne touche que MED_OFFSET ; ST reste 0 px vs oracle. Leçon : un étalon épinglé à l'oracle dit « fidèle » là où rien ne le disait ([échelons](REFERENCE_LADDER.md#les-échelons)). |
| **Blood Money (1989)** (Psygnosis) | **Défaut de recette — manque de RAM (2026-08-07)** : « plante après le cracktro » = écran noir définitif en **512 Ko**, sur les DEUX cracks. **Oracle Hatari : même écran noir** (même ROM/disque/SPACE, jusqu'à 7000 VBL) → fidèle. Trace : recopie emballée à `$E26` avec `D2=$FFCC0484` (compteur négatif ≈ 4,3 G d'itérations) et `A0` déjà à `$34CA84` alors que `phystop` (D5) = `$00080000` — le dépaqueteur du crack calcule une taille bidon faute de RAM ; Hatari logge le même emballement (`Bus Error writing at address $400000, PC=$e28`). En **`--mem 1m`** : ça charge et ça joue. | ✅ Jouable en **1 Mo** avec `[cr Delight][m Superior][t]` (version « file », mono-disquette) : jeu ≈ trame 4800. `[cr Replicants][t]` démarre aussi mais réclame la **disquette 2** (non présente dans `disks/st/`). Recette : `--mem 1m --fastfdc --key-down 900 " " --key-up 906 " " --shot-every 600`. |
| **HotPot (2002)** (Reservoir Gods, notre build `build.sh --game`) | **Défaut du média — notre build (2026-07-09)** : front-end JOUABLE (menu « DOUBLE JUGGLE », INFO/OPTIONS/PLAY/EXIT) sur STE 1 Mo/tos162fr et tos106uk 4m. Le « noir après l'intro » N'était **PAS** une divergence d'émulation (identique dans Hatari) mais un **bug toolchain** : `build.sh` ignorait les `-D` du `.PRJ`, donc `-DdGODLIB_FADE` jamais défini → `Fade_Init()` (dans `#ifdef dGODLIB_FADE` de PLATFORM.C) compilé hors → callback VBL `Fade_Vbl` jamais installé → **fade-in de palette jamais armé** (palette figée noire alors que le front-end était bien dessiné). | Fix : `build.sh` collecte les `-D` actifs du `.PRJ` (`GAME_DEFS`) → toutes les compilations `vc`. Diag : symboles DRI du `.TOS` + `--dump-at` (`$FFFF8240`, `gFade`, `mfCalls`) + oracle Hatari `--harddrive/--avirecord`. |
| **Wings of Death** (`.stx`, Thalion) | **Non reproduit (2026-08-26), dossier clos.** Rapport GUI : « après le bouton : titre corrompu + son ralenti ». Cœur émulé (2026-08-25) : vidéo identique à l'octet à l'oracle Hatari, cadence YM à ±0,1 s sur 26 s, silence exact des deux côtés. GUI pendant le chargement : 100 s, aucun `ring underrun`. GUI après le bouton : feu joystick injecté et tenu dès la trame 3000 (`--joy-at 3000 0x80`), configuration réelle de l'utilisateur (`neost.cfg`, `drivesound` actif), capture à 5500 : titre au dragon propre, 154 couleurs, aucun underrun sur tout le run, rafale FDC de t = 72-74 s comprise. | Rouvrir seulement sur une nouvelle reproduction accompagnée du `neost.cfg` et de la version (`--version`) : le rapport d'origine précède les chantiers BL3, BL4, D-PSG et D3 (`docs/archive/CHANGELOG_0.6.md`). Recette de la passe GUI après le bouton : `./build/neost --run-frames 5500 --shot x.ppm --joy-at 3000 0x80 roms/tos102fr.img Wings_Of_Death_Disk_1.stx`, sans sandbox. |
| **Beyond the Ice Palace** (D-BUG) | **Non reproduit (2026-08-26), dossier clos, chemin « double-clic GEM » compris.** Rapport GUI : « écran scramblé en jeu ». Headless, boot AUTO (2026-08-25) : jeu propre. GUI, chemin GEM exact du rapport, piloté au script souris (`--mouse-at`) : bureau, double-clic sur l'icône A, fenêtre, double-clic sur `ICEPALAC.PRG` (`Pexec` sous AES), cracktro D-Bug, réponses au trainer (`--scancode-at`, `--key-hold 30`), menu du jeu, puis jeu propre en 16 couleurs (héros, échelles, HUD nets). GUI, moniteur mono (`mono=1`) : le PRG quitte en ~10 s (retour au bureau, pointeur recentré, signature d'un `Pexec` terminé) ; on ne peut pas être en jeu en mono, le défaut ne vient donc pas de cette configuration. | Rouvrir seulement sur une nouvelle reproduction avec `neost.cfg` et version. Recette GEM couleur : saturer le coin (⚠ ≥ 80 jetons X / 50 jetons Y pour couvrir 640×400 ; 40 ne sature qu'en basse résolution), double-clic au motif d'Hatari `1111....1111....` (4 down/4 up/4 down/4 up, [D] `ikbd.c:122-126 @ 36a8acf0`, `DoubleClickPattern`), approche par le coin bas (les menus TOS se déroulent au survol et capturent les clics d'un trajet par le haut). |
| **Arkanoid (1987)** (Imagine) | **Fidèle** : boucle sous TOS 1.02, jouable sous TOS 1.00 | [Détail et recette](#arkanoid--boucle-dattente-sous-tos-102-jouable-sous-tos-100-2026-08-25) |
| **New Zealand Story** (`.st`, D-Bug/Vapour) | **Défaut de recette — manque de RAM (2026-08-25).** « Boucle infinie dans la ROM TOS à `$FC0BD8` » : NON, `$FC0BD8` est la routine d'affichage des **BOMBES** du TOS — le bitmap pointé par `A1=$FC0DFA` est la bombe 16×16, vérifiable par dump direct de la ROM. Le dépaqueteur mono-fichier de D-Bug exige **4 Mo** : en 1 ou 2 Mo il écrit au-delà de la RAM et plante, le TOS bombe, et le compteur `D2=$FFFF32B5` de la boucle de blit est la **conséquence** du plantage, pas sa cause. Oracle : le même `NZEALAND.TOS` lancé depuis un dossier AUTO **plante aussi dans Hatari** (3 bombes) en 1 Mo. | `--mem 4m` → chargeur D-Bug affiché puis **niveau 1 en jeu** (score 000300). Réflexe RAM. Cœur libretro (2026-11-26) : la **mémoire automatique** le relance seule en 4 Mo (écriture perdue en `$3FFFE9` depuis `$01574C`, puis `proc_lives` posé par les bombes). |
| **Flood (1990)** (Bullfrog) `[cr Replicants - ST Amigos][t]` | **Défaut de recette — protection de cracker (2026-08-25).** L'« écran drapeaux figé sans texte » est le **sélecteur de langue** du crack, navigable au joystick, suivi d'un **quiz de documentation** lu en clair (« From the poster. / Who is … » + invite `>`). Le clavier est prouvé fonctionnel : taper « abcde » affiche `>ABCDE` (+139 pixels allumés, mesuré). Repro d'origine invalide par surcroît (deux `--joy-script`). | Réponse du quiz inconnue → le jeu n'est pas atteignable, sans que NeoST soit en cause. Face à Hatari, le 2026-11-04 : le titre interroge le joystick toutes les 8 trames sur les deux. Un tir de 4 trames est pris par NeoST à 8 phases sur 16, comme le veut cette période, et jamais par Hatari ; un tir de 12 trames est pris par les deux. Le même menu s'ouvre ensuite. Écart de lecture du tir non expliqué côté Hatari, sans effet sur le jeu. |
| **Dynamite Dux (1989)** (Core) `[cr MCA][t]` | **Défaut de recette — le jeu tourne (2026-08-25).** « Aucune entrée ne lance la partie » : deux pièges cumulés. (1) `--joy-script` n'était pas répétable (corrigé par `4b32a36`) ; (2) `--keys-at` ne tient la touche que **2 trames = 40 ms** par défaut (make +0 / break +`keyHold`, réglable par `--key-hold N` depuis le 2026-08-26, N ≥ 1 ; boucle d'injection de `main_headless.cpp`), trop court pour la cracktro MCA. ⚠ **Toute comparaison par `--cmd-fifo` doit égaliser la durée d'appui** : 40 ms côté NeoST contre ~600 ms côté Hatari avaient d'abord donné un faux verdict « confirmé à l'oracle ». | `--key-down`/`--key-up` (espace tenue 60 trames) + UN script joystick continu → niveau 1 joué (15 couleurs, HUD « BIN / START / GOAL »). |
| **Disquettes STX de DONNÉES seules en A:** (`GoldenAxe-D2`, `SuperOffRoad-D2`) | **Fidèle (2026-08-25), trois oracles concordants.** L'« écran blanc sans bureau GEM » est correct : ces images ont un secteur de boot **exécutable** (checksum `$1234`) dont le chargeur affiche « Boot file not found! / Please Re-boot with / correct disc in drive! » ou boucle. Hatari donne le même écran, **au message près**. Les 1001 pixels « manquants » du décompte d'origine *étaient* ce texte. | Contre-épreuve des deux côtés : une `.st` NON amorçable (Beyond the Ice Palace) donne bien le bureau GEM vert. Ce n'est pas le décodeur STX. |
| **Pipe Dream** (`disks/st/Pipe Dream.st`) | **Défaut de recette — outillage headless (2026-08-25).** L'image n'est pas le jeu mais le menu de compilation **Automation « CHAPTER 200 »**, correctement rendu et animé. Aucune touche ne sélectionne un titre, chez NeoST **comme chez Hatari** (oracle `--cmd-fifo`, scancodes 2/3/4 ; livraison de la fifo prouvée par l'ERROR sur un `keypress zz` volontairement invalide). | Cause probable : `stScancode()` (`main_headless.cpp`) ne mappe pas le **PAVÉ NUMÉRIQUE** (seuls `.` 0x71 et Enter 0x72). Piste d'outillage, pas d'émulation ; `--scancode-at` (scancodes bruts) contourne désormais cette table. |
| **Closure / No Cooper — bureau à la place du démarrage, noms incohérents sur A:** (2026-10-19) | **Défaut de recette, expliqué et démarrage vérifié** avec la configuration utilisateur : ST, EmuTOS 192 FR, 1 Mo, FDC normal et dossier GEMDOS sur C:. Le disque dur est choisi au démarrage. Les images des deux démos contiennent leur chargeur et leurs données, sans répertoire GEMDOS exploitable : No Cooper a un BPB mais des données binaires à l'emplacement du répertoire ; Closure n'a pas de BPB valide. Le même lecteur affiche correctement `PROGS`, `LISEZMOI.TXT` et `NEOST.TXT` sur la disquette formatée. | **Machine → Hard Reset**, puis **Alt pendant l'accueil EmuTOS** pour démarrer A: en conservant C:. Vérifié sur les deux images, en FDC normal. Recette headless : `--from-cfg … --scancode-at 50 38 --key-hold 500 --frames 1500`. Comportement documenté dans la [séquence de démarrage EmuTOS](https://github.com/emutos/emutos/blob/master/doc/startup.txt). |
| **Closure (Sync)** — écran 153 couleurs | **Corrigé (2026-08-30) : décalage de 4 px de TOUTE l'image.** L'écran passe par le **retrait gauche MED** (`BORDERMASK_LEFT_OFF_MED`, le « remove left + med stab » qu'Hatari nomme d'après cette démo, [D] `video.c:3974-3997 @ f0736b24`) et NeoST y recopiait le `STF_PixelScroll` d'Hatari (−8) en oubliant que l'ancrage de recopie d'Hatari est déjà 4 px à droite du faisceau : la bonne valeur est `shEff = 4 + scrollFinal` = **−4**. Deuxième maille : les pixels qui « entrent » par la droite après le décalage n'ont plus de source et sortent à l'index 0 chez Hatari ([D] `video.c:4293-4297 @ f0736b24`) → les 8 dernières colonnes du buffer restent à l'index 0. **Oracle 64,08 % → 0,02 %** (27 px, tous ligne 0 : ligne suivante de l'index). | Recette : `--load-state` d'UNE trame + `NEOST_RENDER_TRACE`/`NEOST_RENDER_ALL` pour lire le masque par ligne ; balayage ±6 px × ±3 o pour isoler l'optimum. `Shifter.cpp` (retrait gauche MED), `docs/archive/CHANGELOG_0.6.md` 2026-08-30. Dossier de la démo : [Closure (Sync)](CLOSURE_CHANTIER.md) |
| **Closure (Sync)** — les 27 px de la ligne 0 | **Fidèle** (2026-09-01) : c'est Hatari qui anticipe la palette | [Détail et recette](#closure--27-px-de-la-ligne-0-hatari-colore-avec-des-écritures-à-venir-2026-09-01) |
| **Closure (Sync)** — trames isolées noires ou brouillées du grand logo | **Corrigé (2026-11-12) : régression du 2026-10-22, le saut d'attente STOP sortait le 68000 de sa grille de 2 cycles.** Pendant le logo X-DISTING (~1 300-2 300), une trame noire ou brouillée isolée de temps en temps ; Hatari aucune. Trames fautives 52/96/85 → 0 (TOS 1.02 UK / EmuTOS / `--fastfdc`). | Mécanisme, sources et mesures : [Cycle 7](CLOSURE_CHANTIER.md#cycle-7-2026-11-12--trames-isolées-du-grand-logo--le-saut-stop-perdait-la-phase-du-68000). Recette : `NEOST_SYNC_TRACE=1` et filtrer `pc=02061a` à la ligne 33 (468 attendu) ; `NEOST_STOP_PHASE=0` pour l'A/B. Garde : `tools/run_closure_intro_guard.py` (palier full). |
| **Closure (Sync)** — logos en lanières sur STE, Mega STE et STF en état de réveil 2 (2026-12-05) | **Corrigé : la ligne plein écran stabilisée en haute résolution seule.** Sur STE et en WS2, la démo trace son logo par `hi@0 · 50 Hz@8 · lo@16 · 60 Hz@376` (WS2 : décalée de 4) ; NeoST la recopiait comme un retrait gauche simple : un mot de source de trop, plans tournés, lanières. Pixel du STE : −7 (banc RTL corrigé de son avance) contre −6 chez Hatari, 1 px de différence, [F] à cette date ; mesuré depuis sur la capture d'un vrai STE (Cycle 9). Repère : Hatari @ 36a8acf0 : `VideoOffset −6`, scroll −10 (`video.c:3986-3992`), soit −4 octets et −6 dans le repère de NeoST (`Shifter::renderGlueFrame` : `medSrcBytes = VideoOffset + 2`, `shEff = 4 + scroll`). | Mécanisme, géométrie de recopie STF et STE, rustine d'Hatari non portée : [Cycle 8](CLOSURE_CHANTIER.md#cycle-8-2026-12-05--ste-mega-ste-et-ws2--la-ligne-stabilisée-en-haute-résolution-seule) ; mesure : [Cycle 9](CLOSURE_CHANTIER.md#cycle-9-2026-12-12--mesure-sur-la-capture-dun-vrai-ste). Étalons `closure_ste` (snapshot, Hatari à 1 px près) et `closure_ws2` (hatari, 0 px) ; `NEOST_HISTAB=0` les fait rougir. Recette : `NEOST_SYNC_TRACE=1`, `NEOST_WS=2`. |
| **`overscan_top`** — 5 lignes de transition 60 Hz | **Fidèle (2026-08-30) : les 144 px d'écart sont un artefact de recopie d'Hatari, pas un bug de NeoST.** Même état Glue des deux côtés (`detect left+2 / right-2 60Hz 53<->373`) ; Hatari range les 2 octets « left+2 » comme un mot de plan sur 16 px, NeoST rend le décalage physique de 4 px. | Arithmétique des 144 px, palette et relevé par colonne : [HATARI_DIVERGENCES § 2](HATARI_DIVERGENCES.md#2-vidéo-glue-mmu-shifter--shiftercpp-videogluecpp-videocountercpp--videoc-spec512c), écarts voulus, « Lignes 60 Hz isolées `left+2 / right-2` (A40) » ; chez Hatari, index 8 (`$333`) en tête, index 7 (`$555`) en queue. Recette : `--trace video_border_h` côté Hatari, `--dump-at 380 FF8240 32 pal.bin` pour la palette. L'étalon reste `ref_kind: snapshot`. |
| **No Cooper (1984)** en `machine=megast` | **Fidèle** (2026-08-30) : double faute de bus en `$FF820F`, comme Hatari ; remède `machine=st` | [Détail et recette](#no-cooper-en-machinemegast--double-faute-de-bus-en-ff820f-comme-hatari-2026-08-30) |

## Snork, écran T.S.K. : fichier abîmé dans l'image (2026-12-17)

**Cas.** **Snork (Futur Minds), écran *T.S.K.*** (disque 2, variante TOSEC [a] CRC32 `7f17dacc`, copies Fujiology et
no-fragments ; 2026-12-17) : « LOADED », baleine, écran plein de pixels colorés, puis noir

**Défaut du média : le fichier T.S.K. est abîmé dans l'image.** Atteint par le vrai chemin du menu (objet « (2)
T.S.K. », univers 1 ; index d'écran calculé en `$38B12`, seul l'immédiat de `subi.w` en `$38B24` réécrit dans un état
pour viser l'écran 7 depuis l'objet présent). Les 290 secteurs chargés en `$3EF7C`, déchiffrés par le menu (`$522A` :
`ror.l #4`, `eor.l #'amos'`), sont égaux à ceux de l'image déchiffrés hors émulation.

Les 18 fichiers compactés du catalogue (`$1744`) se dépactent exactement hors émulation, sauf le 7 : blocs 1 à 3 justes,
le bloc 4 déraille (vers T25–T26 face 0). Le dépacteur résident (`$5842`, Atomik 3.5) sort donc de sa plage et écrase
jusqu'en `$1D743` le lecteur de musique du menu (`$1D3EE`, appelé par la VBL en `$5690`) : la VBL exécute des données,
une instruction illégale renvoie au gestionnaire `$123C` du menu, en boucle. [C] calcul sur les octets de l'image.

Même chose en 1 et 4 Mo, avec et sans FDC rapide. Le crayon (écran 6), *Credits'n'Greets* (écran 8, fond de pixels
colorés voulu) et huit autres écrans du disque 2 tournent.

**Recette et renvois.** Ce qui rouvrirait le cas : le disque 2 TOSEC sans marque (CRC32 `9a1f6962`, introuvable le
2026-12-17 ; piste : archive.org « atarist-tce-democd-1 ») dont le fichier 7 se dépacterait. Menu : flèches pour se
déplacer, Espace devant une flèche du décor pour changer d'univers.

## Delirious Demos IV, écran Vodka : octets abîmés dans l'image (2026-12-16)

**Cas.** **Delirious Demos IV (M.C.S.), écran *Vodka*** (disque A, TOSEC « Disk 1 of 2 [STE] », CRC32 `dcc5d30d` ;
2026-12-16) : plantage au dépactage, A5 descend jusqu'à `$61E` sur le dépacteur

**Défaut du média : les octets de Vodka sont abîmés dans l'image.** Le chargeur du menu (`$5A2F4-$5A4FA`) lit secteur
par secteur d'après un catalogue en RAM à `$ABE` (23 entrées de 10 octets : piste, secteur, nombre − 1, identifiant du
disque, face). Vodka est l'entrée 8 : piste 19, secteur 6, face 1, 78 secteurs, chargés à `$4000` ; NeoST lit exactement
ces secteurs (`NEOST_FDC_DEBUG`, octets en RAM égaux à l'image).

Le fichier est chiffré (XOR par le code `$6F4-$70B`) puis compacté par Atomik 3.5 (dépacteur résident à `$506`) ;
l'en-tête déchiffré annonce 39 912 octets compactés, soit 78 secteurs. Le dépacteur du menu, porté en Python et rejoué
sur les octets de l'image, rend exactement 13 des 14 fichiers du disque A (A5 finit à `$400C`) ; sur Vodka, les blocs 1
et 2 sont justes et le bloc 3 (octets compactés ~19 000 à 25 690, T23 S3 à T24 S6 environ) déraille. Calcul pur, hors
émulation.

Les copies no-fragments et Fujiology ont le même CRC32 ; [D] Hatari `36a8acf0` plante au même endroit. Le menu ouvre les
autres écrans du disque A (*Black Cats*, *Push-It*) ; un écran du disque B demandé sans lui affiche « PLEASE CHANGE
DISK », comme attendu.

**Recette et renvois.** Chemin : Espace, double-clic sur DISQUE A, Espace, puis sur la carte flèche gauche à 14040 (32
trames) et Espace à 14121. Ce qui rouvrirait le cas : une autre copie du disque A, de CRC différent. *Fulltrax* (disque
B) reste ouvert : sous-section suivante et TODO § 3.1, « Delirious Demos IV : Fulltrax quitte aussitôt ».

### Delirious Demos IV : Fulltrax quitte aussitôt (disque B)

P3, en attente de matériel, [F]. Fulltrax est l'entrée 11 du catalogue du menu, sur le disque B (TOSEC
« Disk 2 of 2 [STE] », CRC32 `cde54f62`) : un petit chargeur « LOADING FULLTRACKER » relit 180 secteurs puis dépacte en
`$4000`. À deux lecteurs (défaut de NeoST comme de Hatari), le menu le prend sur B, mais il sélectionne le lecteur A en
dur ([C] code du chargeur, routine `$47D6`, d2 = 2 → port A du PSG = %101) et relit le disque A : boucle d'exceptions
Line-A en `$400A`, comme ferait un vrai ST à deux lecteurs. À un lecteur (`--drive-b off`, disque B inséré à la demande),
il démarre puis repart : sa boucle lit `$FFFC02` sans tester RDRF et quitte sur `$B9` (Espace relâchée), que le RDR
garde depuis le choix au menu ; une autre touche frappée pendant le chargement suffit, l'écran tourne alors (titre,
défilements, musique 50 kHz). [B] MC6850 (Motorola, `extern/datasheets/MC6850.pdf`, SHA-256 `294a8b9f…4655`, p. 8,
§ Receive Data Register Full) : le reset maître efface RDRF, rien n'est dit de la donnée ; [D] Hatari
`acia.c:671-700 @ 36a8acf0` (`ACIA_MasterReset`) ne la touche pas non plus. [F] Contenu du RDR à l'entrée de Fulltrax
sur le silicium. Tranché par : un vrai STE à un lecteur, Fulltrax choisi par Espace sans autre touche.

En bref (ancienne ligne du tableau « À finir ou à tester » du TODO) : Vodka : image abîmée, clos ([CHANGELOG 0.7.8](archive/CHANGELOG_0.7.md)).
Fulltrax tourne à un lecteur, disquette changée à la demande, si une touche autre qu'Espace a été frappée pendant le
chargement.

## Tests BLiTTER de Cyprian : écritures palette du blitter datées au milieu de l'accès (2026-12-10)

**Cas.** Programmes de test du blitter de Cyprian (exxosforum.co.uk fil t=79 « Blitter recreation project », 2019-2022,
STE ; signalé sous la 0.5.2 sur Atariscne le 2026-08-17) : bandes du blitter et barres CPU décalées, pente fausse.

Liste des tests, archives et empreintes, échelon de chaque référence, licence et banc :
[Tests BLiTTER de Cyprian](TEST_SOFTWARE.md#tests-blitter-de-cyprian-2026-12-10). Cette section garde le diagnostic, les
mesures d'avant et d'après et la recette à la main.

**Corrigé (2026-12-10), au pixel, bloquant de release.** Le timing émulé était juste (tranches de 63 écritures, période
de 520 cycles, comme Hatari) ; deux défauts de rendu dans `Shifter::recordColorWrite`.

- **1.** L'écriture palette du blitter était datée au début de son accès (il écrit avant `billCycles`), celle du CPU au
  milieu : `applyShifterBusAlignment` y lisait une attente de 2 cycles à chaque alternance et la propageait, +4 cycles par
  tranche. Corrigé : milieu d'accès pour les deux maîtres.
- **2.** Un départ HOG juste après un MULU de 62 cycles commence hors de la grille de 4 cycles ; l'écriture se date
  désormais au milieu du créneau suivant sans rien propager (l'horloge live du CPU est déjà juste).

Preuves, remesurables par `tools/run_cyprian_blitter.py --photos` (sauf `BLT_STE`) : [A] photos du STE réel de Cyprian
dans `BLIT_TST.zip` (sha256 `d3f631d0…`).

- `BLiT_H6a4f.jpg` : barres rouges à −184,4/+72,1 px ST du centre des chiffres, NeoST −185,8/+71,0 (avant :
  −125,6/+131,2).
- `BLT_STE2_HW.JPG` : rangées 6-15 à +7,9 px des rangées 1-5, NeoST +8 (avant le 2ᵉ correctif : +12) ; 1ʳᵉ ligne de la
  rangée 5 : motif du blitter à droite (bleu−rouge 33, comme la rangée 4 : 30 ; le tracé bleu à gauche donne 100).
- `BLIT_H6A.JPG` : 1,62 période de bandes entre la rangée du haut et les barres verticales, NeoST 1,58 (période de 65
  lignes ; avant : 3,1, période de 33) ; boîte rouge de 4 accès bus, celle que Cyprian relève sur un STE réel
  (2020-10-18).
- `BLT_STE.jpg`, relevé à la main : crans à 213,8/278,5 px, NeoST 213/277.

[D] Hatari 36a8acf0 : 0 px sur les autres tests de cette date ; 139 px sur `BLT_STE2`, tous sur la 1ʳᵉ ligne de la
rangée 5 (y=73, x≥265), où Hatari trace un trait bleu que la photo contredit : la photo prime (`HATARI_DIVERGENCES.md`).

`BLiT_H6a4h` et `BLiT_R1` n'ont pas d'image de machine réelle : l'image attendue de `BLiT_H6a4h` (832×552) est une
capture d'Hatari, NeoST l'égale au pixel ; celle de `BLiT_R1` (384×270, $F rendu 240) est une capture d'émulateur, égale
sauf la rangée de texte.

Aucun autre programme de test de Cyprian dans le fil d'exxos. `BLiT_H6a4c`, d'abord tenu pour non publié, est entré au
banc le 2026-12-29 : son archive vient d'Atari-Forum (p=313292, 2017-03-07) et sa capture du fer, `BLiT_H6a4c.png`, le
range à l'échelon `hardware` (`tools/run_cyprian_blitter.py`, entrée `h6a4c`).

**Recette à la main.** Banc : `python3 tools/run_cyprian_blitter.py` (`--photos` pour remesurer les photos). Un test
seul :
`neost-headless roms/etos256fr.img --machine ste --mem 1m --gemdos DIR --auto 'C:\H6A4F.TOS' --frames 500 --screenshot P.ppm`
(ou `tos162uk`, 4 Mo, 1 500 trames ; EmuTOS US démarre à 60 Hz et change trois images).

## Beams : horloge du 68030 figée après un blit HOG (2026-12-09)

**Cas.** **Beams** (tSCc 2005, Falcon030, `BEAMS_V01.ZIP` SHA-256 `80b7a9c0…`) : lignes brouillées au tunnel vert, vers
la trame 6 070, puis démo morte (2026-12-09)

**Corrigé : l'horloge du 68030 restait figée après chaque blit HOG, le blit suivant partait après que le CPU eut réécrit
ses registres.** La scène verte remplit chaque ligne d'un polygone par un blit HOG d’une ligne (`$227A4-$227CC` : source
`$FF8A24`, destination `$FF8A32`, X `$FF8A36`, `addq.w #1` sur Y `$FF8A38`, `$C0` dans `$FF8A3C`).

Le crédit de recouvrement CPU/blitter (`blitterOverlap`, port du 68000 CE d'Hatari, [D] `blitter.c:1711 @ 36a8acf0`,
« until we reach a bus access ») n'est remis à zéro que par les crochets `willAccessBus`/`didAccessBus`, que Moira
n'émet que pour le 68000. Sur le 68030, après un blit, tout le temps du blit était rendu au CPU, accès d'E/S compris :
sonde temporelle, l'écriture de `$FF8A24` du tour suivant tombait au cycle même du départ précédent, échéance encore à
+6 ; 89 452 écritures de registres sur un blit en attente en 70 trames, blits de 2 à 13 lignes (Y relu à 1 par `addq`).

[B] MC68030 UM 3e éd. § 7.7 : un maître à la fois ; [B] § 7.5.3 : sous HALT, seuls les cycles externes attendent, le
cache continue (étendu au bus cédé au blitter, [F]). Correctif : chaque cycle physique du 68030 (et du 68040 de la
carte) appelle les deux moitiés des crochets ; le recouvrement ne couvre plus que des instructions servies par les
caches. Effet de bord voulu, [F] : les tranches non-hog du Falcon comptent désormais les accès du 68030.

Après : Y = 1 sur les 159 496 blits de 400 trames ; tunnel vert, faisceaux, « much more clusters passing by », « the
pyramids of ibm », visage jusqu'à 10 200, sous TOS 4.04 comme EmuTOS 512 Ko, comme l'AVI de Hatari `36a8acf0` (tunnel à
la VBL 7 200).

**Recette et renvois.** `Cpu68k.cpp` `bus030Cycle`/`blitterAccessBegin` ; garde `neost-selftest`
`testFalconBlitterCpu030`. Recette :
`neost-headless roms/tos404.img --machine falcon --mem 4m --monitor rgb --no-disk --gemdos DIR --gemdos-ro --auto 'C:\beams.prg' --frames 7000 --shot-every 200 P` ;
`NEOST_BLIT_TRACE=1` montre les `y=2…13`. Empreintes ajoutées à 6 000 (tunnel) et 7 200 (faisceaux) (cas `beams` de
`run_falcon_demos.py`).

## Warum et cinq autres démos Falcon : le 68030 écrivait trop vite au port hôte du DSP (2026-12-04)

**Cas.** **Warum** (Lazer 1993, démo Falcon libre ; 2026-12-04)

**Corrigé : le 68030 écrivait au port hôte du DSP plus vite que sur la machine.** Après une impulsion IOA4, 512
`move.l (a0)+,$ffffa204.w` sans poignée de main vers la ROM de bootstrap, qui prend un mot toutes les 30 Tc ([B]
DSP56001 UM fig. A-2, tableaux A-6 à A-14). NeoST comptait 14 horloges par tour (28 Tc), la table de Moira pour un cycle
de 32 bits à deux horloges : 34 mots écrasés, DSP bloqué dans la ROM, écran blanc.

Le port est de 8 bits (DSACK0, [B] schéma rév. A feuilles 11 et 13, Service Guide § 2.1.8.5), chaque octet un cycle
asynchrone d'au moins trois horloges ([B] MC68030 UM § 7.2.8). À trois horloges, la ROM suit, mais les
`move.w (a2)+,(a3)` déroulés qui suivent (24 Tc) écrasent deux mots dans la boucle DSP de 26 Tc (P:$25A8) : d'où une
attente par octet, [F], la plus petite que tolère ce titre (deux depuis le 2026-12-10, quand MOVE a pris le tableau du
68030 : `docs/FALCON_BRINGUP.md` § Port hôte vu du 68030).

Après : 0 écrasement, la démo défile (croix Lazer, cercles).

Rechute du 29 au 30 décembre 2026 : un recouvrement de 2,5 horloges par paire de mots, réglé sur DSPBench, écrasait un
mot en P:$25AA et figeait les deux démos ; ramené à 2, garde `testFalconDspStreamRate`.

Hatari a03cd7c3 simule le chargement par la ROM et compte 60 horloges par tour.

**Même cause, même recette** (quatre lignes de l'ancien tableau, regroupées ici) :

- **Autowaschen Verboten** (Lazer, démo Falcon libre, `UNGTO.PRG` ; 2026-12-04) — **Corrigé, même cause que Warum** (même
  chargeur, même émetteur d'échantillons) : 34 mots écrasés au bootstrap avant, 0 après. Il lui faut aussi le lecteur
  courant du disque GEMDOS sous TOS 4 (branche ttf-demos, `57bbde28`) : sans lui, `Fopen("ungto\knob.mod")` relatif part
  vers A:, le module n'est pas chargé et le programme saute dans de la mémoire vide (3 bombes vers la trame 2015). Avec
  les deux : damier, titre, comme Hatari.
- **Hmmm** (Escape 2001, démo Falcon libre ; 2026-12-04) — **Corrigé, même cause.** Chaque trame, 120 `move.w (a1)+,(a3)`
  déroulés vers `$FFA206` contre une lecture DSP de 20 Tc : NeoST y passait 8 horloges en cache (16 Tc), un mot était
  écrasé, `$1234` était pris pour une donnée et le 68030 attendait HF2 sans fin (écran noir). Après : 14 horloges en
  cache, 20 en défaut (28/40 Tc ; Hatari 11,6/19,9 horloges au profileur), « Hmmm... » puis l'étoile, comme Hatari.
- **Papa Was A Bladerunner** (EKO 1994) et **EKO System** (EKO 1995) ; 2026-12-04 — **Corrigés par le coût du port hôte.**
  Papa : un écrasement, puis noir après l'intro et le 68030 en `btst #0,(a3)` ; après : le cube 3D de Hatari. EKO System :
  aucun écrasement relevé, mais à 3600 trames l'écran 8 plans était en bandes ; après, la salle 3D de Hatari. A/B à
  l'octet (même arbre, avec et sans le coût du port) : identiques à 2400, différents dès 3000 ; la cause exacte dans le
  protocole n'est pas tracée.
- **Sonolumineszenz 1.2** (Avena 1997, `SL1_2.PRG`, Espace à la trame 2000 ; 2026-12-04) — **Corrigé par le coût du port
  hôte.** 14 725 écrasements, écran noir et le 68030 en `btst #7,$ffffa201.w` ; après : 0, le paysage puis le fond marin.
  Hatari a03cd7c3 montre le même paysage puis les poissons, plus tard dans son déroulé.

**Recette et renvois.** `Cpu68k.cpp` `dspHostCycles` ; [guide](FALCON_BRINGUP.md#port-hôte-vu-du-68030) ; cas 5 de
`run_falcon_dsp.py`. Recette :
`neost-headless roms/tos404.img --machine falcon --mem 4m --monitor rgb --no-disk --gemdos DIR --gemdos-ro --auto 'C:\PRG' --frames 3600`,
`NEOST_DSP_TRACE=99999999999999:0` compte les « host TX overrun ».

## MetaDOS sur le SCSI du TT : cache de données rempli en rafale depuis la ST-RAM (2026-12-04)

**Cas.** **MetaDOS sur le SCSI du TT : un mot long périmé lu sur le CD-ROM sous TOS 3.06** (`CDARGEN.BOS` de MetaDOS
2.60, `FALCON.BOS` de P. Hilbring ; 2026-12-04)

**Corrigé : NeoST remplissait le cache de données en rafale depuis la ST-RAM.** TOS 3.06 pose CACR `$3919` (cache de
données, DBE, WA). Le chemin SCSI de `CDARGEN.BOS` (texte `$CD0-$DE0` : DMAC `$FF8701`, résidu `$FF8710` recopié à la
main) ne vide jamais le cache ; son vidage `MOVEC CACR` + `$0808` (texte `$151E`) n'est appelé que du chemin ACSI
(`$160E`).

[C] TOS lui-même vide le cache après ses DMA (`flop.s` rév. 2.41, `clrcache`, « after DMA read, must clear cache »). Le
pilote n'est donc pas cohérent, mais le mot périmé (octets 2-5 du témoin = LBA du « . » de la racine) venait d'une ligne
chargée en rafale.

[B] Schéma C301762-001 f. 1 et 11 : CBACK ne vient que de la carte TT FAST RAM ; [B] manuel TT § II.4 ; [B] MC68030 UM
§ 6.1.3.1-6.1.3.2 : sans STERM+CBACK, une seule entrée. [D] Hatari `cpu/memory.c:1640,1762 @ a03cd7c3` : ST-RAM sans
rafale, TT-RAM avec. Délégué `cback` ajouté à Moira, surchargé pour le TT : témoin lu exact sous TOS 3.06 (avec et sans
4 Mo de TT-RAM) comme sous EmuTOS.

[F] Sur le fer, un mot long que le CPU a lu avant le DMA resterait périmé : la lecture correcte ici dépend du contenu du
cache, pas d'une cohérence. Ce qui le trancherait : la même recette sur un vrai TT.

**Recette et renvois.** MetaDOS 2.60 (disquette freeware) : `METADOS.PRG`, `CDARGEN.BOS`, `ISO9660F.DOS` dans `A:\AUTO`,
`CONFIG.SYS` `*BOS, …CDARGEN.BOS, Y:14` / `*DOS, …ISO9660F.DOS, R:Y`, plus un PRG qui lit 16 octets de `R:\WITNESS.TXT`.
`neost-headless roms/tos306uk.img --machine tt --mem 4m --disk floppy.st --scsi-cd 6=disc.iso --frames 2000 --dump-at 1999 …`
(ISO de `run_cdrom.iso_image`). Avant : `NE\x14\0\0\0CD WITNESS`. Garde `neost-selftest` `testTtCback`. Hatari n'a pas
de CD SCSI (CD seulement en ATAPI, `ide.c`) : pas d'oracle.

## Automation A_195, entrée 3 : interruption parasite du MFP, vecteur 24 (2026-11-26)

**Cas.** **CD LGD Automation `A_195`, entrée 3 : 24 bombes en boucle sur le menu, Hatari passe à un écran noir**
(2026-11-26)

**Fidèle : interruption parasite du MFP, course d'un cycle, conforme à la fiche.** Le menu coupe son Timer B par
`Jdisint(8)` (`$FC377E`) juste avant de lancer l'entrée. Le Timer B s'est déclenché au même instant : le 68000 a déjà
pris l'interruption, mais l'écriture qui la masque dans l'IMR passe avant son cycle IACK. Le MFP n'a plus de requête à
servir et ne répond pas : le CPU prend le vecteur 24 (interruption parasite), que le programme n'a pas prévu. [B]
MC68901 § 2.2.2 : sans requête en attente, le MFP ne fournit ni vecteur ni DTACK (`Mfp::iack`,
`NeostMoira::readIrqVector`). [D] Hatari `mfp.c:822 @ f0736b24` sert toujours l'ancienne interruption et laisse ce cas
en TODO. Avec chacune des 8 graines de lecteur, NeoST manque la fenêtre et arrive au bureau comme Hatari ; seule la
graine par défaut tombe dedans. Un vrai ST courrait le même risque ([F] déduit de la fiche ; tranché par ce menu rejoué
sur un vrai ST).

**Recette et renvois.** `compare_titles.py OUT A_195.ST --key 2500:4 --frames 4000,6500` (graine par défaut : écart)
puis `--fdc-seed 1` : 0,0 % contre les graines 2 et 3 d'Hatari.

## CD LGD : arrêts du CPU au lancement d'une entrée (2026-11-26)

**Cas.** **CD LGD, arrêts du CPU au lancement d'une entrée (Automation 066, 124, 131, 206, 224, 258, 283, 290, 304, 338,
412, 481 ; Medway 017, 104)** (2026-11-26)

**Fidèle : le programme lancé plante, NeoST s'arrête comme Hatari (double faute).** Hatari quitte avec « double
bus/address error » ; NeoST s'arrête aussi sur 12 de ces 14 disques avec la graine par défaut. Trois signatures :
écriture à `$6` (zone ROM, bus error) depuis le programme (A_206, 258, 304, 338), pile ou PC à une adresse impaire
(A_283, 290, MED_104), plantage dans GEMDOS à `$FC9378` / `$FC930A` avec des pointeurs morts (A_066, 124, 131, 224, 412,
481, MED_017). Ces derniers dépendent de la date des interruptions.

A_481 lance `COLONY.STM`, un programme à la table de relocation tronquée (section « CD LGD : 11 bombes au boot ») : il s'arrête
sous NeoST avec 4 graines sur 8, sous Hatari avec 4 graines sur 5 (la 5 donne 0,0 %), et plus jamais une fois réparé.
A_412, sans programme tronqué, est sans doute de la famille des bureaux corrompus (BCB écrasés, non tracé) : il s'arrête
sous Hatari avec 4 graines sur 5, jamais sous NeoST en 8 graines. Les cotes diffèrent, les deux issues existent chez
l'un comme chez l'autre.

**Recette et renvois.**
`neost-headless roms/tos104uk.img --machine st --mem 1m --disk A_481.ST --scancode-at 2500 03 --key-hold 8 --frames 4000 --fdc-seed N` :
« CPU halted » selon N. Hatari : `compare_titles.py … --key 2500:3 --hatari-seed N`.

## CD LGD : bureau gelé ou vide après un menu quitté (2026-11-26)

**Cas.** **CD LGD, menus quittés vers le bureau (Medway `MED_054`, Automation 093, 113, 146, 154, 163, 305…) : bureau
gelé, vide ou sans sa fenêtre** (2026-11-26)

**Fidèle : le bureau démarre en superviseur, la pile sur les tampons de GEMDOS, loterie d'interruptions.** Le menu rend
la main au bureau alors que le CPU est en superviseur, avec SSP à `$61AC`, 160 octets au-dessus des BCB de GEMDOS
(`$60C0-$610F`, `_bufl` `$4B2`). Une VBL tombe dans la temporisation de `flopvbl` ([C] TOS 1.04 UK `$FC162E`), le Timer C (niveau 6) s'y
imbrique : deux `movem` de 60 octets descendent à `$6108` et écrasent le BCB n° 4 (`b_bufr` = `$00FC00FC`, `b_dm` =
`$FFFF8606`). Le second secteur de `DESKTOP.INF` est alors recopié depuis la ROM : plus de « @ » final, le bureau copie
la chaîne jusqu'au-delà de la RAM (`$FD4DD6`). Selon l'instant, bureau gelé, bureau vide ou bureau normal.

NeoST : 6 graines FDC sur 8 donnent le bureau d'Hatari sur MED_054 ; A_305/A_093/A_163 alternent bureau vide, bureau
avec fenêtre et menu encore actif selon la graine ; Hatari tombe sur le bureau vide pour A_113 avec ses graines 1 à 4.
Un vrai ST tirerait au même sort ([F] extrapolé de NeoST et d'Hatari ; tranché par ces menus quittés sur un vrai ST).

**Recette et renvois.**
`neost-headless roms/tos104uk.img --machine st --mem 1m --disk MED_054.ST --scancode-at 2500 2 --key-hold 8 --frames 3600 --fdc-seed N`.
État à la trame 2700 puis `--watch 610C` : écriture à la trame 2815, `A7=$6108`, PC `$FC42A8` (Timer C).
`--watch F288` : copie GEMDOS `$FC9566` depuis `$FC00FC`.

## Pompey Pirates n° 1 v2 : ligne 263 démarrée avant la dernière écriture de la 262 (2026-11-26)

**Cas.** **Pompey Pirates n° 1 v2 (menu, CD LGD `PP_001V2`) : bas de l'écran gris-rose au lieu du dégradé rouge**
(2026-11-26)

**Corrigé : la passe live démarrait la ligne 263 avant la dernière écriture de la 262.** Le plein écran ouvre la bordure
basse par un 60 Hz à 262/492, puis passe en haute résolution à 262/508. Une requête Timer B avait déjà lancé
`startHBL(263)` en « 60 Hz basse » : « gauche +2 / droite −2 ». L'écriture hi pré-positionne 263 (retrait gauche,
`DE_start` 4) sans retirer le +2 : 232 octets au lieu de 230, tout le bas lu un mot plus loin, plans permutés. [D]
Hatari `video.c:3541-3600 @ f0736b24` : `Video_StartHBL` s'exécute à la vraie HBL, après ces écritures. Le rattrapage
live rend désormais à la ligne son état d'avant l'initialisation prématurée, applique l'écriture tardive, puis refait
`startHBL`. Le rejeu de fin de trame était déjà juste : seul le compteur vidéo live se trompait. Mesuré : 12,7 % / 6,8 %
→ 0,0 % aux trames 1000 et 2500.

**Recette et renvois.**
`NEOST_GLUE_DIAG=1 neost-headless roms/tos104uk.img --machine st --mem 1m --disk PP_001V2.ST --frames 1000` :
`[GLUE] line=263 … bytes=232` avant, plus de ligne 263 après. `compare_titles.py … --frames 1000,2500`.
`VideoGlue::liveGlueCatchUp`

## CD LGD : 11 bombes au boot, programmes AUTO tronqués (2026-11-26)

**Cas.** **CD LGD (Automation 388A/388B, 429, 439, 463A, 464C) : 11 bombes puis bureau GEM au boot** (2026-11-26)

**Défaut du média : programmes `AUTO` tronqués d'un octet, boot à pile ou face.** Le PRG (dépacker « Automation Packer
v2.5r » relogeable) finit sur 3 octets au lieu du long `00000000` de sa table de relocation. Pexec lit ce long dans sa
pile (`$175A`) ; le 4ᵉ octet est un reste, l'octet bas d'un A6 sauvé par le `movem` d'une interruption (`$7A`). TOS
reloge alors un faux offset : `$4E41` (`trap #1`) devient `$F897`, Line-F. Le reste dépend de la date des interruptions
pendant le chargement : NeoST boote 4 angles de disquette sur 8 (`--fdc-seed`), Hatari 4 graines sur 8. Un vrai ST
tirerait au même sort ([F] extrapolé de NeoST et d'Hatari ; tranché par plusieurs boots de ces disques sur un vrai ST).

**Recette et renvois.** Scan de la collection : `campaign/scan_trunc.py` (hors dépôt) ; 18 programmes tronqués de 1 à 4
octets sur 17 disques : 7 dans `AUTO`, les autres lancés depuis le menu. Copies réparées (taille allongée, octets nuls)
dans `disks/LGD/` (privé), outil `campaign/fix_reloc.py` : A_464_C boote sur les 8 graines, A_481 ne s'arrête plus.
Recette : `--probe W=AAD2:2 --probe-every 1` sur A_464_C (le mot change à la trame 377), trace des trames 376-378 →
`$FC886A add.l D0,(A1)`.

## Plein écran : toute l'image 4 px à gauche (2026-11-18)

**Cas.** **Plein écran : toute l'image 4 px à gauche** — Transbeauce 2 (menu principal), The Overscan Demos, Suretrip
49 %, shforstv (2026-11-18)

**Corrigé : le retrait gauche STANDARD recopiait le scroll d'Hatari par-dessus un repère qui le compte déjà** (même
faute que pour l'écran 153 couleurs de Closure). Ligne `glue::LEFT_OFF` (impulsion hi/lo, shift −4) : Hatari copie
depuis `raster + 2 + VideoOffset` avec `VideoOffset = −2`, puis glisse le tampon de −4 px (`video.c:3969`, `4280-4303` @
f0736b24) ; dans le repère NeoST (x = cyc − 8, DE à 4), cela pose le pixel p en x = p − 4, alors que `shEff = −4` le
posait en x = p − 8. L'algèbre de Closure (`shEff = 4 + scrollFinal`) donne 0, avec 4 colonnes de queue à l'index 0 ; le
code l'avait prévu mais attendait un exhibiteur.

**Mesuré** : menu Transbeauce 2, 243 lignes `bm=011`, image entière à 4 px d'Hatari, exacte une fois décalée (60,79 % →
0,0 %) ; Overscan Demos 15–17 % → 0,0 %, Suretrip 49 % 33,45 % → 0,0 %, shforstv → 0,0 %. Les 42 étalons `hatari`
restent verts ; 7 snapshots plein écran bougent d'exactement 4 px (rangées décalées, à quelques pixels de raster près
sur LoSTE SOWATT). Les cas 13/9/5/1 (scroll 4 px « ST Cnx ») restent tels quels, sans exhibiteur. `[F]` : même retard
pipeline supposé après DE sur lignes normales et left-off ; une capture réelle d'un écran mêlant les deux sous un même
motif vertical le trancherait (suivi : TODO, « shforstv — géométrie matérielle à confirmer », [F → A]). Le décalage a été
corrigé par l'algèbre du repère d'A40 et non par alignement.

**Recette et renvois.** Recette : `--save-state` sur l'écran puis
`NEOST_RENDER_TRACE=0 NEOST_RENDER_ALL=1 --load-state … --frames 1` (masque par ligne),
`compare_titles.py --hatari-trace video_border_h` (Hatari : « detect remove left » + « remove right full », mêmes cycles
en WS3) ; mesure du décalage ligne à ligne contre la meilleure image Hatari. `Shifter.cpp` (cas −4 du retrait gauche).
Relevé sur machine de ces lignes :
[Les captures OSSC des bordures d'overscan](HARDWARE_SOURCES.md#les-captures-ossc-des-bordures-doverscan).

## IK+ sur STE avec un TOS en E00000 : bus error en FC000C (2026-10-22)

**Cas.** **International Karate + (IK+)** sur STE / TOS 256 Ko — bus error à `$FC000C` (2026-10-22, signalé par
l'émulateur ASE)

**Fidèle, rien à corriger.** Le générateur aléatoire du jeu indexe la ROM ST : `lea $FC0000,a0` puis
`move.w (a0,d0.w),d0` à `$36D2`. Avec un TOS en $E00000, rien ne décode $FC0000 : le GST MCU du STE (schéma ST4081S,
`gstmcu.v` : /ROM2 ne couvre $FC0000-$FEFFFF qu'avec la sangle `tos192k` ajoutée par MiSTer) ne rend pas DTACK, d'où une
bus error. [D] MiSTery `gstmcu/hdl/gstmcu.v:121,193-196 @ 4a6db7cc` pour le décodage de /ROM2 ; [E] la feuille du schéma
ST4081S n'est pas citée (tranché par `extern/mistery/doc/ST4081S.PDF`, décodage de /ROM2). Le jeu a détourné les vecteurs 2-11 vers du code vivant ($14FA) et finit par exécuter de la RAM vide. ASE
fait répondre la fenêtre (« inconclusive » selon son auteur) ; Hatari ([D] `cpu/memory.c:1784 @ 36a8acf0`) et NeoST la font fauter, comme
le matériel. IK+ est un titre STF : sur STE, utiliser un TOS 1.x, ou un correctif STE.

**Recette et renvois.** Garde : `neost-headless roms/etos256us.img --machine ste --bus-selftest` (« STE $FC000C
faute »). Rejoué sur `disks/ik_plus.STX` : ST + `tos102uk` = démo normale, image identique à l'oracle à la trame 1800 ;
STE + `tos206uk` : `--break 36D2` s'arrête trame 1727 (`D0=$C`), puis double faute, vecteur 2, SSP=$6. L'oracle Hatari
STE échoue aussi (« BUM COPY..... » dans la démo à la trame 1800, puis sortie avant la trame 2400). STE + `tos162uk` :
pas de halt en 6000 trames (chemin non exercé dans ce délai).

## Froggies Over The Fence : TOS Atari exigé, programme 6301 non reconnu (2026-10-20)

**Cas.** **Froggies Over The Fence** (3 disquettes, `disks/etalons/froggies_over_the_fence/`) (2026-10-20)

**Deux causes, une par couche.** (1) **Fidèle sous EmuTOS : la démo exige un TOS Atari.** ST 1 Mo, EmuTOS 192 FR :
panique « Line F Emulator » à `pc=$8000C` en noir sur noir ; le chargeur appelle `Rwabs(0, $30000, 8, 1, A:)`, qui rend
−14 `E_CHNG`, et saute sur de la RAM vide. Hatari + EmuTOS : même `D0=$FFFFFFF2`.

(2) **Corrigé : menu inerte sous TOS 1.02.** Le pointeur ne bougeait ni à la souris ni aux flèches, alors qu'il bouge
chez Hatari. Le programme 6301 de la démo n'était pas reconnu : NeoST calculait un vrai CRC32, alors que l'empreinte
d'Hatari ([D] `utils.c:48 @ 36a8acf0`) teste `(c & 0x80) ^ (crc & 0x80000000)`, en pratique un OU. Boot-stub : `0xed260822` au lieu de
`0x2efb11b1`. Après correction, A/B flèche droite tenue 200 trames : même position du pointeur que chez Hatari ; les
trois disquettes tournent (Overlanders « Jess's Greatest Hits », ST Connexion « Art Gallery », Legacy), changements de
disquette compris.

**Recette et renvois.** TOS 1.02 FR, ST 1 Mo. Pilotage par `--server` : flèches (`key make 4D`…), clic par le 0 du pavé
(`$70`), `insert A` à l'invite « INSERT DISK n ». ⚠ `--key-down N C` prend un CARACTÈRE, pas un scancode.

## Cuddly, The Fullscreen Demo : VBL anticipée de 48 032 cycles (2026-10-19)

**Cas.** **Cuddly — The Fullscreen Demo (TCB)**, double faute avec faux diagnostic blitter (2026-10-19)

**Corrigé** : le snapshot utilisateur montre `PC=$C782`, A4 et A7 impairs. Le rendu utilise A7 comme table ; une VBL
anticipée l'interrompait et corrompait ses entrées. Cause : l'impulsion hi-res de bordure traversant X=0 faisait
verrouiller 501×224 cycles au lieu de 313×512, soit 48 032 cycles trop tôt. Relire la géométrie au signal VBL (X=64/68),
réarmer les événements futurs et adapter la fin de trame. Le diagnostic `$FF8A3C, PC=$FC0638` était une ancienne sonde
blitter EmuTOS : les erreurs d'adresse et imbriquées sont désormais relevées.

**Recette et renvois.** Reproduction indépendante avec `TCB_FULL.PRG` dans `AUTO/` d'un dossier GEMDOS, obtenu depuis
[l'archive TCB](https://fujiology.org/ST/T/TCB/TCB_FULL.ZIP). ST, 1 Mo, `etos192fr`, disquette formatée : ancien binaire
en halt vers la trame 457 ; corrigé : 1 800 trames sans halt. Six contrôles synthétiques PAL↔mono échouent avant et
passent après. Ce contrôle ne prétend pas à une égalité pixel du plein écran ; l'étalon d'intro existant ne couvre pas
cette partie. Un état déjà gelé conserve la mémoire corrompue : relancer depuis un reset.

## Pirates, écran d'intro : bruit non reproduit, logo tiré au hasard par XBIOS Random (2026-11-04)

**Cas.** **Pirates (1989)** (MicroProse) `[cr Delight]`, écran d'intro

**Non reproduit — tirage au hasard (2026-11-04).** Le « bruit » d'Hatari à ~184 couleurs, noté à la passe du 2026-11-03,
ne se reproduit pas : TOS 1.04 FR, `--auto A:\PIRATES.PRG`, `compare_titles`, 73 couleurs des deux côtés et 0,0 %
jusqu'à la trame 2255 en ST et en STE. Les conditions exactes de la passe d'origine n'ont pas été gardées, sa cause
reste donc inconnue.

L'écart de 6 à 16 % qui suit, et les 0,63 % sur la couleur du sous-titre, jaune contre cyan, en 4 Mo et en 60 Hz,
viennent du programme : il appelle deux fois XBIOS `Random` en `$36C9C`, et [C] TOS 1.04 `$FC1C76` sème cette suite une
seule fois, sur `_hz200` copié en moitiés haute et basse. Relevé à ce point : `$00F8CDE2` puis `$00722A6B` sous NeoST,
`$00303A7D` puis `$0045F713` sous Hatari, avec 6 tics de `_hz200` d'écart depuis le boot. Le lien entre ces tirages et
l'ondulation du logo se lit dans le code d'appel, la forme exacte n'a pas été recalculée.

**Recette et renvois.** Ne pas rouvrir sur un écart du logo ou du sous-titre. Pour comparer ces écrans, il faudrait
partir de la même valeur de `_hz200`.

## Stardust : jeu STE seulement, double faute sur ST comme Hatari (2026-07-09, clos le 2026-08-25)

**Cas.** **Stardust (1994)** (Daze)

**Fidèle (2026-07-09) : jeu STE seulement, le « crash ST » est celui du matériel.** Sur `--machine st` le jeu lit
`$FFFF8900` (son DMA **STE**) à PC=$38800 → bus error : **Hatari HALTE aussi** (« double bus/address error => CPU
halted ») → pas un bug NeoST. Sur `--machine ste` (tos162fr, 1 Mo) : intro crack HARDCORE + « présente STARDUST »
rendus. ⚠ Après l'intro → noir (multi-disque « Disk 1 of 3 » / touche — non creusé).

**Double faute sur ST : suivi clos (2026-08-25), écart non reproduit.** NeoST **halte** lui aussi, sur la MÊME instruction que
Hatari : `$FC5082 move.l A3,-(A7)` avec `A7=$4E7340E7` **impair** (le handler bus error du TOS, entré en `$02FC0B50`,
recharge un A7 corrompu) → erreur d'adresse + SSP impair = double faute (porte Hatari [D] `cpu/newcpu.c:3076-3079 @ f0736b24`, porte
Moira `MoiraExceptions_cpp.h:281-282`).

Mesures : `--frames 1827/2000/2500` → **0 instruction** après la trame ~1826, préemptions figées à 3053, capture 100 %
noire ; oracle Hatari → `cpu exception 3 currpc fc5086 buspc fc5082 … fault_e3 4e7340e5` puis « Detected double
bus/address error => CPU halted! ». Cause de l'observation d'origine **indéterminée** (le chemin de halt existait déjà
au 2026-07-09). Seul écart réel, corrigé : NeoST haltait en **silence** →
`[cpu] 68000 halted: double bus/address error while taking exception vector 3 (SSP=$…)` (`src/core/Cpu68k.cpp`,
`didHaltCPU`) + ligne de bilan `[headless] CPU halted …`.

**Recette et renvois.** Lancer sur **STE**. Le halt ST est **fidèle** et désormais journalisé.

## Arkanoid : boucle d'attente sous TOS 1.02, jouable sous TOS 1.00 (2026-08-25)

**Cas.** **Arkanoid (1987)** (Imagine)

**Fidèle (2026-08-25) : le jeu dépend de la version de TOS.** Sous **TOS 1.02** le jeu boucle à l'infini sur
`$31736 tst.b $26e7 / bne` : NeoST **et Hatari** bouclent identiquement, état machine **byte-identique** (`$26E0` =
`00 00 00 00 00 00 01 3f …`, D0-A7 identiques, `$3173E` jamais atteint en 20000 VBL ; watchpoint Hatari sur `$26e7` =
UNE seule transition 0 → $3F). Sous **TOS 1.00 US/UK**, `$26E7` vaut `$00` des deux côtés, la boucle tombe et le jeu est
**JOUABLE** — dans NeoST comme dans Hatari.

La boucle est l'attente clavier « 1 ou 2 joueurs » du titre (+ code triche « PAJ ») : les pistes **protection / 2ᵉ
chargement / IRQ sont RAYÉES** (aucun vecteur $47 pendant le gel ; seuls $1C et $45 — le poll flopvbl du TOS
`$FC1BC6`/`$FC1C0A` continue, mais il n'est pas du jeu).

Le chargeur `AUTO/STARTGEM.PRG` liste **deux** dates ROM en `$FC0018` (`$11201985` = TOS 1.00, `$04221987` = TOS 1.02)
et applique des patchs **exclusifs** ; toute autre date → « Error! - Can't work with this TOS-version. » (reproduit avec
tos104uk et tos100fr).

**Recette et renvois.** Lancer sur **tos100us/uk** + touche « 1 » → ROUND 1. ⚠ Le disque `Arkanoid (1987)(Imagine).st`
n'est **plus dans le dépôt** (supprimé incidemment par `45f9a65`, qui a aussi effacé `carts/Buggy Boy.img`) ;
`Arkanoid II [cr Replicants][t]`, lui, va **jusqu'au jeu** (double-clic `DOH1.TOS` → ROUND 01). Balayage sans effet :
tos102fr/uk/us, 512k/1M, `st`/`megast`, MEGA TOS, avec et sans `--fastfdc`.

## Closure : 27 px de la ligne 0, Hatari colore avec des écritures à venir (2026-09-01)

**Cas.** **Closure (Sync)** — les 27 px de la ligne 0

**Fidèle (2026-09-01) : c'est Hatari qui anticipe.** Résidu de la correction du 2026-08-30 (écran 153 couleurs) : 27 px,
tous sur la ligne 0 du buffer (`sl=34`, la première ligne affichée, celle qu'ouvre le retrait de bordure haute), chacun
d'une couleur voisine d'un cran.

**Mesuré**, pas déduit : en instrumentant `Spec512_StartFrame` (arbre `extern/hatari` gitignoré, sonde révoquée et
binaire rebâti au pin après coup), l'amorce de palette d'Hatari pour cette ligne vaut
`000 100 200 210 310 310 320 420 430 531 442 541 552 652 652 763` — **exactement, sur les 16 registres**, le bloc que la
démo écrit aux cycles **438-508 de cette même ligne 34**, soit 380 cycles APRÈS les pixels qu'il colore. Le faisceau au
cycle 56 ne peut pas afficher une couleur écrite au cycle 446 : NeoST, qui applique chaque écriture à son cycle, est
fidèle.

**Mécanisme** dans le code d'Hatari (`Spec512_StartFrame`, [D] `spec512.c:233` et `video.c:3429 @ f0736b24`) :
[HATARI_DIVERGENCES § 2](HATARI_DIVERGENCES.md#2-vidéo-glue-mmu-shifter--shiftercpp-videogluecpp-videocountercpp--videoc-spec512c),
écarts voulus, « Première ligne quand la bordure haute est retirée (A41) ». Contexte relevé par la sonde :
`vover=3 nStartHBL=34 STScreenStartHorizLine=0 OVERSCAN_TOP=29 nScanLine=29 skip=5`.

**Recette et renvois.** Ne PAS corriger vers Hatari. L'étalon `closure` reste `ref_kind: snapshot` **définitivement** :
le minimum a été CHERCHÉ (70 trames NeoST voisines balayées contre l'oracle commis — 27 ou 43 px, jamais 0), ce n'est
donc pas un défaut d'alignement de capture. Recette de la sonde : `fprintf` de `pHBLPalettes[0..15]` dans
`Spec512_StartFrame`, confronté au bloc de fin de ligne 34 de `NEOST_SPEC512_TRACE`. ⚠ Piège rencontré : la trace
`--trace video_color` d'Hatari doit être armée sur LA MÊME trame (`--parse` + `b VBL = N :once :file …`, et l'égalité
s'écrit `=`, pas `==`) — la palette d'init de cette démo change à chaque trame, comparer deux trames différentes envoie
sur une fausse piste.

## No Cooper en machine=megast : double faute de bus en FF820F, comme Hatari (2026-08-30)

**Cas.** **No Cooper (1984)** en `machine=megast`

**Fidèle (2026-08-30) — halt du CPU, et Hatari halte pareil.** Rapport GUI : « plante après la page 1, puis la page 2
avec la musique, puis Return Return ». Ce n'est pas une image fausse : dès que la démo prend la touche qui fait avancer
la partie, le 68000 part en **double faute de bus** (exception vecteur 2) et la machine gèle. Le profil machine seul est
en cause, pas la ROM — matrice `{megast, st}` × `{tos104fr, etos192fr, tos102uk}` : halt sur les trois `megast`, aucun
sur les trois `st` (la démo déroule ses parties). Sans appui touche, `megast` tient 9 000 trames.

**Oracle** : Hatari en `--machine megast`, même ROM, espace injecté par `--cmd-fifo`, donne
`Bus Error reading at address $ffff820f, PC=$58` puis `Detected double bus/address error => CPU halted!`.

**Apparié à l'INSTRUCTION PRÈS** (2026-08-30, une fois la faute journalisée) : NeoST dit
`reading at address $00FF820F, PC=$000056`, Hatari `reading at address $ffff820f, PC=$58` — même adresse (NeoST la
masque en 24 bits, Hatari montre le miroir 32 bits), même sens, et le PC ne diffère que de la convention de prefetch :
la mémoire en $56 porte `$4228 $FA0F` = `clr.b $FA0F(a0)`, donc NeoST nomme le DÉBUT de l'instruction et Hatari le mot
d'extension (son `op_e3=4228` le confirme).

**LA CAUSE, matérielle** : l'adresse fautive `$FF820F` est l'une des deux que le chipset **Ricoh** du ST simple laisse
« void » (lecture sans faute) et que le chipset **IMP** du Mega ST fait FAUTER — Hatari le modélise explicitement
(`IoMem_FixVoidAccessForST` / `ForMegaST`, [D] `ioMem.c:156-196 @ 36a8acf0`) et NeoST le porte (`Bus.cpp`, bloc « Différences de chipset
selon le modèle »). La démo lit donc un registre qui répond sur un ST et faute sur un Mega ST ; son gestionnaire part en
vrille et double-faute. **Remède : `machine=st`.**

**Recette et renvois.** ⚠ Piège d'injection : la démo n'accepte l'espace qu'à partir de l'écran « PRESS SPACE TO GO ON »
(~VBL 2800 sous `tos104fr`) — une injection plus tôt ne fait RIEN et donne un faux « Hatari ne plante pas ».
`hatari_oracle.sh` ne sait pas taper : `--cmd-fifo` + `hatari-event keydown 57` (cf. la note de l'étalon `nocooper`).
Vérifié aussi que le correctif du retrait gauche MED de Closure, du même jour, n'y est pour rien — le binaire de
`4c38cc0` halte à l'identique

## Vroom (Lankhor), image sans suffixe : relocation tronquée de VROOM.PRG (2026-11-04)

**Cas.** **Vroom (1991)** (Lankhor)

**Défaut du média : cause trouvée sur cette image, réparable ; ⚠ contradiction avec le fer non levée (2026-11-04).**
`AUTO\VROOM.PRG` fait 2442 octets : l'en-tête, 2412 octets de texte et 2 octets de relocation au lieu de 4. Sur 102
images `.st`, seule une autre, Switchblade, porte un fichier de ce genre.

**TOS 1.62, grade C** : `$E08A34-$E08A50`, `Pexec` lit 4 octets en `-$1C(A6)`, ignore le résultat (`D0=2`) et teste le
long entier. Le mot bas reste celui de la pile : `$00E0`, haut de l'adresse de retour du `jsr $E09102` en `$E08BAA`. TOS
ajoute la base `$AA9A` au long en base+`$E0`, `$2118` devient `$CBB2`, et le chargeur exécute `move.w #$1A8,$CBB2.w`,
soit une erreur de bus. Si une VBL tombe avant le `link` de `Pexec`, sa sauvegarde des registres efface ce mot. TOS 1.04
et 1.06 lisent de même, ce résidu mène chez eux au retour au bureau, chemin lu sans le détailler.

**Contre-épreuve** : la taille seule portée à 2444, les octets suivants valant déjà zéro. 1 Mo, SPACE, 24 graines : TOS
1.62, 17 échecs à 0 ; TOS 1.06, 16 à 0 ; TOS 1.04, 14 à 0. Hatari, TOS 1.62, 8 sur 8 après réparation contre 3 sur 8
avant.

**Le fer** : le mainteneur se souvient d'un Vroom cracké, sur un STE de 1 Mo, jamais planté au démarrage, même après un
reset. La version de ce crack n'est pas connue. Il n'a plus cette machine ; son TOS et son disque sont inconnus. À ces
taux, une dizaine de démarrages sans échec serait très improbable avec ce fichier sous TOS 1.04, 1.06 ou 1.62, donc
l'hypothèse la plus simple est un autre fichier ou un autre TOS. C'est une déduction, pas une mesure.

**Recette et renvois.** Copie réparée, non versionnée : `tools/fix_short_reloc.py IMAGE SORTIE`. Cœur libretro
(2026-11-25) : sous TOS 1.04 la machine reste au bureau, disquette sans autre programme ; le **repli de TOS**
(`docs/LIBRETRO.md`) relance seul avec TOS 1.02 ou EmuTOS, où la course démarre. Un tiers équipé d'un STE peut relever
la taille du fichier et lancer `tools/make_reloc_probe.py`. Si la sonde reste intacte sous TOS 1.62, NeoST et Hatari ont
tort tous les deux. Le bruit sous TOS 2.06 vient de la désélection du lecteur par la VBL du jeu, détaillée dans
[Vroom sous TOS 2.06](#vroom-sous-tos-206--la-vbl-désélectionne-le-lecteur-pendant-le-chargement-2026-11-04).

## Vroom STE : image Elite rejouée, image sans suffixe retirée (2026-11-05)

**Périmètre actuel : seule l'image `[cr Elite]` reste dans la ludothèque.**
Le mainteneur a demandé le retrait de l'image sans suffixe après la campagne
décrite ici et dans l'archive. Ses six scénarios sont archivés dans
`tests/replays/archive/vroom_retired.json` et ne font plus partie des suites
actives. Les mesures qui suivent décrivent les médias avant ce retrait ; les
défauts restent documentés, sans être déclarés corrigés. Pour rejouer un cas
archivé, il faut rétablir explicitement l'image privée dont l'empreinte est
consignée et passer `--manifest tests/replays/archive/vroom_retired.json`.

**Image sans suffixe : trois causes distinctes**, isolées dans NeoST et laissées sans correctif. Dossier complet (menu
atteint selon l'image et le TOS, Timer A relancé après son arrêt, phases audio de NeoST et d'Hatari) :
[archive](archive/VROOM_IMAGE_RETIREE_2026-11.md).

- Relocation tronquée au démarrage :
  [Vroom (Lankhor), image sans suffixe](#vroom-lankhor-image-sans-suffixe--relocation-tronquée-de-vroomprg-2026-11-04).
- Désélection du lecteur pendant une lecture : [Vroom sous TOS 2.06](#vroom-sous-tos-206--la-vbl-désélectionne-le-lecteur-pendant-le-chargement-2026-11-04).
- Relance audio après arrêt : le Timer A expire pendant la section masquée `$588B2`, TACR est arrêté en `$588BA` avec
  IPRA encore à `$20`, et le gestionnaire `$58A50` réarme TACR=1 en `$589BC` ; la lecture suivante écrase la table audio
  et le gestionnaire (`$5888E`, `$58A10`), d'où bombes et double faute. Reproducteur : TOS 2.06 UK, STE 1 Mo, graine 5,
  SPACE à 2000 tenu 8 trames, un seul Fire à 6040 tenu 20 trames ; Hatari `f0736b24`, graine 5, atteint le menu.
  Diagnostic archivé `vroom_tos206_audio_stop` : sortie du titre à 6040, relance du timer audio, bombes puis halt
  NeoST. La réussite d'un autre moment d'appui ne ferme pas ce défaut.

**[B] Motorola MC68901, janvier 1984, §3.3.1–3.3.2, p. 3-3 et 3-5** :
un bit pending s'efface par IACK, écriture IPR ou désactivation du canal
IER. L'arrêt TACR n'est pas un acquittement. Source locale
`extern/datasheets/MC68901_Jan84.pdf`, SHA-256
`5441a092562cc5b55bb167298030647622132e0061c0be8d976e25fb60ba959c`.
Effacer IPRA à l'arrêt du timer serait donc un contournement injustifié.
**[F]** La phase exacte conduisant à cette collision sur le vrai STE reste
à établir. L'absence de plantage chez Hatari à cette graine ne la tranche pas.

Diagnostics archivés, encore rouges (la commande doit rendre 1) :

```sh
python3 tools/run_game_replay.py --manifest tests/replays/archive/vroom_retired.json --only vroom_tos206_audio_stop,vroom_tos206_ste_race
```

Ce qui trancherait sur le fer (sonde `tools/make_reloc_probe.py`, STE 1 Mo sous TOS 1.62) : [TODO](../TODO.md), ligne
Vroom du tableau des bugs ouverts.

### Elite sous TOS 2.06 : intro qualifiée et course rejouée (2026-11-05)

**Périmètre : STE 1 Mo, TOS 2.06 UK, image Elite intacte, FDC normal.**
Le nouveau parcours `vroom_elite_tos206_ste_race` atteint le menu
**ARCADE / JOYSTICK / AUTO**, la grille puis la conduite. SPACE reste à
2000 et 3008 ; le joystick et la souris sont décalés de 2224 trames par
rapport au parcours 1.62 : Fire à 6040, première sélection à 6860,
démarrage à 7764, accélération à 9024. Sans ce décalage, Fire arrive trop
tôt et la démonstration automatique finit par rouler : ce n'est pas une
partie pilotée. Les graines NeoST et Hatari sont 1, indépendamment.

Les captures inspectées aux trames 7724, 8974, 9324 et 9624 donnent
**0,05 / 0,03 / 0,02 / 0,18 %** face à Hatari `f0736b24`, sans patch TOS,
fast boot ou fast FDC. Fenêtre ±40 et seuil 0,5 % conservés ; les empreintes
`scene_hashes` gardent les étapes du parcours. Le verdict reste de grade D.

Un pilote visuel externe poursuit ensuite la course à partir de la trame
10001, par les seules commandes joystick, et franchit **Lap 1**. Ses
entrées figées sont rejouées **depuis reset sur 18 001 trames**, sans
chargement d'état ; l'image finale est identique à celle du pilotage.
Le manifeste de novembre `tests/replays/archive/vroom_laps_2026-11.json` garde
ce résultat à l'échelon **snapshot**, avec les empreintes des médias.
Il complète le tour Elite sous 1.62, sans valider toutes les issues du jeu.

**Intro rayée, graine 5 : une trame transitoire, mécanisme localisé.**
La recette initiale (SPACE 2000/3008, Fire 6040 tenu 20 trames) est
rejouée sans autre entrée. Parmi les **61 captures consécutives 8470–8530**,
seule **8500** est rayée ; les 60 autres sont identiques entre elles.
L'image initialement signalée est reproduite à l'octet, puis **8501**
retrouve spontanément l'intro lisible. Aucun halt ni chargement supplémentaire.

Les traces depuis reset et la reprise d'un état à 8495 concordent. Dans
la trame fautive, le basculement 60 Hz en `$E558` se date à la ligne 33,
cycle **500**, contre **480** à 8499 ; le retour 50 Hz est à 34:40.
Après lecture de `$FF8209` par le stabilisateur `$E58A–$E590`, les
écritures de résolution arrivent à **34:504 / 35:8**, contre
**34:508 / 35:12**. Les bascules de fréquence des lignes suivantes se
font à **372/380**, contre **376/384** : le retrait droit est manqué.
Le rendu consomme alors **184 au lieu de 230 octets** par ligne pleine,
ce qui explique les bandes sans corruption permanente de l'image.
À 8501, les dates et les 230 octets reviennent.

**Contre-épreuve longue : Hatari reproduit aussi la trame rayée** (20 occurrences sur 1 000 trames sans entrée
hôte, dont 8054, capture à VBL 8055). Sous la
même configuration (STE, TOS 2.06 UK, graine 5), sans aucune entrée hôte,
les traces `video_sync,video_addr` de 8000 à 8999 contiennent **20 séquences**
avec le basculement à 33:500, le retour à 34:40 et le compteur `$026A0E`
à 34:80. La première est à 8054. Les captures prises aux VBL 8054, 8055
et 8056 montrent respectivement une intro lisible, rayée, puis lisible.
La capture rayée correspond donc à la trame achevée 8054. Le premier
témoin court avait manqué ces occurrences ; son écart de 62,67 % ne
permettait pas de conclure à une faute propre à NeoST.

Le mécanisme est désormais précis : après le préchargement 60 Hz, le
retour à 50 Hz à 34:40 conserve le départ anticipé de la ligne, à 52 au
lieu de 56. Le compteur expose **14 au lieu de 12** à 34:80. Le programme
soustrait cette valeur de 16 puis attend par `lsl.w D2,D4` ; ces deux
unités en trop raccourcissent l'attente de quatre cycles. Le retrait
droit est ensuite tenté à 372/380 au lieu de 376/384.

**Sonde horizontale indépendante du jeu :**

```sh
python3 tools/probe_vroom_intro_glue.py
```

Elle rejoue les deux séquences, translatées des lignes 33–36 aux lignes
99–102 pour isoler l'horizontal, sans CPU ni données du jeu. Le modèle
GSTMCU `4a6db7cc` et NeoST donnent **160 puis 230 octets** pour la séquence
normale, **162 puis 184** pour la tardive. La fin DE normale reste décalée
de quatre cycles entre modèles (écart déjà décrit dans GLUE_SWEEP), sans
écart d'octets ; la séquence tardive concorde aussi sur les fenêtres DE.
Le témoin reçoit les chutes d'AS, NeoST les dates AS+8 du banc CPU/raster
existant. Ce choix est explicite, sans recalage propre à Vroom.

Le schéma **[B] Atari ST-4081 rév. A, 27 octobre 1988, feuille 29** montre
les décodeurs CPAL/CNTSC et les registres successifs du départ HDE
(PT004/PT010/PT017/PT026). Il soutient le mécanisme à mémoire ; il ne
valide pas à lui seul les dates numériques de ce rejeu. SHA-256 du PDF :
`935c4dd9a09a9af8f738276ccfeb32ee8d8e254a8d0985dad57a23326fcdfc9f`.

Aucun changement CPU/GLUE n'est déduit de ce cas. **L'accord des modèles
ne prouve pas le comportement matériel** : restent à mesurer la latence
d'entrée VBL et la fréquence des trames rayées sur un STE réel. Modifier
la lecture du compteur ou avancer globalement les écritures pour effacer
cette trame masquerait une séquence reproduite par les deux témoins.

**Game Over à zéro point : défaut du média Elite, reproduit dans Hatari.**
L'ancien pilotage `vroom_elite_ste_lap.joy` transposé de 2224 trames
finit à zéro point dans NeoST, contre 60 dans Hatari. Leurs issues
initialement différentes ne comparaient donc pas le même état du jeu.
Le contre-exemple `vroom_elite_tos206_gameover_zero` conserve les
entrées du menu, puis accélère sans braquer (`F*20 .*2964 U*14000`,
départ 6040) : Hatari affiche lui aussi les bandes et deux bombes à 22000.
Ce témoin ne modifie ni le disque ni la mémoire du jeu. Les données de scores de ce média sont invalides ; le premier
témoin Hatari marquait 60 points, ce qui masquait le défaut.

Les captures RAM et le désassemblage donnent la chaîne causale suivante
(image SHA-256 `4c2f63befd89e4a55b5867dbc744a93bc2210504889ce48f18736de6635461a2`) :

- Le chargeur `$1E670` lit piste 78, face 0, secteur 1 ; `$1E6AA` copie
  108 octets à `$73E0`. Dans les deux émulateurs, ils sont identiques aux
  octets bruts de l'image à l'offset 798720, sans validation.
- `$40D0` lit le score courant à `$74B8`. S'il est nul, `$40D6` saute
  directement à `$4170`, sans remplacer le classement. Avec 60 points,
  Hatari passe par `$4162` et remplace les valeurs ; ce chemin masquait
  le défaut du média dans la première comparaison.
- Avec zéro point, `$4216` lit `$9786EB66` dans la dernière entrée
  (`$7400`). La division non signée par 10000 à `$117CE` déborde ; la
  valeur `$EB66` devient un indice de glyphe. `$13C24` écrit alors à
  `$FFC97A` dans l'ancien parcours (`$FFC976` sans braquage), ce qui
  déclenche l'erreur de bus. Le handler `$12E34`
  exécute `RTE` sans supprimer la cause.

Le cœur CPU/FDC n'est pas modifié pour masquer ce défaut logiciel.
Une expérience sur une **copie jetable** a aussi montré que réinitialiser
les 108 octets directement sur disque casse le chargement. Leur rôle
exact dans ce chargement reste à isoler ; les traiter comme un bloc de
scores indépendant n'est pas une réparation sûre. L'original reste intact ;
aucun correctif de l'image n'est livré. La fréquence matérielle du plantage
reste non mesurée.

Quatre diagnostics **snapshot** séparés conservent la trame rayée, son
rétablissement et les bombes après Game Over (ancien pilotage et accélération
sans braquage). Leur succès signifie
uniquement « défaut/état reproduit », jamais « compatibilité validée ».
Le contre-exemple Hatari montre les mêmes bombes mais pas les mêmes bandes
(44,93 % de pixels différents à 22000, fenêtre ±40) ; aucun accord pixel
n’est revendiqué. La nouvelle garde est donc native, elle aussi :

```sh
python3 tools/run_game_replay.py --only vroom_elite_tos206_ste_race
python3 tools/run_game_replay.py --manifest tests/replays/vroom_laps.json --only vroom_elite_tos206_ste_lap
python3 tools/run_game_replay.py --manifest tests/replays/vroom_elite_tos206_diagnostics.json --only vroom_elite_tos206_intro_raster,vroom_elite_tos206_intro_recovery,vroom_elite_tos206_gameover,vroom_elite_tos206_gameover_zero
```

Pour observer chaque trame autour du défaut, reprendre les arguments du
diagnostic `intro_raster`, porter `--frames` à 8531 et ajouter
`--shot-from 8470 --shot-every 1 /tmp/elite-intro-`.

### Vroom : parcours de conduite rejoués

**Un tour complet de l'image Elite rejoué sous chaque TOS.**
Les disquettes et ROM d'origine sont inchangées, STE 1 Mo, FDC normal.
Le [manuel Lankhor, pages 4–5](https://www.atarimania.com/st/files/vroom_lankhor_manual.PDF)
décrit les commandes : en mode souris manuel, bouton droit pour monter les
rapports, gauche pour descendre. Le joystick est disponible en arcade.
Rester au point mort après un clic gauche ne démontrait donc aucun défaut.

`vroom_elite_ste` couvre uniquement la sortie d'intro. Le parcours `vroom_elite_ste_race`, avec contrôle snapshot
des scènes inspectées, quitte l'intro puis le titre, choisit
**ARCADE / JOYSTICK / AUTO**, démarre et accélère avec un braquage à droite.
Captures inspectées : menu à 5500, grille à 6750, conduite à 7100 et 7400
(281 km/h). TOS 1.62 UK, graines NeoST/Hatari 1 : écarts respectifs
**0 / 0,48 / 0,02 / 0,34 %**, fenêtre ±40, seuil 0,5 %.
Ce parcours court ne couvre pas un tour complet ; il ne prouve pas la fidélité matérielle.

Le parcours `vroom_tos206_ste_race` de l'image sans suffixe (TOS 2.06 UK, graines 5, dernière capture rouge à
12,35 %) est archivé, comme `vroom_tos206_ste`, `vroom_tos206_megaste` et le tour `vroom_tos206_ste_lap` :
`--manifest tests/replays/archive/vroom_retired.json`, détail dans l'[archive](archive/VROOM_IMAGE_RETIREE_2026-11.md).

**Parcours longs natifs (2027-01-01)**. Les deux captures de novembre sont reproductibles
avec le cœur `c9c16f53a` et les commandes de `tests/replays/archive/vroom_laps_2026-11.json`.
Sur le cœur actuel, ces mêmes commandes donnent « Lap 0 » sous 1.62 et le tableau des scores
sous 2.06. Retirer les neuf lignes ajoutées en haut du cadre PAL ne suffit donc pas.

Depuis novembre, la cadence du WD1772 et la transmission du joystick par l’IKBD ont changé
(voir les étalons du 2026-12-28 dans le journal des changements). Sous 1.62, le premier
Espace à la trame 2004 comme dans le parcours court permet de reprendre la main.
Avec les anciennes directions, le premier écart de score observé après accélération
(lecture de `$74B8` toutes les dix trames) survient à 7300 sous 1.62, 73 contre 71,
et à 9270 sous 2.06, 0 contre 1. Ce relevé ne date pas la première divergence CPU.

Pour enregistrer les nouveaux braquages, un pilote externe a lu la position latérale
(`$CF28` sur cette image) toutes les cinq trames et envoyé uniquement des commandes joystick.
Les fichiers `.joy` figent ces commandes. Le [rejeu](TEST_SOFTWARE.md#vroom-ste--parcours-de-jeu-couverts)
repart du reset sans état sauvegardé ni sonde, sur STE 1 Mo, FDC normal, graine 1.
Les captures finales des deux TOS montrent **Lap 1** et la poursuite de la course.

```sh
python3 tools/run_game_replay.py --manifest tests/replays/vroom_laps.json
```

Les deux résultats **SNAP** sont comptés à part des comparaisons Hatari.
Le manifeste conserve les commandes, les empreintes des médias, la taille
et l'empreinte RGB de la scène finale inspectée. Les fichiers `.joy` ne
contiennent que les commandes hôte. Un halt, une capture différente ou
absente, ou une modification des médias invalide ce contrôle. Ce sont des
gardes **snapshot**, pas une preuve matérielle ni une résolution des
collisions de démarrage.

`scene_hashes` (captures NeoST inspectées, échelon snapshot, exigées pour ces parcours) et `compare_titles.py --mouse` :
[Souris : `compare_titles.py --mouse` et `scene_hashes`](HATARI_AUTOMATION.md#souris--compare_titlespy---mouse-et-scene_hashes).

## Vroom sous TOS 2.06 : la VBL désélectionne le lecteur pendant le chargement (2026-11-04)

**Cause démontrée dans NeoST, cœur inchangé.** L'écran bruité est distinct du
halt de démarrage décrit dans [TOS 2.06](#tos-206--la-vbl-écrase-le-contexte-sur-la-pile-temporaire-2026-11-04). La recette initiale a été retrouvée dans
les anciens scripts temporaires `vfix/ste.py`, `vfix/ms.py` et `play4.joy` :
SPACE aux trames 1300, 1600, 2000, 2500, 3200 et 4000, tenu **12 trames** ;
joystick à 1000, capture à 5200. La copie réparée de la relocation reproduit
exactement les taux initiaux, graines 1 à 12 :

- STE 1 Mo : bruit aux graines 2, 5, 7, 9, 11 et 12, soit 6/12 ;
- Mega STE 4 Mo : graines 2, 7, 10 et 12, soit 4/12 ;
- Hatari `f0736b24`, STE 1 Mo, graines 1 à 8 : bruit aux graines 3, 5 et 6.
  Capture NeoST 2 / Hatari 3 à 5200 : **0,0 % d'écart**.

Le titre est correct à 3250, le bruit apparaît avant 3500, sans halt CPU.
La base vidéo reste `$028E00`. La trace du programme explique l'enchaînement :

1. La VBL en `$009DDC` teste le mot `$3A`. Positif, il arme l'arrêt automatique
   du lecteur : le compteur `$9E68` est décrémenté ; à expiration, `$009E04`
   écrit `$07` dans le port A du PSG, désélectionnant les lecteurs.
2. Le chargeur de cette image pose `flock` en `$030C32`, mais laisse `$3A`
   positif. Il ne protège donc pas sa lecture contre sa propre VBL.
   État à 3050 : PC=`$030CE0`, `flock=$FF00`, `$3A=1`, compteur=8.
3. Une lecture du secteur 1, piste 0, lecteur A, est engagée à environ 60987 ms.
   La VBL désélectionne le lecteur pendant l'attente : le chargeur expire,
   essaie B: (absent), puis rend `D0=-2`. `$01B334` poursuit sans tester l'erreur.
4. Le tampon non rechargé à `$05888E` contient encore des données de disque.
   `$01B338` interprète son premier mot `$6000` comme un décalage ; le mot
   `$AB1E` à `$05E88E` devient une longueur. La boucle `$01B344` recopie alors
   `$AB1E` octets vers `$021100`, traversant l'écran en `$028E00`. Les octets
   bruités y correspondent exactement au contenu disque à l'offset `$27900`.

**Contre-épreuve depuis le même état à 3050** : deux reprises de 1500
`runFrame()`, sans nouvelles entrées. Témoin : écran bruité. Variante : une seule
écriture `bus.ram[0x3b] = 0`, qui annule l'indicateur `$3A` sans changer le
compteur, le code ou les données du jeu. Résultat : menu normal. Empreintes écran
respectives `0c23ad2e9ba36c8f` et `2fed95d64b7d5801`.

Le diagnostic a ensuite été reproduit sur **l'image originale non modifiée**,
graines NeoST 5 / Hatari 3 : même bruit, 0,0 % à 5200. Le rejeu utilise désormais
cette image ; aucune préparation ni réparation du média n'est nécessaire :

```sh
python3 tools/run_game_replay.py --manifest tests/replays/archive/vroom_retired.json --only vroom_tos206_loader_collision
```

Le JSON du rejeu contient le script joystick répété 40 fois. La contre-épreuve
historique à 3050 ci-dessus utilisait la copie réparée et `--fdc-seed 2`,
`--key-hold 12`, `--frames 3050 --save-state /tmp/vroom-collision.state`.
Charger cet état dans `Machine`, puis comparer les deux reprises décrites.
`NEOST_WATCH=ff8800` et `NEOST_FDC_DEBUG=1` exposent la désélection pendant la
lecture ; depuis l'état à 3250, une trace avec `--regs --irq` expose le retour
`-2` et la copie. Toutes les exécutions directes utilisent `--disk-ro`.

Le rejeu conserve un **échec connu partagé avec Hatari**, pas une partie réussie.
Marqué `diagnostic`, il est exclu de la suite par défaut ; `--only` le demande
explicitement et son résultat est compté séparément (`DIAG`). Les parcours de
compatibilité utilisent les images originales, sans réparation du TOS ou des
disquettes. La contre-épreuve sur copie décrite ici reste un diagnostic historique.
Le contrôle courant garde le défaut sur l’original ; la copie réparée avait
uniquement servi à isoler la relocation tronquée dans l’enquête précédente.
`compare_titles.py --key-hold` et le champ `key_hold` des rejeux permettent
désormais de conserver la durée d'appui, appliquée aux deux émulateurs et
consignée dans le résumé JSON (défaut inchangé : 8).

**Limite matérielle [F]** : la cause logicielle de cette collision est isolée,
mais sa fréquence sur un vrai STE reste à mesurer. L'égalité avec Hatari ne
prouve pas la chronologie physique ; aucun contournement propre à Vroom n'est
introduit dans le cœur. SHA-256 de la copie réparée :
`94da3e1e16f296dc1d70505ff08a63b33d1348ea1fc0966f412c77ab5f08fcc4`.
ROM TOS 2.06 UK : `b776d5ade5ace0d09cb9f13a85ac07f6d492ab69fcac1b56995573f620f74e6c`.

## Lemmings : aligner le menu sur son entrée effective (2026-11-04)

**Faux échec de comparaison résolu, aucune correction du jeu ou du rendu.**
Le rejeu `[cr BBC][a]` reste au menu animé ; son script clavier/joystick
n'entre pas dans une partie à la souris. Après la correction FDC, une fenêtre
±30 centrée sur le même numéro de trame donnait 0,75–36,39 % de pixels différents.
Même ±240 ne suffisait pas.

**[D] Traces NeoST et Hatari `f0736b24`, TOS 1.02 UK original, ST 1 Mo**, mêmes
entrées du manifeste et médias inchangés, FDC normal, aucun patch TOS/fast boot :

- Premier passage dans la boucle du menu `$4370` : NeoST trame **2615**,
  Hatari VBL **3159**. Les registres concordent, ainsi que les 56 octets des
  compteurs d'animation à `$14C8A`. Le décalage de chargement vaut **544**.
- La trace NeoST de la trame 4000 et celle d'Hatari à 4544 concordent sur les
  compteurs et le traitement du défilement. Les premières ruptures de flux
  relevées sont des IRQ clavier reçues à des instants différents, les touches
  restant injectées aux dates absolues du manifeste.
- La capture NeoST est prise **après** sa trame indexée à partir de zéro ;
  la capture Hatari est prise à la VBL. À 4000, c'est donc Hatari **4545** qui
  est identique, 0 pixel. Une recherche au pas 2 autour de 4544 ne visite
  que les trames paires et manque cette image.

Le manifeste fixait alors `offset: 545` (captures Hatari décalées de +545 : chargement + convention de trame), transmis par
`run_game_replay.py` au comparateur. Depuis le 2026-11-12, il porte `offset: 544` : la capture `P<F>.ppm` de NeoST est
l'écran après F trames (`6e0361e`), et 545 tombait sur la mauvaise parité (1,57 % à 3000, 1,59 % à 4000 ; note du cas
`lemmings` de `tests/replays/replays.json`). Seuil **0,5 %**, fenêtre **±30**, pas **2** et cinq captures
3000/4000/5000/6000/8000 conservés. Les cinq captures passent à **0 pixel** ; cette validation porte sur
le menu, pas sur un niveau joué. Le choix de l'offset repose sur un même PC
d'entrée et sa convention de capture, pas sur une suppression de pixels gênants.

```sh
python3 tools/run_game_replay.py --only lemmings
```

## TOS 2.06 : la VBL écrase le contexte sur la pile temporaire (2026-11-04)

**Verdict du 2026-11-10 : course réelle de la ROM, aucun correctif d'émulation.** Le taux de NeoST (3 halts sur 256
graines) mesure son réseau discret de trajectoires, pas le matériel. Un écart antérieur de lecture du Timer B, trouvé en
route, est corrigé.

L'enquête Vroom a trouvé un arrêt distinct de l'ancien signalement d'écran bruité :
avec SPACE précoce, le TOS plante avant toute instruction du jeu. La même recette
plante sur la disquette publique `disks/diskA.st`, sans programme Vroom.

Journal des reprises du 2026-11-04, avec leurs hypothèses écartées : [archive](archive/TOS206_DOUBLE_FAUTE_2026-11.md).

### TOS 2.06 : verdict et fréquence (2026-11-10)

Même recette (STE 1 Mo, `diskA.st`, ESPACE 100/300 tenu huit trames) :

| Émulateur | Halts | Graines |
|---|---|---|
| NeoST `84c12d1` | 3 (graines 4, 69, 161) | 256 |
| Hatari `f0736b24` sans patch ni démarrage rapide | 0 | 1 024 |

La différence est significative, mais elle ne désigne pas un défaut de NeoST. La fenêtre
exposée va de `$E0FB76` (A7 écrit en basepage+`$7C`) à `$E0FB7E` (passage sur `$31D0`) :
le seul `lea`, une quinzaine de cycles. Le processus AUTO ne la traverse que **deux fois**
par démarrage avec A6 = `$CCB6`, à 8 420 cycles d'écart. Si la phase de la VBL y était
uniforme, le taux serait de l'ordre de 2 × 16 / 160 256, soit 2 × 10⁻⁴.

Elle ne l'est pas : le premier passage suit un tic du Timer C, à 200 Hz. Mesuré sur 72
graines (distance à la dernière VBL prise, `--trace --irq --regs`), il ne prend qu'une
trentaine de valeurs, groupées vers 33 000, 72 000, 112 000 et 152 000 cycles. Une même
valeur revient à l'identique (112 650 pour les graines 13, 15, 20 et 22). Les trois graines
qui haltent partagent **une seule trajectoire** : 151 750, puis 160 170, à 86 cycles de la
VBL suivante. Ses voisines, 151 578 et 151 918, passent à côté.

Pourquoi un réseau discret : chez NeoST, l'horloge du MFP part du front 0 au cycle CPU 0 et
garde un rapport exact au CPU (31 333/9 600, `src/io/Mfp.cpp`, [F] déjà consigné). La phase
du Timer C par rapport à la VBL est donc une fonction déterministe de la durée du boot, que la
graine FDC ne fait varier que par crans. Hatari tire un autre réseau, qui ne contient pas de
trajectoire touchée. Sur le fer, MFP et CPU ont chacun leur oscillateur : la phase n'a aucune
raison d'être figée, et le taux attendu redevient celui de la phase uniforme.

**Conséquence** : le mécanisme est réel (grade C pour la ROM ; fx68k reproduit la collision,
cf. « mécanisme dans la ROM »). Le taux de NeoST mesure son réseau de trajectoires, pas le matériel. Aucun
correctif d'émulation.

### TOS 2.06 : phase et rapport des horloges (2026-11-12)

Deux options de session explorent
ce que le fer explore à chaque allumage, la phase du MFP (`--mfp-phase-seed N`) et le rapport CPU/MFP (`--quartz`) :
[Modèle d'horloge](../DEV.md#modèle-dhorloge-machinerunframe). Même recette, graines FDC 1 à 256 :

| Horloges | Halts | Graines |
|---|---|---|
| quartz PAL, phase 0 (défaut) | 3 (4, 69, 161) | 256 |
| quartz PAL, phases tirées des graines 1 à 6 (43, 59, 19, 8, 1, 14 sur 64) | 3 (4, 69, 161) dans chaque cas | 6 × 256 |
| quartz 32,0424 MHz, phase 0 | 0 | 256 |
| quartz 32,215905 MHz, phase 0 | 0 | 256 |

La phase seule ne change rien : elle ne décale un départ de timer que d'au plus un cycle MFP
(≈ 3,26 cycles CPU), et la prise d'IRQ sur STOP arrondit à 4 cycles (sonde Timer A : premier
IRQ au cycle 167 798 ou 167 802 selon la phase). L'état de la machine change (empreintes
`--arch-hash-every` distinctes à la trame 340), pas la trajectoire de la course. Le **rapport**
la déplace : Timer C armé vers le cycle 5,25 M, la fenêtre vers 55 M, un écart relatif ε déplace
la phase du Timer C de ε × 50 M cycles, soit ~66 000 cycles à −0,13 % : un autre réseau, qui ne
contient plus la trajectoire touchée, comme celui d'Hatari. Sur le fer, les quartz du CPU et du
MFP s'écartent de quelques dizaines de ppm d'une machine à l'autre (relevés HWTST, 8 020 7xx à
8 021 2xx Hz sur des STE PAL ; [A] tiers, [relevés par machine](HARDWARE_SOURCES.md#hwtst-de-paulo-simoes-ljbk) : ce
tableau donne 8 020 020 à 8 021 079 Hz sur les STE, 8 021 2xx sur un Mega STE seulement), soit ~50 cycles par ppm sur ce trajet : bien plus que la fenêtre
de 16 cycles. Le taux matériel attendu reste celui de la phase uniforme (~2 × 10⁻⁴). L'option
qui le reproduirait, une graine de tolérance du quartz MFP (±ppm), n'est pas posée : [TODO](../TODO.md), item
« Tolérance du quartz MFP ».

### TOS 2.06 : recette

Reproduction minimale, STE 1 Mo, TOS 2.06 UK, SPACE tenu huit trames :

```sh
./build/neost-headless roms/tos206uk.img --machine ste --mem 1m \
  --disk disks/diskA.st --disk-ro --fdc-seed 4 --frames 800 \
  --key-hold 8 --scancode-at 100 39 --scancode-at 300 39
```

Résultat : double faute, PC=`$E0FBBC`, SSP=`$E01296`, écriture en `$E012A2`.
Sur les graines 1 à 64, seule la graine 4 halte avec cette recette. Le code de
sortie headless reste zéro : rechercher `CPU halted` dans le journal.

Pour isoler la fenêtre, ajouter à la commande `--break E0FBBC --save-state
/tmp/tos206.state`. Le premier arrêt est normal, trame 344, A7=`$3DD4`, avant
le changement de processus. Reprendre cet état avec `--load-state`, `--frames 30`,
`--trace /tmp/tos206.trace --regs --irq` et `NEOST_TRACE_CYC=1` dans l'environnement.
Sur `diskA.st`, la sauvegarde VBL fautive commence au cycle 55209572.

Empreintes SHA-256 de la reproduction publique :

- ROM : `b776d5ade5ace0d09cb9f13a85ac07f6d492ab69fcac1b56995573f620f74e6c` ;
- `diskA.st` : `aacabef42939d2217afd0482965b7a6ff5789b58fdc296922f6a18b06f390197`.

### TOS 2.06 : mécanisme dans la ROM

**[C] ROM TOS 2.06 UK**, chemin observé dans les deux disquettes :

1. Le démarrage crée un processus AUTO dont la basepage est `$CCB6`, mais dont
   l'entrée `$E0126A` est en ROM. Après `Super(0)`, `$E0127A` place A7 en
   basepage + `$100`, soit `$CDB6` : la pile temporaire occupe cette basepage.
2. À l'entrée GEMDOS de `Fsetdta`, `$E0FB76` sauvegarde A7=`$CD70` dans
   basepage + `$7C`, soit `$CD32`. `$E0FB7E` doit ensuite charger la pile noyau
   `$31D0`, mais la VBL arrive entre le `lea` en `$E0FB7A` et ce changement.
3. La trame d'exception abaisse A7 à `$CD6A`. En `$E00C16`,
   `movem.l D0-D7/A0-A6,-(A7)` descend jusqu'à `$CD2E` : D1=`$E01272`
   écrase le pointeur à `$CD32`. Sonde mémoire : `$0000CD70 → $00E01272`.
4. Au retour GEMDOS, `$E0FB98` recharge ce pointeur corrompu, interprète des
   octets de ROM comme un contexte CPU et installe A7 en ROM. La première
   écriture de pile déclenche la faute, puis la double faute.

**Contre-épreuve depuis cet état identique**, dans un pilote C++ lié au cœur :
exécuter 4000 `stepInstruction()`, puis 3000 `runFrame()`, en arrêtant si le CPU
halte. Témoin : double faute. Variante : avant chaque PC=`$E0FB76` pendant ces
4000 instructions, mémoriser les bits IPL du SR et les monter à 7 ; avant
PC=`$E0FB84`, restaurer ces seuls bits, en conservant les autres bits courants du
SR. Quatre fenêtres protégées, aucun halt, retour au bureau avec `diskA.st`.
Aucun octet de ROM, de disque ou de RAM n'est modifié par la sonde. Ce masquage
sert au diagnostic, pas à corriger l'émulation.

Le fragment original `$E0FB6A-$E0FB83`, exécuté sur les deux cœurs nus,
produit les mêmes 66 accès sans interruption. Une IRQ 4 balayée autour de la
sauvegarde du contexte provoque l'écrasement de `$CD32` **aussi dans fx68k**
(`0602ee46`), avec un gestionnaire qui sauvegarde puis restaure les quinze
registres comme la VBL. Ce témoin ne reproduit ni la carte mère ni le boot
complet : il confirme le risque architectural du chevauchement, sans valider
la phase retenue par NeoST.

**[F]** La ROM démontre le chevauchement possible des zones mémoire. Elle ne
prouve pas que les dates FDC/VBL/CPU de NeoST permettent cette collision à la
bonne fréquence : un relevé sur un vrai STE reste nécessaire. L'essai Vroom
précoce à graine 4 ne plante pas chez Hatari `f0736b24` ; les graines et les
chronologies des deux émulateurs ne sont pas équivalentes.

### TOS 2.06 : pistes écartées

Résultats des reprises du 2026-11-04, sans leur récit. Aucun des changements essayés n'est retenu dans le cœur.

- **Hatari ne halte pas.** `f0736b24`, graines 1 à 256, même recette avec `--patch-tos off --fast-boot off` : aucun halt,
  ce qui écarte son patch de checksum ROM comme explication suffisante. Graine 4 avec 129 couples d'appuis (SPACE aux
  trames `k` et `k+200`, huit trames, `k=4,8,…,516`) : aucun halt ; ce ne sont pas 129 phases distinctes, plusieurs
  appuis précoces menant à la même date d'entrée dans AUTO. NeoST sans aucun appui, graine 4 : 2000 trames sans halt.
  L'audit des patchs ROM/RAM (tableau, 21 captures) et leur effet sur la chronologie (`$E01240` au cycle 55 796 504 sans
  patch, 26 920 016 avec) figurent dans
  [Patchs TOS d'Hatari : ce qu'ils contournent](HATARI_DIVERGENCES.md#14-tos-et-configuration--machinecpp--tosc)
  (audit du 2026-11-04) ; `tools/trace_tos206_boot.py` et `tools/audit_tos_patches.py` :
  [commandes de capture et d'audit](HATARI_AUTOMATION.md#patchs-tos--capturer-le-démarrage-et-auditer-les-rom).
- **Traces appariées**, graines 4/4 (le même nombre ne garantit pas le même angle de disquette). Depuis `$E01240`, les
  **1190 premières instructions et les registres disponibles concordent**. Première divergence : après `$E0FB7A`,
  NeoST entre dans la VBL `$E00C06` au cycle 55 209 510 ; Hatari exécute `$E0FB7E` au cycle 55 811 124. Le décalage
  existe déjà à `$E01240` (55 194 832 contre 55 796 504). Aucun correctif CPU n'est déduit de cet alignement.
- **Cadence DMA, horloge SCLK du STE, ancrage des attentes d'index** : corrigés pour d'autres raisons, ils ne suppriment
  pas le halt à la graine 4. La conversion MFP d'Hatari (8 021 247 Hz au lieu de 8 021 248) conserve aussi la double
  faute.

| Essai | Résultat | Motif du rejet |
|---|---|---|
| `NEOST_RAISE_COMMIT=1` : VBL sondée par le CPU après son dispatch | La graine 4 démarre ; l'intro Vroom Elite STE reste affichée après SPACE 2000, aux trames 3000 et 4000 | Régression du rejeu `vroom_elite_ste` : 70,98 % de pixels différents du titre Hatari. |
| Broche VBL préarmée hors STOP, retard IPL de 3 cycles | La graine 4 démarre, mais Vroom Elite régresse aussi | Le banc CPU + GSTMCU régresse : en PAL, HBL NOP 176/256, NOPs 178/256, MULU 101/256 lectures identiques au RTL ; STOP 256/256 et VBL 32/32 restent identiques. Un retard uniforme ne convient pas. |
| Conversion des échéances FDC absolues entre SCLK et horloge bus | Même double faute | Le démarrage rejoint encore `$E01240` au cycle 55 194 832. |
| Champs ID `.st` datés depuis l'index, plutôt que depuis le callback retardé et une position arrondie à l'octet | Même double faute et même cycle d'entrée `$E01240` | Cette approximation FDC mérite son propre contrôle, mais ne résout pas ce cas. |

- **Phases du disque.** Les index initiaux diffèrent malgré les graines 4/4. Dans un binaire NeoST de diagnostic, les
  trois dates d'index d'Hatari (`37031232`, `45959357`, `47174628`) ramènent l'entrée AUTO à 55 796 436 cycles, contre
  55 796 504 chez Hatari : 68 cycles d'écart au lieu de 601 672. Les **1287 instructions et registres disponibles
  concordent**, la collision disparaît. Essai inverse, les deux index de NeoST (`36296002`, `45351085`) dans une copie
  instrumentée d'Hatari : AUTO à 52 cycles, VBL toujours plus précoce. Substitutions d'état rotationnel, pas des
  corrections.
- **Trames d'Hatari trop courtes.** Les traces vidéo révèlent une anomalie supplémentaire du témoin :
  des trames PAL de **160244 cycles au lieu de 160256**, sans écriture de mode.
  **[D] Hatari `video.c:4984-4993`, `cycles.c:315-320`, `cycInt.c:385-395`
  @ `f0736b24`** : l'échéancier utilise l'horloge immédiate incluant `currcycle`,
  mais `Video_InterruptHandler_VBL` recale `VBL_ClockCounter` sur l'horloge globale
  qui l'exclut. Exemple de la trame 40 : global=6331350, immédiat=6331362,
  dépassement=2, origine=6331280 ; la période perd exactement les 12 cycles
  internes. Dès les trames NTSC 1 et 2, le même mécanisme perd quatre cycles.
  Contre-épreuve dans une copie temporaire d'Hatari (`Cycles_GetClockCounterImmediate()` pour l'origine, cycles internes
  soustraits du compteur vidéo historique) : les origines deviennent celles de NeoST, 133604, 267208, 401832, puis
  période PAL constante de 160256 ; à la trame 345, origine=55209384 dans les deux modèles. Cette dérive d'Hatari n'est
  pas portée dans NeoST.
- **Résidu de 60 cycles.** Avec ce témoin corrigé et les index de NeoST, AUTO reste 60 cycles plus tard chez Hatari
  (55194892 contre 55194832) ; sa VBL interrompt après `$E0FB6A`, avant la sauvegarde du pointeur : pas de corruption.
  65 décalages du second index, de −2048 à +2048 cycles par pas de 64, donnent la même entrée AUTO et aucun halt : ce
  ne sont pas 65 phases CPU distinctes. Le décalage précède AUTO, dans la sortie de l'attente à 200 Hz :

| Point du TOS 2.06 UK | NeoST | Hatari expérimental | Écart Hatari − NeoST |
|---|---:|---:|---:|
| Timer C, entrée `$E03662` qui fait expirer l'attente | 55022618 | 55022696 | +78 |
| Attente expirée, `$E01730` | 55022760 | 55022824 | +64 |
| Premier passage du balayage mémoire `$E0140E`, A0=$100000 | 55023088 | 55023152 | +64 |
| Sortie du balayage `$E01444`, A0=$400 | 55148790 | 55148850 | +60 |
| Entrée AUTO `$E01240` | 55194832 | 55194892 | +60 |

**[C]** `$E0171E` compare D0=$3F3F au compteur `$4BA` ; `$E01722`
prend BCS vers `$E01730`, qui rend −1. Chez Hatari, `$4BA` vaut alors $3F40.
La sortie suit donc l'expiration de l'attente, pas une nouvelle fin de DMA.
Les deux modèles parcourent les 2046 mêmes valeurs d'A0 dans le balayage mémoire.
Les 832 dernières instructions exécutées avant AUTO ont les mêmes PC et un
décalage constant de 60 cycles. Cela ne signifie pas que tout l'état est identique.
La dernière VBL du balayage atteint `$E00C0C` au même cycle 55049292,
mais avec A0=$C9800 contre $C9A00 : égalité de date, état différent.

- **Timer C.** Il démarre au cycle **5250702** dans NeoST, **5250790** dans le témoin expérimental, soit 88 cycles
  d'écart avant sa première expiration : le résidu ne démontre pas un défaut du rechargement du timer. Pendant les
  sondages matériels du TOS (`$E00402`, `$E00418`, `$E004C0`, `$E00584`), chaque bus error coûte environ 60 cycles de
  plus dans NeoST : c'est son délai STE issu du modèle GSTMCU, à ne pas supprimer pour aligner le boot sur Hatari.
- **Entrée de la VBL.** La sonde `tools/run_vbl_entry_probe.py` relève le PC empilé par trois
  VBL sur STOP puis seize VBL dans une boucle LEA/MOVEA/NOP/CMPI/BLE, sans TOS.
  **[D] fx68k @ 0602ee46 + GSTMCU @ 4a6db7cc** : **16/19** PC concordent
  avec le cœur livré ; les occurrences zéro-indexées 5, 7 et 18 diffèrent.
  Préarmer la VBL hors STOP dans un binaire temporaire donne **19/19**, mais
  **la double faute TOS persiste et Vroom Elite reste bloqué** (70,98 % de pixels
  différents au titre, trames 3000 et 4000). Cette variante n'est pas retenue.
  La sonde retourne volontairement 1 tant que le désaccord subsiste ; elle n'est
  pas ajoutée à la suite verte et ne transforme pas cet échec en référence acceptée.

Capture reproductible des points du tableau (témoin Hatari habituel, sans alignements expérimentaux) :

```sh
python3 tools/trace_tos206_boot.py --phase preauto --out build/tos206-preauto-new
```

`checkpoints.json` conserve chaque occurrence des points ci-dessus avec cycles et
registres disponibles ; les fenêtres commencent à la trame 340 de chaque modèle,
pas au même PC. Une divergence de flux initiale y est donc attendue, et le code
retour 0 signifie uniquement que la capture a réussi.

Le bruit de Vroom est un autre cas : [Vroom sous TOS 2.06](#vroom-sous-tos-206--la-vbl-désélectionne-le-lecteur-pendant-le-chargement-2026-11-04). Avec la copie réparée, SPACE à partir
de 900, joystick à 1000 et 8000 trames : aucun bruit sur 12 graines STE 1 Mo et 12 graines Mega STE 4 Mo. Les rejeux
`vroom_tos206_ste` et `vroom_tos206_megaste` (image originale, graines indépendantes 1/1 : menu à 4000, entrée en
course à 6000 et 8000, respectivement 0,0 % et au plus 0,05 % d'écart avec Hatari) sont archivés avec l'image :
`--manifest tests/replays/archive/vroom_retired.json`. Ils ne valident ni une course complète ni toutes les phases de
démarrage.

### TOS 2.06 : correctif Timer B trouvé en route

**Traces remontées jusqu'au reset (2026-11-04).** Le pilote
`tools/trace_tos206_boot.py` conserve deux fenêtres appariées, `reset` et `auto`,
avec commandes, configuration Hatari effective et empreintes des sources.
Avant toute commande FDC, le TOS configure Timer B en compteur d'événements
(`TBCR=8`) et lit `$FFFA21` en `$E013EC/$E013F6`. Avant correction, le premier
écart de registres arrive à l'instruction 6669, puis le flux diverge à
l'instruction 15541 : NeoST reste dans le `dbra` en `$E013FA`, Hatari repart
en `$E013F0`, autour du cycle 171 100.

Le défaut est dans `Scheduler::runMfpTimersTo` : les accès MFP anticipaient
les quatre timers délai échus, mais excluaient le front DE de Timer B. Une
lecture au milieu d'une instruction pouvait donc rendre le compteur précédant
un front déjà passé. Le masque inclut maintenant `TIMER_B`, sans dispatcher
HBL, VBL ou le rendu. **[B] MC68901, janvier 1984, § 5.1.3 p. 5-3** : chaque
transition active de TBI décrémente le compteur. **[D] Hatari mfp.c:2536-2590
@ f0736b24** : en mode cycle-exact, ce front est traité avant la lecture de TBDR.
La capture exacte du registre au signal DS reste une question distincte.

Après correction, les **25 491 PC concordent** jusqu'au retour `$E000A8`.
Les registres ne sont pas tous identiques : premier écart de SR à l'instruction
6761 ; un écart de deux cycles existe déjà depuis le premier accès RAM en
`$E00BB2`. Ce résultat ne prétend donc pas à une égalité cycle par cycle.
Le test de lecture autour de DE, sans dispatch global, détecte douze échecs
avec l'ancien cœur et aucun avec le nouveau ; il vérifie aussi la recharge,
l'IRQ et l'absence de double comptage au dispatch suivant.

La capture `auto` refaite après ce correctif confirme les 1190 instructions concordantes, puis la VBL en `$E00C06`
contre `$E0FB7E` chez Hatari : le correctif Timer B ne change pas la collision de pile à la graine 4. Validation du
cœur livré : **suite `--tier full` verte, 17 rejeux de compatibilité verts**, dont Vroom Elite et Switchblade ; balayage
TOS 2.06 de 64 graines, seul halt à la graine 4, aucune erreur d'exécution hôte.

## Switchblade : une VBL du TOS acquitte le READ TRACK du chargeur (2026-11-04)

Image `Switchblade (1989)(Core Design)[cr Replicants][t +2].st`, ST 1 Mo, TOS 1.04 UK.
**Reproduction à graine 8 débloquée par la correction FDC/DMA (2026-11-04).**
Le cœur ajoutait les 32 cycles de vol de bus CPU au délai du prochain octet
FDC. Le flux disque continue désormais pendant le DMA, sans modification de
`flock`, de ROM ou de disquette. Le détail ci-dessous décrit la trace avant
correction ; il reste utile pour comprendre la vulnérabilité du chargeur.

- **[C] ROM TOS 1.04 UK** : la VBL appelle `$FC1360`. En `$FC136A`, elle teste le mot
  `flock` à `$43E` ; s'il est nul, une VBL sur huit lit le statut du lecteur pour sa
  protection en écriture. En `$FC13A0`, `move.w (-$79FC,A5),D0`, avec A5 nul, lit
  `$FFFF8604` et rend `$80` lors de l'échec observé.
- **[B] WD177X-00, p. 1-5** : lire le statut efface INTRQ. NeoST le fait, comme
  `fdc.c:4900-4909 @ f0736b24` d'Hatari ([D]). Conserver l'IRQ malgré cette lecture
  contredirait la fiche.
- Le chargeur attend en `$010096` (`btst #5,$FFFFFA01`) avec SR=`$2300`, donc la VBL
  peut l'interrompre. Il laisse `flock` nul. Graine NeoST 8 : fin du READ TRACK de
  la piste 79 pendant cette VBL, lecture TOS au cycle d'instruction 477324620,
  retour à une boucle dont l'interruption a déjà disparu.
- **Contre-épreuve à état initial identique** : sauvegarde après 2978 trames
  (horloge 477163436, PC=`$01009E`). Reprise sans modification jusqu'à 4000 :
  PC=`$010096`, écran noir. Même reprise en posant seulement `bus.ram[0x43e]=0xff`
  avant le prochain `runFrame()` : titre, PC=`$054F44`. Aucun octet de ROM, de
  disquette, de commande DMA ou de code du chargeur n'est changé. L'empreinte écran
  passe de `b22c5bc0d03d9783` à `fe1fc117383f3eb9`.

Une copie locale préexistante `[flock fix]` remplace les six octets à l'offset disque
`$306E` par `50 F8 04 3E 4E 71` (`st $43e.w; nop`). Elle passe aussi à la graine 8,
à 0,0 % d'Hatari aux trames 3500 et 4000. Cette variante remplace également une
écriture du mode DMA : la contre-épreuve à un seul octet ci-dessus isole mieux la cause.
Aucune image du jeu n'est modifiée par cette enquête ni distribuée dans le dépôt.

La campagne antérieure de `nuit/todo` (commit `73ccc78`, avant la correction
FDC/DMA) complète cette trace : le journal INTRQ relève désormais aussi le PC ;
à la graine 8, la lecture TOS efface l'interruption 55 instructions après sa
montée. Sur 96 graines par TOS, elle rapportait deux écrans noirs sous 1.04
et un sous 1.06 chez NeoST, un sous 1.02 chez Hatari. La copie avec `flock`
posée atteignait le titre sur 96/96 graines sous 1.04. Ces nombres décrivent
les anciens exécutables et ces images, pas une fréquence sur machine réelle
ni le cœur courant ; le correctif de cadence a depuis débloqué la graine 8.

Recette de non-régression de l’ancien échec (SPACE tenu huit trames à chaque date) :

```sh
./build/neost-headless roms/tos104uk.img --machine st --mem 1m \
  --disk 'disks/st/Switchblade (1989)(Core Design)[cr Replicants][t +2].st' \
  --disk-ro --fdc-seed 8 --frames 4000 --key-hold 8 \
  --scancode-at 900 39 --scancode-at 1200 39 --scancode-at 1600 39 \
  --scancode-at 2000 39 --scancode-at 2500 39 --scancode-at 3200 39 \
  --probe flock=43e:2 --probe-every 100 --screenshot /tmp/switchblade.ppm
```

Pour dater la lecture, ajouter `NEOST_TRACE_CYC=1` devant la commande et
`--trace-from 2977 --trace /tmp/switchblade.trace --regs --irq`, en limitant à
`--frames 2982`. Pour la contre-épreuve, arrêter à `--frames 2978` avec
`--save-state /tmp/switchblade.state`, charger cet état dans `Machine`, puis
exécuter 1022 `runFrame()`, avec ou sans la seule écriture RAM indiquée.

Hatari épinglé, graines 1 à 64 avec la même recette : 64 titres, aucun écran noir
à la trame 4000. Cela ne réfute pas la collision : ses phases de rotation et de VBL
diffèrent de celles de NeoST. La contre-épreuve ne dépend pas d'Hatari.

`switchblade_title_st` garde le parcours jusqu'au titre aux graines NeoST 8 / Hatari 1.
Reprise FDC du 2026-11-04 : les 16 autres rejeux passent sans patch TOS ; le halt TOS 2.06 à graine 4 restait ouvert à cette date,
reproduit sur `diskA.st` (jugé le 2026-11-10, course de la ROM : [étude](#tos-206--la-vbl-écrase-le-contexte-sur-la-pile-temporaire-2026-11-04)).
Les validations du correctif repartent du reset, avec les médias originaux.
Graines NeoST 1 à 64 : 64 titres à la trame 4000, aucun halt et zéro pixel
d’écart avec le titre Hatari normalisé à 416×276. Le rejeu à graine 8 passe
également aux trames 3500 et 4000. Cette validation ne couvre pas une partie.
Les graines sont indépendantes : même numéro ne veut pas dire même angle ou même
chronologie. `compare_titles.py --fdc-seed 8 --hatari-seed 1` contrôle désormais le correctif.
**[F]** Sans relevé de ce disque sur un vrai ST, ni la probabilité de collision ni
l'exactitude des dates de fin READ TRACK ne sont établies.

Empreintes SHA-256 de la recette :

- disque : `1492a39ac6a8cf9b27461e818ffaffebb109bb064187a8050d715078d87a7a72` ;
- ROM : `c005b0ae8ccd5bf2569add2a0d0a42583b2fb70eec3e1202d82311e96664a88e`.

## Cubase Lite (MROS 2.15)

Configuration native (TOS 1.04 FR) et étalon MIDI :
[4 bis. Séquenceurs MIDI — Cubase Lite joue un SMF](TEST_SOFTWARE.md#séquenceurs-midi--cubase-lite-joue-un-smf-2026-08-23).

### Sous EmuTOS : MROS adapté par le lanceur web

Le lanceur `?demo=cubase` démarre un Mega STE 16 MHz, 4 Mo, monochrome, avec EmuTOS 256 Ko US.
Le MROS 2.15 de la disquette freeware cherche du code privé du TOS dans le
gestionnaire ACIA et dans les vecteurs du timer et de la souris. Avec la ROM
EmuTOS 192 FR, le programme d'origine affiche « Panic: Bus Error ».

Le lanceur adapte en mémoire une copie de la disquette reconnue par son CRC.
Il nomme le fichier de démarrage `EMUDESK.INF`, laisse les vecteurs graphiques
et du timer à EmuTOS et appelle `Kbdvbase()->ikbdsys` pour le clavier et la
souris. MROS garde le traitement de l'ACIA MIDI. Le code est dans
`web/shell.html`. La disquette source garde son MROS 2.15 d'origine.
Le banc web vérifie le titre de la fenêtre Arrange. En headless, la lecture de
`ALBERTAM.ALL` avec le MROS adapté sous EmuTOS a passé la comparaison des
200 premières notes avec le fichier MIDI de référence.

### Gel au chargement : câble MIDI de bouclage débranché par défaut (2026-08-21)

Cubase Lite (CB_LITE.PRG 1996, MROS) démarre et fonctionne sous TOS 1.04 (sous EmuTOS, le MROS
d'origine panique : [Sous EmuTOS : MROS adapté par le lanceur web](#sous-emutos--mros-adapté-par-le-lanceur-web)).
Mais charger `JAMMER.ALL` **figeait** l'écran.

Recette : save-state au gel (F5), rechargé en headless (`--load-state … --trace --irq`). Le CPU
n'était pas bloqué : **vecteur `$46` (ACIA) toutes les ~300 instructions**, et dans le handler
MROS **73 passages RX (statut `$83`) pour 73 TX** — chaque octet MIDI émis revenait aussitôt en
MIDI IN. Cause : NeoST émulait **en permanence** un câble de bouclage MIDI OUT→IN (pour le test
« M MIDI » du diagnostic Atari) ; avec le **MIDI Thru** de Cubase, tout octet reçu est ré-émis →
larsen infini, l'interface n'a plus de temps CPU. Sur un vrai ST rien n'est branché par défaut.

Correctif : fiche de bouclage **débranchée par défaut**, optionnelle (`MidiAcia::setLoopback`,
`--loopback` en headless — qui branche aussi celle du RS-232 —, menu *Machine → MIDI loopback
cable* et `midi_loopback=` dans le GUI). Vérifié : le même save-state rechargé câble débranché
→ 28 IRQ ACIA en 300 trames (la file TX se vide), 0 réception, MROS et le TOS retombent dans
leurs boucles d'attente. Leçon : un « gel » avec IRQ qui pleuvent = chercher la **source**
externe (ici un câble virtuel), pas le CPU.

## Avant de tracer : rejouer en 1 Mo, puis vérifier la ROM (50/60 Hz)

Beaucoup de titres 1989+ et la plupart des cracks/dépaqueteurs exigent **1 Mo** ; en
512 Ko ils ne râlent pas, ils partent en vrille — compteur de recopie négatif, écran noir
figé, ou l'AUTO simplement skippé par le TOS. Symptôme typique : « ça plante juste après
le cracktro ». Cas déjà tranchés ainsi : **Blood Money**, **Beyond the Ice Palace**
(BSS 384 Ko), **Stardust** (STE-only).

Réflexe : rejouer en `--mem 1m` **avant** de tracer, puis confirmer à l'oracle Hatari
(mêmes ROM/disque/touches). Dans ces trois cas Hatari plantait **à l'identique** : la
configuration était en cause, pas l'émulation. Second réflexe : la ROM fixe 50/60 Hz
(suffixe `us` = NTSC, cf. [`../CLAUDE.md`](../CLAUDE.md)). Les profils conseillés image par image :
[Conseils de compatibilité affichés dans Floppies](#conseils-de-compatibilité-affichés-dans-floppies).

## Parcours à la souris : Bubble Ghost, Lemmings, Chessmaster

Parcours de `tests/replays/replays.json`. Leurs verdicts sont `hatari`, assortis de garde-fous `snapshot`
(empreintes RGB des scènes inspectées, qui empêchent un retour au titre de passer pour une partie), sans
mesure matérielle. Recette :

```sh
/usr/bin/python3 tools/run_game_replay.py --only lemmings_first_level,lemmings_level1_complete
```

### Bubble Ghost : première salle

`bubble_ghost_st` (2026-11-10) reste dans sa première salle : clic à 3500, déplacement droite/bas et clic
à 4500. Sous ST, TOS 1.04 UK, 1 Mo, les captures à 4000, 5000 et 6000 concordent exactement avec Hatari.
Le fantôme se déplace ; la salle n'est pas terminée.

### Lemmings : entrée dans le niveau 1 (lemmings_first_level)

`lemmings_first_level` (2026-11-10), ST/TOS 1.02 UK/1 Mo, conserve les espaces du chargement,
puis clique sur « 1 player » à 4000 et entre dans le niveau à 6000. Les captures
à 8000 et 10000 montrent les marcheurs dans le premier niveau : décalage 0, fenêtre ±30, seuil 0,5 %,
0,0 % contre Hatari (7999 et 9999). Aucun niveau terminé ni compétence attribuée n'est revendiqué par ce
parcours. Le rejeu du menu reste distinct.

Mise en garde : jusqu'au 2026-11-12, ce parcours gardait le décalage 545 du menu, faux une fois le niveau
lancé par le clic de 6000. La meilleure image Hatari tombait alors à 0,4 % (8000) et 0,47 % (10000),
marcheurs ailleurs, sous le seuil par la seule petite taille des sprites.

### Lemmings : niveau 1 terminé (lemmings_level1_complete)

`lemmings_level1_complete` (2026-11-12) reprend la même entrée, puis choisit le Digger dans le panneau (souris à 6150 : un pas à
gauche, 21 vers le bas, clic tenu 4 trames), remonte de 15 pas sur la corniche et clique toutes
les 6 trames jusqu'à 7153. Un seul creuseur est attribué, vers 6750 ; les dix lemmings
tombent dans le puits et rejoignent la sortie : « You rescued 100% », code du niveau 2
`IJJLDNCCCN` ; un clic à 9100 ouvre la présentation du niveau 2 (« Only floaters can survive
this »). Contre Hatari, 0,0 % aux cinq étapes 6800, 7200, 7800 (dans le niveau, décalage 0 ou
−1), 8700 et 9700 (écrans fixes, trouvés 38 à 40 VBL plus tôt chez Hatari) ; empreintes RGB
posées sur les cinq scènes inspectées. Échelon `hatari`, sans mesure matérielle.

### Lemmings : niveaux 1 (Digger) et 2 (Floater) terminés

`[cr BBC][a]` : niveaux 1 (Digger) et 2 (Floater) terminés, bilans gardés (`lemmings_level1_complete`,
`lemmings_level2_floater`, 0,0 % contre Hatari). Reste : niveaux suivants, si un rejeu raisonnable suffit (TODO, item
« Logithèque jouée »).

### Lemmings : recette du curseur et du clic

Utile à d'autres parcours : 8 px par pas, 1 pour 1 ; le curseur part du haut de l'écran, au milieu ;
l'amener à un bord fait **défiler le niveau** (ne pas « caler » le curseur dans un coin). Un clic ne prend
un lemming que si le point chaud tombe sur son corps : un ou deux pas plus haut (16 ou 17 pas de remontée)
ne prennent rien. Cliquer toutes les 6 trames : même à la bonne hauteur, un clic toutes les 20 trames n'a
rien pris pendant 300 trames. Une variante un pas plus bas, clics toutes les 6 trames, attribue quatre
creuseurs et **diverge** d'Hatari (OUT 6 / IN 40 % contre OUT 8 / IN 20 % à 7300, à une trame de phase
près entre les émulateurs), avant que les deux sauvent tout le monde. Le parcours retenu est celui qui
n'attribue qu'une fois.

### Chessmaster : glisser-déposer (jetons l/r/u/d)

`chessmaster_st` arrive à l'échiquier ; les clics isolés ou prolongés sur e2 puis e4 ne déplacent
aucune pièce : le jeu attend un glisser-déposer. Depuis le 2026-11-10, les jetons `l/r/u/d`
(bouton gauche tenu) le permettent : e2-e4 à 4000, réponse e7-e6, accord Hatari à 5000 et 7000.

## Logithèque jouée : essais du 2026-11-10

Verdicts par titre des essais du 2026-11-10 (suite : TODO, item « Logithèque jouée ») :

- Rick Dangerous et Pang : joués (lancés du bureau).
- Bombjack et Xenon 2 : atteignent le jeu mais divergent au joystick générique (chargement décalé de quelques trames).
- New Zealand Story : affiche des barres noires, identiques chez Hatari.
- Giana Sisters : passe par un menu D-Bug qu'ESPACE quitte.
- Onslaught : attend ses touches.
- Rainbow Islands (Ocean, deux STX) : exige **4 Mo** ; en 4 Mo, disque B à 7000, l'entrée en jeu concorde (0,02 % à
  13000), puis la partie dérive ; en 1 Mo, NeoST et Hatari se séparent dès le chargement.
- CarVup : passe trainer (N), niveau (F1) et instructions à l'identique, puis diverge, même avec `--hatari-delay`.
- Super Hang-On, Nitro, Dynamite Dux et Cybernoid II : en jeu, parties divergentes.

## Magic Pockets STX sur STE : retour à gauche sensible à l’alignement (2026-11-10)

STE, TOS 1.62 UK, 1 Mo, disque `Magic Pockets.STX` SHA-256
`87c8807f1499c164d1e72be32a59a3fa200edfafd2ae0bf1e178a0014108fd77`,
Hatari épinglé, graine 1. Aucun changement du cœur ni du média.

`magic_pockets_ste` garde les étapes inspectées à 8550 (droite), 8650
(tir) et 8800 (saut) : 0 pixel d’écart, aux VBL Hatari 8553, 8652 et 8802.
Les commandes de jeu commencent à 8500, après le chargement ; les impulsions
précédentes servent à démarrer. Les empreintes RGB empêchent un écran de titre
de valider ce parcours. Cela reste une comparaison Hatari, pas une preuve matérielle.

À 9000, après le retour à gauche, la meilleure capture dans ±60 trames est à
8952 : 29,63 % d’écart. Le diagnostic `magic_pockets_ste_return_diagnostic`
conserve cet échec et reste exclu de la suite normale. Ne pas élargir son seuil.
Une pause de deux trames **côté Hatari seulement**, insérée juste avant les
commandes de jeu à 8500, ramène les quatre étapes 8550/8650/8800/9000 à 0 %,
la dernière à 8979. C’est un contrôle de sensibilité des entrées, pas la preuve
que cette pause représente la datation matérielle correcte. Le désaccord de
scénario est plausible ; aucun défaut matériel n’est établi par cette expérience.
La passe sans entrée à 4000/6000/8000 concorde aussi, sur les écrans vus seulement.
Reste ouvert : TODO, « Magic Pockets STE : retour à gauche à 9000, écart de 29,63 % avec Hatari ».

Reproduction des deux parcours enregistrés :

```sh
python3 tools/run_game_replay.py --only magic_pockets_ste
python3 tools/run_game_replay.py --only magic_pockets_ste_return_diagnostic
```

Le second signale l'écart et sort avec le code 1.

Pour reproduire le contrôle de sensibilité, enregistrer le script suivant dans
un fichier temporaire et l’exécuter depuis la racine (Pillow requis). Il reprend
le script du diagnostic, compile les mêmes masques, puis ajoute uniquement deux
masques neutres dans le flux Hatari à l’index 3500 (5000 + 3500 = VBL 8500).
Les captures et seuils restent ceux de la comparaison normale.

```python
import copy, json, sys, tempfile
from pathlib import Path
sys.path.insert(0, str(Path('tools').resolve()))
import compare_titles as c
r = next(r for r in json.loads(Path('tests/replays/replays.json').read_text())['replays']
         if r['id'] == 'magic_pockets_ste_return_diagnostic')
original = c.hatari_shots

def delayed(disk, args, work):
    args = copy.copy(args)
    start, source, compiled = args.joy
    data = compiled.read_bytes()
    shifted = work / 'shifted.bin'
    shifted.write_bytes(data[:3500] + bytes(2) + data[3500:])
    args.joy = (start, source, shifted)
    return original(disk, args, work)

c.hatari_shots = delayed
with tempfile.TemporaryDirectory() as tmp:
    joy = Path(tmp) / 'input.joy'
    joy.write_text(r['joy'])
    sys.argv = ['compare_titles', 'tests/out/magic_alignment', r['disk'],
                '--machine', r['machine'], '--rom', r['rom'], '--mem', '1',
                '--frames', '8550,8650,8800,9000', '--window', '60', '--step', '1',
                '--hatari-seed', '1', '--joy', f'5000:{joy}', '--jobs', '1']
    raise SystemExit(c.main())
```

## Fuzion CD Menus 77, 78, 84 : la priorité fixe du MFP suffit (2026-11-10)

Hatari élit, parmi les requêtes MFP d'une même instruction, la plus ancienne
([D] `mfp.c:998 @ f0736b24`, release-notes : « Fuzion CD 77/78/84 Menu (MFP, random crash
with digidrums in STF mode) »). La fiche MC68901 (§ 3.1) ne connaît que la priorité fixe.
NeoST avait porté la règle d'Hatari ; `TODO.md` interdisait de la retirer sans ces disques.

Recette : `disks/st/fuzcd0{77,78,84}.msa` (privés, non versionnés), ST, TOS 1.02 UK, 1 Mo.
- Les deux règles s'écartent souvent : 741 à 1 712 élections en 3 000 trames, toujours
  Timer B (canal 8) contre Timer C (canal 5) pendants ensemble.
- Priorité fixe seule : 3 menus × 4 graines × 15 000 trames, aucun halt, menu vivant.
- L'état machine diverge entre les deux règles vers la trame 900 ; à l'image, 0 pixel
  sur 57 captures sur 60, et environ 130 pixels sur les trois autres (hauteur des
  VU-mètres et étoiles : même animation, phase différente).
- Contre Hatari (`compare_titles.py`, fenêtre ±40) : 9 à 12 % d'écart, même menu, phases
  d'animation différentes (cycle du logo, scroller), plus longues que la fenêtre.

Décision : canal élu par priorité fixe ([B]), front IRQ daté de la plus ancienne requête
éligible (`Mfp::earliestEligible`), qui est ce qui fait monter la ligne. Le plantage de
2013 relevait du modèle d'Hatari de l'époque, pas d'un besoin de ces menus sous NeoST.

## Lethal Xcess STE : la bordure haute calibrée sur la gigue du MFP (2026-11-10)

Recette : `Lethal_Xcess_Disk_1.STX` en A, `Disk_2` en B, STE, TOS 1.62 UK, 1 Mo ; SPACE aux trames
900, 1500, 2500, puis un script joystick à partir de 3000. NeoST ouvrait la bordure haute de 3796 à
3820, puis la refermait pour toujours ; Hatari la garde ouverte. Le défaut existait déjà au commit `355b6c0`
(binaire identique).

Chaîne du jeu : le Timer B déclenche la bordure basse (ligne 262) et réarme le Timer A (/200).
Au tour suivant, son gestionnaire lit TADR en boucle jusqu'à la recharge moins 2, cale la bascule
par des `lsr.l` dont les décalages (`$14CE8`) sont **calibrés au démarrage**, puis écrit `$FF820A`
vers la ligne 33, cycle 404 (NeoST) ou 420 (Hatari). La calibration converge au bord de la fenêtre
quand le délai du timer est parfaitement stable : la bascule retombe dans la ligne 33 et la chaîne
déraille. Hatari le sait et ajoute un aléa réservé à ce jeu ([D] `mfp.c:1386-1392 @ f0736b24`).

Correctif, physique et non spécifique : un timer ne démarre qu'au front suivant de l'horloge des
timers (`docs/HATARI_DIVERGENCES.md` § 1, MFP). [B] MC68901 (Motorola, janv. 1984, SHA-256 5441a092…) § 5 et § 5.1.1
p. 5-1 : le prescaler compte les cycles de l'horloge des timers, indépendante de l'horloge système ; le départ au front
suivant s'en déduit. Lethal Xcess concorde alors avec Hatari de 4000 à 8000
(0,0 %, 0,01 % à 5000) ; la fermeture vers 5480 est une transition du jeu, chez les deux.
Outils : `NEOST_SYNC_TRACE=1` côté NeoST, `compare_titles.py --hatari-trace video_sync` côté Hatari.
`--jobs` ne parallélise que les disques.

## Systematic Error : le masque Microwire écrit en plein décalage (2026-11-11)

Recette : `disks/st/systematic_error.msa` (Imagina, 1993, image fournie par l'auteur, sha256
`7af68f56…`, non versionnée), STE, `tos162fr.img`, 1 Mo :
`NEOST_MW_TRACE=1 neost-headless roms/tos162fr.img --machine ste --mem 1m --disk
disks/st/systematic_error.msa --disk-ro --frames 1000`. Sous EmuTOS 256 la démo reste sur un
écran noir, chez NeoST comme chez Hatari : elle demande un TOS Atari.

Vers la trame 722, la routine `$F19E` coupe le son DMA puis envoie trois commandes LMC1992 :

```
F1AC  move.w #$7ff,$ff8924     ; masque
F1B2  cmpi.w #$7ff,$ff8924     ; attend que le masque relise $7FF
F1B8  bne    F1B2
F1BA  move.w (a0)+,$ff8922     ; donnée : $0001, $048C, $0449
F1BE  dbra   d0,F1AC
```

Le masque de la commande suivante tombe 28 cycles après la donnée, au troisième des seize
décalages. Les règles en présence :

- [D] Hatari `dmaSnd.c:1195-1206, 1238-1244 @ f0736b24` ignore l'écriture ; NeoST fait de même.
  Le masque tourne jusqu'au bout et relit `$7FF` après 124 cycles ; `$048C` (aigus 12) puis
  `$0449` (basses 9) s'appliquent. Trace Hatari `--trace dmasound` : « new trebble=0xc »,
  « new bass=0x9 ».
- [D] MiSTery `gstshifter.v:332-367 @ gstmcu 4a6db7cc` arrête le transfert (commits gstmcu
  `d90a1dca`, qui relançait, puis `05cf1df0`, qui arrête, le 2020-01-21 : « Systematic Error
  does it ») : le masque relit `$7FF` aussitôt, `$048C` est perdu, seules les basses passent.

La démo tourne sur un vrai STE ([A], logiciel réel validé sur matériel). Elle prouve donc que
le masque finit par relire la valeur écrite. Une puce qui prendrait l'écriture sans arrêter ni
relancer le transfert le laisserait tourné de 13 crans, et la boucle ne sortirait plus. Les deux
règles restantes la font tourner ; elle ne les départage pas, et elle n'écrit jamais la donnée
pendant un décalage. **Contre-épreuve** : la règle de MiSTery greffée dans `DmaSound::write8`
laisse sortir la boucle de `tests/dmasound_microwire_timing_logic.cpp` et ne change que les aigus
(6 au lieu de 12).

NeoST garde la règle d'Hatari. **Tranché le 2026-11-27** par le STE Developer Information Addendum
d'Atari (25 mai 1989, § « MICROWIRE Interface », `setup_silicon_refs.sh`) : « Subsequent writes to
the data and mask registers are blocked until sending is complete. » L'écriture est ignorée, pour
la donnée comme pour le masque ; `$048C` s'applique, les aigus montent de 12 dB. L'arrêt de MiSTery
contredit la note.


## shforstv (2026-11-15)

Trois défauts de la démo de Paulo Simoes, corrigés le 15 novembre 2026 : le défilement en STF, le flash
après Espace en STF et la désynchronisation en STE. Reste ouvert : TODO, « shforstv — géométrie matérielle
à confirmer ».

### shforstv STF : ligne suivante invalidée après Timer B

Le 15 novembre 2026, la forêt au repos est correcte mais le défilement activé par
Espace brouille les plans. ST, 1 Mo, TOS 1.04 UK PAL, conteneur AUTO du catalogue ;
Espace à 2020, capture à 2400. Les flèches et la souris seules ne lancent pas cette
séquence.

Le compteur live mémorisait une ligne BLANK + RIGHT_OFF avec un départ DE à −1 :
`glueLineBytes` rendait alors le défaut 160 octets au lieu de 204. Toutes les lignes
suivantes partaient 44 octets trop tôt. Une requête Timer B avait déjà initialisé
N+1 ; le hi/lo de fin N annulait ensuite son retrait gauche et remettait son
départ à −1. Le rejeu chronologique de fin de trame initialisait correctement N+1,
mais les captures de RAM avaient déjà enregistré les mauvaises adresses.

Correction : lorsqu’une écriture de N invalide le départ d’une ligne N+1 déjà
préparée, réappliquer son initialisation avant de consommer ses écritures. Aucun
changement des fenêtres matérielles de bordure ni du cœur CPU. Le banc GLUE
reproduit l’ordre Timer B → hi/lo → BLANK + RIGHT_OFF et exige 204 octets en live
comme au rejeu. Le premier essai, qui interdisait toute anticipation, a été écarté
car il régressait `freq_switch` et `loste_newyear_ste`.

Preuve : défaut interne déterministe et comparaison live/rejeu ; les captures
de défilement retrouvent une forêt lisible. Le décalage horizontal statique de 4 pixels
face à Hatari a été résolu le 2026-11-18 : retrait gauche standard décalé de 4 px (rangée
« Plein écran : toute l'image 4 px à gauche » du tableau de tête).

### shforstv STF : flash après Espace, base relue pendant VSYNC

La pause est celle de la démo. Recette : ST, 1 Mo, TOS 1.04 UK,
`shforstv - Paulo Simoes (ST 1MB).st`, Espace aux trames 2020, 2600 et 3000,
maintenu huit trames. La trame 3002 mélangeait l’ancienne base $00CF00
et le nouveau programme de lignes ; 3001 et 3003 étaient lisibles.
La démo écrit $00D000 à 310:82, après le début du restart à 310:56.

La VSYNC maintient le rechargement ; elle ne fige pas seulement la base sur
son premier front. Le compteur suit désormais les écritures $FF8201/03/0D
pendant cette fenêtre, puis retient la dernière base au début de trame.
Six assertions MMIO gardent aussi le cas négatif : une écriture après VSYNC
ne change pas le compteur courant.

Preuves : [B] le manuel de service Atari ST décrit le rechargement par VSYNC
([§ Video Subsystem](https://www.atarimania.com/documents/atari_520st_service_manual.pdf)).
[D] GSTMCU `4a6db7cc`, `mcucontrol.v:61-75` et `gstmcu.v:1071-1081` : `frame`
est l’inverse de VSYNC échantillonnée, `vid_xl* = wloc* & frame` maintient la
charge. La sonde `python3 tools/probe_video_load.py --out build/demo-fixes/reload-proof --reload`
mesure $1F8000 avant, $1F3400 après une écriture pendant VSYNC, puis encore
$1F3400 après une écriture $1F5600 hors VSYNC : PASS. Ce modèle est celui du
GSTMCU STE ; la phase exacte sur un vrai STF reste sans mesure.
Hatari `f0736b24` relit également la base dans `Video_ClearOnVBL`.

### shforstv STE : réveil STOP après une HBL préarmée (2026-11-15)

Recette : STE, 2 Mo, TOS 1.62 UK, disquette shforstv du catalogue. Espace
à 2020, pause à 2600, reprise à 3000, maintien huit trames, contrôle jusqu’à 4000.
La détection STE est correcte. À la trame 1516, le synchroniseur revenait du
second STOP douze cycles trop tard : l’écriture haute résolution tombait à
34:4 au lieu de 33:504. La bordure gauche n’était plus retirée, le compteur
vidéo lu par le programme différait ; les impulsions suivantes tombaient à
52/64 et raccourcissaient une ligne à 224 cycles. La forêt devenait noire.

Le retrait gauche STE ratait donc une écriture après un réveil STOP retardé de 12 cycles par le chemin HBL préarmé.

Cause interne : la broche HBL peut monter dans le dernier SYNC(2) d’un STOP.
`raiseHbl` reconnaissait alors `hblPinFired` et sautait le commit du niveau
échantillonné, pourtant effectué par son autre chemin lorsque le CPU est arrêté.
Une scrutation supplémentaire pouvait rater le créneau E-clock et coûter
12 cycles. Le commit STOP est maintenant commun aux deux chemins ; la broche
n’est pas réarmée et le comportement pendant une instruction reste inchangé.

Preuve indépendante du titre : `tests/cpu_stop_irq_logic.cpp` exécute deux STOP
puis 512 lectures du compteur. Un callback sans effet est inséré à chacune des
huit phases précédant HBL. Avant : phases 509/510, 84 octets changés chacune.
Après : dix assertions réussies, aucune lecture changée. C’est un invariant
interne, pas une mesure matérielle. [D] Le banc CPU + GSTMCU (fx68k `0602ee46`,
GSTMCU `4a6db7cc`) conserve tous ses verdicts à 50/60 Hz, dont les 256 lectures
HBL/STOP identiques au modèle. Le prototype est également vérifié depuis un
boot neuf jusqu’à 4000, défilement et pause/reprise compris. L’étalon STE ajouté,
`shforstv_ste`, conserve la forêt à 2400 ; c’est un snapshot, pas une certification
matérielle au pixel.

## Ika : affichage du bus CPU

Le 15 novembre 2026, l’introduction d’Ika I Compofylla fonctionne mais la partie
busdisplay montre des rayures. ST, 1 Mo, TOS 1.04 UK, PAL, disquette AUTO du catalogue.
L’auteur décrit son mécanisme dans [Anatomy of a Compofylla](https://beyondbrown.mooo.com/post/anatomy/)
(11 juillet 2024, sections « Stale is the new fresh » et « Like clockwork ») :
l’adresse vidéo vise une banque absente ; le Shifter ingère les mots du bus CPU,
un mot tous les quatre cycles. Les couleurs masquent les plans des opcodes.

NeoST capturait toute la ligne après son exécution et répétait donc le dernier
mot CPU. L’historique circulaire conserve maintenant 1024 transitions datées ;
la vidéo recherche la dernière transition antérieure ou égale à chaque LOAD.
La RAM présente conserve son chemin MMU. Ce changement ne détecte aucun titre.
L’historique est sérialisé (v68), afin de conserver la reprise déterministe.

Le prototype a comparé les phases 0, ±4 et ±8 cycles : 0 reproduit les rayures,
±4 mêlent graphismes et opcodes. Le banc GSTMCU épinglé (`4a6db7ccf0e2bfbeaa90353717262185cf1d908d`,
MiSTery `a00deb5b4e964124987d80ae854163b3edbd7555`) fournit un appui indépendant :
DE monte à 108 cycles après HSYNC, LOAD monte à 114, 118, 122, 126, puis recharge
Shifter à 127. Mesure du **RTL**, grade D, en modes ST et STE ; elle ne vaut pas
mesure du silicium ST. La phase retenue DE+6 produit les motifs et le scroll,
encore lisibles aux trames 4000, 5000, 6000 et 7000. Les barres verticales entre
motif et scroll sont expliquées par l’auteur : opcode du retrait de bordure droite.

Le relevé est reproductible avec `python3 tools/probe_video_load.py --st`
(Verilator et `extern/mistery/gstmcu` requis ; `--rtl` accepte un autre chemin).
Sans `--st`, le banc utilise le mode STE.
Le modèle reste limité aux mots CPU. Reste ouvert (autres maîtres du bus, phase des LOAD sur un
véritable ST) : TODO, « Démos du 15 novembre : rendu et couverture à compléter ».
L’étalon est un snapshot de non-régression,
explicitement remplacé parce que son ancienne référence conservait les rayures.

## Infinite Live : un registre écrasé par l'interruption de la démo (2026-12-27)

Symptômes signalés le 15 novembre : un nuage de points dans la quatrième colonne de la scène des O, et un scroll
final qui clignote. NeoST et Hatari les montrent à l'identique.

**Preuve sur le scroll final** (2026-11-15, STE, 2 Mo, TOS 1.62 UK, disquette AUTO) : seize trames consécutives,
11996 à 12011, sont identiques à Hatari avec un décalage **fixe** de −2 VBL, sans choix de meilleure trame ni
compensation variable ; les baisses périodiques de pixels clairs sont communes aux deux émulateurs. Recette :
`tools/compare_titles.py` avec un chemin de sortie absolu,
`--frames 11996,11997,11998,11999,12000,12001,12002,12003,12004,12005,12006,12007,12008,12009,12010,12011`
et `--offset -2 --window 0 --step 1`.

**Le nuage est du code 68000.** Le vidage de la RAM à la trame 8400 montre `$A5AA $3618 $4E75 $4E71` dans le deuxième
plan de l'écran, copie de la mémoire autour de `$B226` : le programme de la démo lui-même.

**La démo écrase A0.** Son interruption de Timer B, à `$B7A0`, commence ainsi (`--trace`, `--regs`) :

```
$B7A0  lea    $B7DE(PC),A0    ; A0 perdu
$B7A4  move.l A0,$120.w
   …
$B7BA  move.l A0,-(A7)        ; sauve $B7DE, pas l'A0 du programme interrompu
```

Elle rend donc A0 = `$B7DE`. Si elle tombe pendant la copie logicielle du TOS (`$E1249E`, `move.w (A0),(A1)`, appelée
par la Line-A `$A007`), la boucle finit en lisant le code de la démo, une ligne d'écran plus bas à chaque tour, jusqu'à
`$B226`. Un vrai STE fait la même chose : la faute est dans le programme et la boucle dans la ROM ([C] TOS 1.62 UK).

**Pourquoi un STE montre la scène propre depuis le bureau.** Avec le blitter, le processeur ne tient pas l'adresse source
([B] Atari, « Bit-Block Transfer Processor (BLiTTER) », 25 janvier 1990, SHA-256 5ad42f0b…, § 4.2 « Bit-Block Addresses », registre « SOURCE ADDRESS » :
l'adresse courante est dans le registre de la puce).
Or TOS 1.62 ne l'active qu'au bureau, et notre disquette lance la démo depuis le dossier AUTO, donc avant
([F] déduit du contrôle ci-dessous ; tranché par l'adresse, dans TOS 1.62 UK, du code du bureau qui active le blitter).

**Contrôle.** Un programme de 16 octets (`3F3C 0001 3F3C 0040 4E4E 588F 4267 4E41`) placé, dans une copie de travail, avant `DEMO.PRG` appelle `Blitmode(1)` (XBIOS 64) puis rend la main ;
la démo n'est pas modifiée. La scène des O est propre, l'animation plus rapide, et la démo revient au bureau vers la trame
11200 sans double faute. Le scroll final ne clignote plus : le nombre de pixels de texte croît régulièrement sur seize
trames, alors que sans blitter il perd de 43 à 64 % de sa valeur une trame sur cinq ou six.

NeoST n'est pas en cause et n'a pas changé. L'étalon `infinite_live_blitter` garde la disquette d'origine.

## Punish Your Machine

### Punish Your Machine : le logo devant le texte est voulu (2026-12-27)

Question du 15 novembre : l'ordre des plans après deux appuis sur Espace. À la trame 9000 (ST, TOS 1.04 UK), le texte
défile derrière le logo. La boucle de lignes de la démo le programme ainsi, A0 valant `$FF8242` :

```
$1B84  move.l  (A4)+,D0
$1B86  move.l  D0,D1          ; puis D2 et D3
$1B8E  movem.l D0-D3,14(A0)   ; $FF8250 à $FF825E : couleurs 8 à 15
```

Les deux mots de chaque long relevé sont égaux (`$0FF80FF8`, `$0FF00FF0`…) : les couleurs 8 à 15 sont identiques sur chaque
ligne. Un pixel dont le plan 3 est à 1 prend donc la couleur du logo, quels que soient les trois autres plans, dont celui
du texte. L'ordre affiché vient du programme, pas du Shifter de NeoST.

### Punish Your Machine : ST Connexion sauve le MFP par impulsions de Timer A (2026-12-05)

Symptôme : l'écran F8 du menu HELP (« Let's do the twist again », ST Connexion, disque B)
restait noir pour toujours, chez NeoST seulement ; Hatari @ `36a8acf0` l'affiche.

Cause, relevée par trace (`--break 4F50`, `--trace`) : avant de lancer l'écran, ST Cnx sauve
l'état de la machine (`$4E48` : vidéo, PSG, registres du MFP). Pour lire la valeur de
**recharge** d'un timer, qu'aucun registre ne rend, la routine `$4F50` pulse le timer :

```
$4F50  move.b D3,(A2)     ; TACR = 1 (délai /4)
$4F52  move.b D4,(A2)     ; TACR = 0, 12 cycles CPU plus tard (3,68 horloges des timers)
$4F54  cmpi.b #1,(A3)     ; TADR = 01 ?
$4F58  bne    $4F50
       … puis une impulsion de plus à 01 ($4F5A) : le compteur recharge, TADR rend la recharge
```

NeoST faisait partir le prescaler au front suivant de l'horloge des timers et ne décomptait
qu'au div+1-ième front ; l'arrêt annulait tout : une impulsion de 3,68 horloges ne décomptait
jamais, la boucle tournait sans fin. Trace Hatari filtrée (`mfp_start,mfp_read`, en flux) : chez
lui chaque impulsion décompte exactement un (256 → 255 → … → 1), parce qu'il date le départ du
timer en arrière (`pending_cyc`) ; au dernier pas, sa règle « arrêt dans le dernier intervalle de
prescaler → recharge » produit la recharge que la routine lit.

Correction sourcée, `Mfp::storeStoppedCounter` (`tickLatched`) : [D] RTL MiSTery
`atarist/mfp_timer.v:119,145-177,202 @ a00deb5` — le prescaler bascule `timer_tick` au div-ième
front, le décompte a lieu au front suivant et `delay_mode` reste vrai à l'arrêt : un arrêt
tombé entre ces deux fronts n'annule pas le décompte engagé. Les dates d'un timer qui court
ne changent pas (décompte au div+1-ième front dans les deux modèles). À 01, le décompte engagé
recharge et produit la fin de comptage ([B] MC68901 janv. 1984 § 5.1.1 p. 5-1) ; MiSTery
laisse 00 (l. 122-124, « from Hatari ») : [F], tranché par une mesure sur 68901. [C] le contrat
de la routine : une impulsion de 12 cycles doit décompter au moins parfois ; avec la correction
elle décompte quand le 4e front tombe dedans (~68 % des phases), jamais deux fois. La fin de
comptage d'un tel arrêt est datée du front du décompte (`timerDueSub_`), non de l'écriture ;
l'écran est inchangé (0 px), la sonde `mfp.stop_latched_count_at_01` y passe 5 fois.

Plage : la correction sourcée équivaut, pour ces impulsions, à avancer le premier décompte d'une horloge,
borne basse de la plage qui affiche l'écran (avance 0 → noir ; 1 horloge, 2 horloges, div − 1 → écran
ST Connexion ; essais par une variable d'environnement, retirée). La règle d'Hatari, elle, **casse** l'écran
dès que l'impulsion décompte (avance 1 et règle d'Hatari → noir) : à 2 → 1 le compteur s'arrête à 01 dans
son dernier intervalle, la règle le recharge depuis TADR (0), 01 n'est jamais lu. L'arrêt littéral de la
fiche (A43, 2026-11-10) est donc conforté par le titre même qu'Hatari cite pour sa règle :
[HATARI_DIVERGENCES § 1, « Arrêt dans le dernier intervalle de prescaler »](HATARI_DIVERGENCES.md#1-mfp-68901--mfpcpp--mfpc-rs232c).
Froggies Over The Fence, l'autre titre cité : disquettes absentes de ce poste, non rejoué.

Règle de la fiche et sa source, lignes et commits d'Hatari, garde `tests/mfp_pulse_logic.cpp` : même entrée de
HATARI_DIVERGENCES. Propre au cas : chez Hatari l'impulsion dure exactement une période de prescaler et la règle ne
joue qu'au dernier pas ; elle imite le décompte qu'un vrai 68901 fait pendant une impulsion courte, modélisé à part
(« Décompte engagé à l'arrêt », même § de HATARI_DIVERGENCES). Dans la garde, arrêt et reprise échouaient avant la
correction. Pas une capture sur machine.

Recette : TOS 1.02 UK, ST 1 Mo, disque 1 en A ; Espace à 4000 et 7500, HELP à 9700, F8 à 10010,
disque 2 en A à 10200 (`--disk-at`), Espace à 10400 ; texte fixe « featuring 18 kHz 4-voice… »
à 12000, identique au pixel à Hatari (VBL 11999 à 12001). Étalon `punish_your_machine_stcnx`
(`ref_kind` hatari ; `run_etalons.py` apprend `disk_at`). Garde de puce nue :
`tests/mfp_pulse_logic.cpp` (boucle de ST Connexion, arrêt dans la dernière horloge).

## Beams sur le web — flashes blancs entre les scènes (2026-12-10)

Le passage au blanc signalé sur la démo **Beams** de tSCc est visible sur un
Falcon030 physique. TPau65 a enregistré son Falcon 14 Mio via OSSC et carte
Startech USB3HDCAP. Les 13 transitions du premier couplet et du refrain se
retrouvent dans le même ordre sur la vidéo publiée, dans Chrome et dans le
cœur natif. [Capture de TPau65, première transition à 42,88 s](https://www.youtube.com/watch?v=noeUHnv9Ayo&t=42s)

| Transition | Falcon filmé, à 25 images/s | Page web, à partir de la navigation | Headless avec contention VIDEL, VBL incluses |
|---|---|---|---|
| 1 | 42,88 s · 120 ms | 51,87 s · 144 ms | 2639–2645 |
| 2 | 45,96 s · 200 ms | 54,93 s · 250 ms | 2792–2803 |
| 3 | 49,16 s · 240 ms | 58,29 s · 139 ms | 2960–2966 |

Sur les 13 transitions, la durée observée va de 120 à 400 ms sur la vidéo et de
139 à 384 ms sur le web. Les origines des chronos diffèrent avec le démarrage.
Le verdict [A] porte sur la présence et la succession des flashes. La vidéo
publiée est échantillonnée toutes les 40 ms et a subi la chaîne de capture.

**Méthode.** Sur la moitié centrale en largeur et en hauteur, seuil de 80 % des
pixels échantillonnés proches du blanc. Sur la vidéo, conversion en gris et seuil
à 190/255 (le plateau blanc de la capture est vers 205) ; sur NeoST, moyenne
RVB ≥ 235/255. Dans Chrome, la mesure porte sur les pixels transmis à WebGL
avant dessin. La texture garde sa taille de 420 × 283 pendant ces transitions.
La mesure web du 10 décembre utilisait `?machine=falcon&mem=4m&monitor=rgb&demo=beams`.

Rejeu natif, avec l'archive `disks/etalons/falcon/BEAMS_V01.ZIP` décompressée,
depuis la racine du dépôt :

```sh
build/neost-headless roms/etos512us.img --machine falcon --mem 4m --monitor rgb \
  --no-disk --gemdos /chemin/vers/beams --gemdos-ro --auto 'C:\BEAMS.PRG' \
  --frames 2647 --shot-from 2637 --shot-every 1 /tmp/beams-
```

## Démos Falcon et TT : verdicts titre par titre

Critère fixé par l'auteur : les profils TT030 et Falcon030 seront présentables « quand le TT
et le Falcon lanceront sans erreurs des démos rasters complexes ». Corpus, URL, SHA-256, configurations et
lancement : [Démos Falcon et TT](TEST_SOFTWARE.md#démos-falcon-et-tt-2026-12-04). Propre à ces verdicts :
sur Falcon, NVRAM `$00A2` (ST basse PAL : les empreintes sont à 50 Hz ;
le bureau s'ouvre de toute façon en ST basse, comme celui du TOS sans `NEWDESK.INF`, et la
NVRAM de mise sous tension, `$0082`, le mettrait à 60 Hz).
Hatari a03cd7c3 lancé de même (`--harddrive`, `--auto`, touches par `--cmd-fifo`). Hatari
rend le VIDEL et la vidéo du TT d'un bloc à la VBL : sur un effet de balayage il n'est pas
la référence. Captures NeoST toutes les 600 trames de 1 200 à 6 000 (200 ou 300 pour les
titres revus de près), Hatari à 5 instants ; verdicts sur la cohérence de l'image (pas de
déchirure, dégradés continus, texte lisible) et sur l'enchaînement des écrans comparé à
Hatari, grade F faute de capture d'un Falcon ou d'un TT réel. NeoST présente une ligne
source par rangée : un mode à lignes doublées (VMD bit 0) sort à demi-hauteur (420 × 141
pour in2ition, 419 × 140 pour Whirlpool), Hatari à hauteur doublée ; ce n'est pas un écart
de contenu.

### Défauts corrigés pour le corpus

1. **Lecteur courant du disque GEMDOS sous TOS 4** (`57bbde28`) : TOS 4.02/4.04 ne tient
   pas `p_curdrv` (`$37`) dans la basepage ([C] TOS 4.02 et 4.04 exécutés le 2026-12-04 : après
   `Dsetdrv(2)`, `Dgetdrv` rend 2 et l'octet `$37` reste à 0 ; essai consigné dans `src/io/GemdosHd.cpp`, `GemdosHd::currentDrive`, sans adresse de ROM) ; NeoST le lisait et envoyait les ouvertures
   relatives d'un programme lancé de C: vers A:. Cas `tos4-relative-open` du banc.
2. **Largeur présentée par le VIDEL** (`646c7c2a`) : 1 024 → 2 048 pixels pour
   « 1600 x 600 ». Cas selftest « 1600x600 ».
3. **Handshake DMA → DSP tenu** (`123c7c04`) : tant que le DSP tient PC4
   haut, un mot passe à chaque créneau ([B] Toolkit Hardware.29, horloge gatée ; Hatari en
   livre un par écriture). Lockup mixe sa musique sous la minuterie du SCI, modélisée depuis
   `b5e51de0` (le premier commit mauvais du bisect), et attendait un second mot sans fin.
   Selftest crossbar « handshake tenu ».
4. **Fread de longueur « négative » sous TOS 4** (`2c5645ca`) : TOS 4.04, exécuté sur
   une disquette, lit la longueur non signée et va jusqu'à la fin du fichier ; le disque
   GEMDOS hôte rendait 0. Delta charge ses modules par `Fread(h, -1, …)`. Cas
   `tos4-fread-all`.
5. **Octets pairs `$FF8902-$FF8912` à `$00`** (Crossbar::regRead) : Lockup lit le compteur
   du DMA par un mot long en `$FF8908` ; avec `$FF` (Hatari) son compte devient
   `$FF000400` et, lu non signé, charge 5,5 Mio. Elle tourne sur un Falcon de 4 Mio : l'octet
   y vaut `$00` (falconfpga aussi). [C] contrat de la démo : `Demo/file_id.diz` l. 44 de
   `Lockup_v13.zip` (« with (at least) 4MB ») et `demo.tos`, décalage `$643C` du fichier (`move.l $ffff8908.w,d0 ; lsl.w #8,d0 ;
   move.b $ffff890d.w,d0`) ; [E] falconfpga `falcon_dmasnd.v @ 93cc0eb9` cité par `Crossbar::regRead`, dépôt absent de ce
   poste, ligne non rouverte (tranché par la lecture de ce fichier à cette révision) ; [F] non mesuré sur un
   Falcon, tranché par SDMAPR.PRG (accès octet, mot et long à `$FF8908`). Selftest `testEvenBytes`.
6. **NVRAM de mise sous tension et INF virtuel** (`ee21296a`) : mot vidéo `$0082`, le mode
   que TOS 4.04 prend après un reset de NVRAM ([C], `FALCON_BRINGUP.md`) ; le bureau de
   `--auto` s'ouvre en ST basse comme celui du TOS sans INF (il suivait la NVRAM depuis
   `1ee68297`, d'où Are You Experienced? qui rendait la main). Cas `tos4-auto-desktop`.
7. **TT-RAM des cartes de tiers** (`24a80f49`) : 32 à 256 Mio ; Elegant Machinery en exige
   plus de 16.
8. **Premier mot du handshake DMA → DSP à 32 MHz** (`842ab28b`, 2026-12-05) : la musique de
   Lockup, flux IMA ADPCM décodé par le DSP, commençait chaque bloc un mot trop tôt :
   [Lockup : musique IMA ADPCM, premier mot du handshake DMA → DSP](#lockup--musique-ima-adpcm-premier-mot-du-handshake-dma--dsp-2026-12-05).

Le coût du port hôte du DSP (8 bits, quatre horloges par octet) est fusionné (`64768706`) : Hmmm, Warum, Autowaschen Verboten, Papa Was A Bladerunner, EKO System
et Sonolumineszenz en dépendaient.

### Verdicts par titre

| Titre | NeoST (`08b842c3` ; lignes revues et nouvelles : branche `demos2`) | Hatari a03cd7c3 |
|---|---|---|
| Chipo Django 1 (Rabenauge) | ✅ rasters Timer B en palette ST : logo sur noir, bande bleue sous la liste, défileur à rasters ; identique au rendu STE de NeoST | ❌ fond entièrement bleu (sa table de compatibilité le note) |
| Enraged (Avena & Digital Chaos), Espace | ✅ plasmas pleins, damier, logos ; plasma en miroir centré, plus de long écran blanc, éclairs du sol de la scène 3D présents aussi sur le Falcon filmé : [Enraged](#enraged--plasma-en-miroir-écran-blanc-et-éclairs-du-cache-de-données-2026-12-31) | ❌ plasmas en bandes dédoublées (« updated only in narrow strips ») |
| Whirlpool 128k (Extream) | ✅ logo puis tunnels et plasmas radiaux (419 × 140, lignes doublées), en raies verticales d'un pixel voulues par la démo ; écran noir possible par une course du SSI : [Whirlpool](#whirlpool--raies-voulues-et-course-ssi) | ✅ mêmes raies |
| TT-Highres (tSCc, TT VGA) | ✅ FIDÈLE pour l'alignement : une palette de 16 couleurs par ligne, stries dans les données : [TT-Highres](#tt-highres--palette-par-ligne) | ❌ images lacérées |
| 1600 x 600 (Archangel), deux touches | ✅ 1 680 × 605, 5 × 3 images de 320 × 200 | sort au bureau après une touche (non poursuivi) |
| Are You Experienced? (EKO) | ✅ enchaînement de Hatari (Ranma, logo, texte rouge, vaisseaux) | ✅ |
| Electric Night (Dune) | ✅ mêmes écrans, plus loin que Hatari à trame égale ; plus d'image en cours de dessin depuis que la VBL est datée sur le VIDEL (VBB le 2026-12-09, VSS depuis le 2026-12-30 : [étude](#sonolumineszenz-et-electric-night--vbl-du-videl-datée-de-vss-2026-12-09-précisé-le-2026-12-30)) | ✅ |
| Hmmm (Escape) | ✅ étoiles, « break in line » | ✅ |
| EKO System | ✅ salle 3D, z-buffer, blobs | ✅ |
| Papa Was A Bladerunner (EKO) | ✅ intro, cube texturé, défilé de cubes | ✅ |
| Sonolumineszenz 1.2 (Avena), Espace | ✅ paysage, poissons, baleine, période blanche (notée aussi par Hatari), logo Avena ; titre défilant sans saut depuis que la VBL est datée sur le VIDEL (VBB le 2026-12-09, VSS depuis le 2026-12-30 : [étude](#sonolumineszenz-et-electric-night--vbl-du-videl-datée-de-vss-2026-12-09-précisé-le-2026-12-30)) | ✅ |
| Warum, Autowaschen Verboten (Lazer) | ✅ logo Lazer, cercles, fil de fer ; damier et titre | ✅ |
| Agony (DNT Crew), « spread.ntk » tapé | ✅ « presents », logo en flammes, crédits, dégradés. Cas `agony` de `tools/run_falcon_demos.py` aux trames 3 300, 3 600 et 5 400. | VFC incomplet selon sa table |
| Yepyha (Toons) | ✅ neige, logo Toons, ballons, salle en fil de fer, escargot (jusqu'à 4 800) | ✅ |
| in2ition (Mystic Bytes, FPU) | ✅ mêmes écrans (logo, bokeh, titres) | ✅ |
| Joy (New Beat) | ✅ logos New Beat et Joy animés | ✅ |
| Obnoxious (Inter), lanceur à 10 VBL | ✅ logos, fil de fer, image, bulles, rayons (jusqu'à 6 000) quand son Timer D est programmé dans une phase saine ; figée en noir 320 × 100 dans ~11 % des phases du quartz du MFP (27 % avant le décompte engagé à l'arrêt, 2026-12-05) : course de la démo, prouvée par balayage ([étude](#obnoxious--tddr-du-timer-d-écrit-avant-larrêt-course-de-la-démo-2026-12-05)) | noir puis partiel |
| Beams (tSCc) | ✅ = Hatari ; au-delà des captures, le tunnel vert (trame ~6 070) était brouillé et la démo mourait, corrigé le 2026-12-09 (horloge du 68030 figée après un blit HOG, rangée de tête) | ✅ |
| 124 Beers Later (Trio, VGA) | ✅ logo Trio, images | ✅ |
| Chaos A.D. (DNT Crew), touche F | ✅ enchaîne jusqu'à 9 600 : disquette, anti-Intel, « presents », plasma en deux cadres, logo DNT dévoilé par blocs, « coming up » ; la hauteur du premier plasma (Hatari : moitié) reste [F] sans capture | plasma à mi-hauteur selon sa table |
| Delta (Lineout), « 1 » puis « a » au menu graphique | ✅ partie A (« a funny production », plasmas, nuages) = Hatari, après le correctif de Fread ; la touche frappée pendant l'intro y est lue et jetée par la démo elle-même | ✅ partie A |
| Lockup (Mystic Bytes), 4 Mio | ✅ image : anneaux, logo, « level 454 », cubes, « hello » jusqu'à 6 000, avec la NVRAM ST basse comme avec celle de mise sous tension — après trois correctifs : handshake tenu, octets pairs du DMA à $00, Fread non signé. ✅ musique (2026-12-05) : flux IMA ADPCM décodé par le DSP sans saturation, enveloppe égale au décodage hors ligne, après le correctif du premier mot du handshake à 32 MHz ([étude](#lockup--musique-ima-adpcm-premier-mot-du-handshake-dma--dsp-2026-12-05)) ; avant : 14 % des échantillons au-delà de 30 000, une voie figée par plages | ❌ 4 Mio ; 14 Mio et sans musique selon sa table |
| Glasstro, 256MBROT (tSCc, TT) | ✅ = Hatari | ✅ |
| Dynamite (Unit 17, TT) | FIDÈLE : mosaïque 2 × 2 et égaliseur voulus par la démo : [Dynamite](#dynamite--mosaïque-et-égaliseur-voulus) | même mosaïque, sans égaliseur |
| Monscape (Escape, TT ECL) | FIDÈLE (rangée du tableau de tête) : tourne depuis `AUTO` | idem |
| Elegant Machinery (Evolution, TT, 32 Mio de TT-RAM) | ✅ cubes, logo Evolution, titre sur image ; exige plus de 16 Mio (piste de 24,5 Mio en mémoire) : carte de tiers (`--tt-ram 32m`) | ✅ avec 28, 32 ou 64 Mio |
| TT-Noise (KÜA, TT) | écran gris = Hatari : la démo écrit le compteur vidéo `$FF8205/07`, « RO » au manuel du TT (« Atari TT030 Hardware Reference Manual », Atari Corporation, SHA-256 93c17bee…, p. 24 du PDF, « ST/TT VIDEO SUBSYSTEM »), donc sans effet ; FIDÈLE au manuel [B], sans preuve que l'auteur l'ait vue tourner sur le fer | idem |
| Lost Blubb (Lazer), souris sur START | ✅ silhouettes, tunnels, danseuse, route, grilles, étoiles jusqu'à 8 400. Cas `lost-blubb` de `tools/run_falcon_demos.py` aux trames 3 900, 5 700 et 7 200. | non piloté |
| X-tasie (Trio), centrage à la souris puis clic | ✅ l'écran de centrage suit la souris d'un bloc ; parodie Windows 95, logo, tunnel, sphère, salutations, placage de textures. Cas `xtasie` de `tools/run_falcon_demos.py` aux trames 3 600, 4 500 et 6 000. | non piloté (sa table : défaut VIDEL au déplacement) |
| Entracte (EXA) | test de cycles passé : son test ($1F400) veut 16 641-16 896 tours d'une boucle par trame, NeoST en fait 16 792 et la démo continue (13 314 et retour au bureau avant le modèle des cycles de bus) : [Cycles de bus du 68030](FALCON_BRINGUP.md#cycles-de-bus-du-68030), `python3 tools/run_bus030_bench.py --only entracte`. La suite de la démo n'a pas de cas dans `tools/run_falcon_demos.py`. Suites : TODO « Cycles de bus du 68030 sur le Falcon et le TT » | ❌ 26 637 tours, même retour |
| Silly Venture 2k19 invitro (Mystic Bytes), 14 Mio | ✅ étoile, logos, orc, plasma « RZOG PLAZMA », défileur | « plasma faux » selon sa table |
| Stocasto (NoCrew) | ✅ boules, cube, damier, défileur (cube présent avec la VBL à VSS, perdu avec la VBL au VBB et les cycles de bus du 2026-12-30) ; fond bleu-violet, comme la vidéo citée par Hatari | fond noir |
| Terrorise Your Soul (tSCc) | ✅ initialisation, « the makers are », logo, tunnel, objets | sans MMU : musique absente selon sa table |
| Atari UK demos, PLASMA50 (Black Scorpion), espace | ✅ rotation-zoom True Color à 50 Hz, image cohérente aux captures | « screen update issues » |
| Time Out (Mystic Bytes), espace | ✅ logo Mystic, tunnel, plasma, crédits jusqu'à 6 000 | noir après le tunnel selon sa table |
| Bound 4 (Crac) | ✅ baleines (C.L.O.E. raytracer) et sphère de verre texturée qui rebondit jusqu'à 15 000 trames (5 min), effet unique ; même image que la capture de pouet (prod 23589) | ❌ figé sans la sphère (sa table : « Freezes with music playing » ; pouet : « doesn't display the globe ») |
| Cycedelic Knockout (Mugwumps), `--desk-mode 0022`, Espace | ✅ avertissement, « we write the year 2594 », passerelle et génériques, distorsion, titre, textures tournantes, kaléidoscopes, danseur, plasmas, tunnel jusqu'à 12 000 ; musique sans saturation. Elle refuse le bureau compatible ST (« don't start this demo in the com ») : `--desk-mode` pose le mot Falcon dans la NVRAM et la ligne `#E` de l'INF virtuel, que le bureau de TOS 4.04 suit | ✅ mêmes écrans avec `--tos-res ttmed` |

Bilan au 2026-12-04 : sur 39 titres, 36 enchaînent leurs écrans sans défaut visible aux trames capturées.
Entracte, qui manquait alors (elle mesurait le 68030 et le trouvait 25 % trop lent), passe depuis son test de
cycles (rangée ci-dessus). À cette date, aucun verdict n'était adossé à une capture du fer, sauf l'image de
Bound 4 qui égale celle de pouet (provenance non dite) ; les captures de Falcon réels consultées depuis sont
citées dans les rangées et les sous-sections. Reste ouvert : TODO, « Démos Falcon et TT : titres restants du
corpus » (hauteur du premier plasma de Chaos A.D., à mi-hauteur chez Hatari, [F]).

### Enraged : plasma en miroir, écran blanc et éclairs du cache de données (2026-12-31)

Enraged (Avena & Digital Chaos), Espace. ✅ plasmas pleins, damier, logos ; plasma en miroir centré depuis le 2026-12-30, comme sur la [vidéo d’un Falcon réel](https://www.youtube.com/watch?v=Jes9K8n7sYs) (`Videl::doubledFlags`) ; avant, haut écrasé et bas répété.

Depuis le 2026-12-31, plus de long écran blanc (la démo attend le repère 8 de sa musique, présent des trames 16072 à 16392, et l’atteint vers 16280) et motifs sur toute la largeur (`Videl::deWords`).

**Boule violette (2027-01-02)**. Sur Falcon RGB, 4 Mo, EmuTOS 512 US, lancer `AVENA_DC.PRG`
depuis C: et appuyer sur Espace à la trame 1000. Vers la trame 18 000, la démo ouvre puis referme
un rideau en déplaçant VBE et VBB toutes les deux trames. La 0.8.1 masquait le bas à l’écriture
de VBB puis remontrait l’image entière à la trame suivante. Pour VDB/VDE = 87/567 et VBE/VBB = 245/415,
la dernière ligne colorée passait ainsi de 81 à 119 (origine 0). Elle reste à 81 sur les deux trames
depuis la correction de `Videl::verticalFlags`. Le test `testVerticalCurtain` vérifie les deux bords,
avec et sans doublage, et le maintien du DE sous le noir.

Le sol noir par éclairs de la scène 3D existe sur le vrai Falcon ([A] 16 éclairs sur la vidéo) : la démo coupe le cache de données pendant le remplissage, et le compteur que l’interruption du Timer B écrit alors peut rester périmé dans le cache ([B] MC68030 UM § 6.3.1.6). Mais cette interruption lit d’abord, relativement au PC, un pointeur placé 8 octets avant le compteur. [B] § 6.1.2, p. 6-6 : le cache garde ces lectures et son étiquette porte FC0 à FC2 ; la ligne change donc d’étiquette et le compteur est relu en mémoire. NeoST ne faisait ni l’un ni l’autre jusqu’au 2026-12-31 (92 éclairs sur la scène, à 50 images/s). Depuis, l’éclair ne dépend plus que de l’adresse de chargement : aucun quand les deux variables partagent une ligne (EmuTOS, TOS 4.04 sans résident), 22 à 25 à 25 images/s quand la démo est chargée 8 octets plus loin. [F] La machine filmée était dans le second cas ; un relevé de l’adresse de chargement le dirait.

Hatari a03cd7c3 : ❌ plasmas en bandes dédoublées (« updated only in narrow strips »). Autre point ouvert du titre : TODO, « Enraged : scène 3D 6 % trop lente ».

### Whirlpool : raies voulues et course SSI

Whirlpool 128k (Extream). ✅ logo puis tunnels et plasmas radiaux (419 × 140, lignes doublées), en raies verticales d'un pixel voulues par la démo : [C] `$3E748`, un seul index lu, puis deux pixels voisins pris dans deux tables, `(A1,D0)` et `(A2,D0)`, qui mélangent deux plasmas (2026-12-31 ; l'ancien « lisses » venait de captures réduites). Écran noir si un créneau du SSI tombe entre la pose de TE et l'écriture de TX (~40 cycles sur ~650) : l'interruption mène à `P:$0012`, vide ([B] DSP56000 UM 1990 § 11.3.2.2.12 p. 11-80 : écrire TX avant TE). 12 lancements décalés sur 12 passent ; [F] même course sur le fer. Hatari a03cd7c3 : ✅ mêmes raies.

### TT-Highres : palette par ligne

TT-Highres (tSCc, TT VGA). ✅ FIDÈLE pour l'alignement [C, données de la démo] : une palette de 16 couleurs par ligne écrite après chaque front de fin de DE (Timer B du MFP-ST), deux écrans et deux jeux de palettes alternés à 30 Hz (« 1280x480 … 32 colors per scanline », son README). Rendu hors ligne des écrans et des tables vidés : la palette k sur la ligne k donne une rugosité ligne à ligne de 7,4, ±1 ligne 19-20 ; les stries restantes sont dans les données (sauts non corrélés entre les deux trames, r = 0,04), adoucies par la moyenne comme par l'œil sur le fer. Hatari a03cd7c3 : ❌ images lacérées.

### Dynamite : mosaïque et égaliseur voulus

Dynamite (Unit 17, TT). FIDÈLE [C, code de la démo] : sur TT couleur, elle choisit elle-même la TT moyenne 640 × 480 ($1F0A2 : `$04` dans `$FF8260`, `$0400` dans `$FF8262`) et recopie chaque image 320 × 200 en mosaïque 2 × 2 dont un masque choisit les quadrants ($2CB58) : l'écran « doublé en diagonale » est son dessin. Les barres vertes du bas sont son égaliseur : Timer B à 255 + 184 + 1 lignes, puis 38 lignes où elle réécrit la couleur 1 de la palette TT ($FF8402) à chaque ligne ; Hatari, qui peint le TT d'un bloc à la VBL avec la palette finale, ne peut pas les montrer. Hatari a03cd7c3 : même mosaïque, sans égaliseur.

### EPlay 1.69 : émission du SSI chargée au début du créneau (2026-12-04)

Règle gardée dans [FALCON_BRINGUP § SSI](FALCON_BRINGUP.md#ssi) (frontières de mots, `Machine::syncDsp`, trois
selftests). Récit :

- Juge réel : EPlay 1.69 (AERA, GPL v2, [logithèque](TEST_SOFTWARE.md#falcon--dsp56001-et-crossbar))
  décode le MP3 sur le DSP et rééchantillonne un WAV de 44,1 kHz à 49 170 Hz en recevant
  le DMA par le SSI (émission et réception actives, mode réseau à deux mots). Deux défauts
  de NeoST, trouvés sur le WAV puis sur le MP3, sont corrigés ; Hatari a03cd7c3 n'avait ni
  l'un ni l'autre :
  - l'émission du SSI se chargeait à la FIN de son mot, avec la longue interruption de
    réception du même mot ; le mot suivant, à 81 cycles, était manqué (voies inversées
    jusqu'au réalignement d'EPlay, au paquet suivant). [B] UM § 11.3.2.3.7 et fig. 11-86 :
    TX passe au registre à décalage au DÉBUT du créneau. Le Crossbar sert désormais des
    frontières de mots : chargement de l'émission au début, livraison à la fin ;
  - un accès du 68030 au port hôte en cours d'instruction menait le DSP au-delà d'un
    créneau du Crossbar encore en attente ; le chargement de l'émission arrivait en retard
    dans le temps du DSP. `Machine::syncDsp` mène d'abord le Crossbar à la même date.

  Après correction (2026-12-04), tons de 1 000/1 500 Hz (MP3) et de 700/1 100 Hz (WAV)
  sans inversion sur 12 et 6 s, fréquences exactes à 0,002 Hz, amplitude et résidu égaux
  à ceux d'Hatari (MP3 : 1941 contre 1943, 28,2 contre 28,5 dB). Cas sans média :
  `testSsiTightSlot`, `testDspLink` (Crossbar) et `testFalconSsiOrder` (machine).

### SSI du DSP : demandes en niveau et ordre des voies (Hmmm, Lockup, Chaos A.D. ; 2026-12-05)

Règle (ROE, TUE, effacement par SSISR, demandes en niveau), références UM, relecture du manuel du 2026-12-05 sur la
réception et le mode à la demande, et quatre sondes [F] : [FALCON_BRINGUP § SSI](FALCON_BRINGUP.md#ssi). Ce qui reste
propre au cas :

- La demande en niveau est ce qui manquait derrière la rustine d'Hatari
  (`dsp_core.c:767` @ 36a8acf0, recopiée par NeoST jusque-là) : sans elle, le
  premier créneau après TE trouve TDE à 1, d'où une sous-alimentation, le vecteur P:$0012
  et plus de son (contre-épreuve : TUE modélisé mais demande levée au créneau, 20 des 28 démos
  prennent le vecteur P:$0012 ; Obnoxious, Enrage, Whirl et Chaos A.D. finissent sur un écran
  uni). Rejoué sur le corpus : aucune démo ne pose TUE ; ROE monte une fois, en
  scrutation, dans Beams, In2ition, Joy et SV2019 (sans effet).
- Hmmm et Lockup posent TIE et TE avec
  TDE à 1 (reset) sans écrire TX d'avance, au départ de leur musique (44,02 s et 40,24 s ;
  muettes avant) : le premier mot, écrit aussitôt, part au premier créneau de la trame, la
  voie gauche (sources au guide). Avant le 2026-12-05 il partait au second :
  voies échangées sur toute la musique (Lockup : voie droite d'avant ≡ voie gauche,
  corrélation 1,0000 ; Hmmm 0,98-0,99), sans bascule en cours de morceau. Hatari ([D]
  @ 36a8acf0, son de Hmmm enregistré) s'accorde avec le nouveau sens (bilan G/D 1591/847 contre
  1591/806) ; Lockup y est muet. L'étoile de Hmmm tourne avec un temps de
  décalage (empreinte de la trame 4200 relevée à nouveau).
- RE posé en cours de mot, sur lequel le manuel se tait : le mot passe, comme avant (sonde
  `dsp.ssi_re_set_mid_word`). Le lire au début aussi bloquait Chaos A.D. sur l'écran « intel » (trame 6000), qui pose
  et coupe RE à chaque VBL autour d'un flux DMA → DSP.

### Lockup : musique IMA ADPCM, premier mot du handshake DMA → DSP (2026-12-05)

Défaut 8 de la liste, premier mot du handshake DMA → DSP à 32 MHz (`842ab28b`, 2026-12-05). La musique de
Lockup est un flux IMA ADPCM (`data/2e97533c`) que le DSP décode à mesure. Programme DSP
désassemblé (trace `NEOST_DSP_TRACE`) : minuterie du SCI (P:`$7AAE`), deux blocs par tick
(gauche, droite), 64 mots par bloc (prédicteur, index 0-88, 62 mots de quatre quartets),
décodeur P:`$0026-$005B` (pas et index IMA standard, prédicteur non borné). Le flux n'est
aligné qu'au 18ᵉ bit du fichier (index valide dans 100 % des 200 premiers blocs, contre
92,5 % au 19ᵉ bit, 53 % au 17ᵉ et 42,5 % au mieux ailleurs ; seul le décodage au 18ᵉ bit
est sans saturation) : il est écrit pour le décalage de deux bits ([D] Hatari, lecteur MPEG de nocrew)
ET un premier mot absorbé. L'initialisation du DSP (P:`$7B42-$7B5C`) lit d'abord la durée
du morceau en ticks : `$582F` = 22 575 = `(w0 << 2) | (w1 >> 14)`, et 22 575 × 256 octets
font la taille du fichier à 192 octets près (5 779 392). NeoST livrait `$160B` (le 68030 réécrit la matrice après la
demande du DSP, si bien que le premier mot passait sans décalage), puis `$0003` : chaque
bloc commençait un mot trop tôt (prédicteur pris pour l'index, saturation). Correctif
`Crossbar::slotDmaPlay`. Mesure, 45-60 s (binaire `5bdd4d2d`, relecture du 2026-12-05) :
avant 11,4 % d'échantillons à ±32 000 et 17 % au-delà de 30 000, RMS ~19 700, composante
continue de -4 100 à -5 000 ; après 0,0 %, RMS ~2 850, continue nulle, enveloppe RMS
égale au décodage hors ligne du fichier (617/1 911/3 092 contre 517/1 986/3 029 les trois
premières secondes). Selftest crossbar « premier mot = (w0 << 2) | (w1 >> 14) ». Hatari ne
joue pas la musique (pas de minuterie SCI) : pas d'oracle ; le verdict repose sur le code
et les données de la démo [C].

### Lockup : traits au transfert DSP → 68030 (2026-12-12)

Le parcours headless de Lockup 1.3, Falcon030 de série, EmuTOS 512 Kio US et
14 Mio, a rencontré des lectures de RXM avec RXDF à zéro sur 1 634 trames
en RGB et 636 en VGA, sur 8 700 trames par mode. Ces compteurs incluent les
cas où l'octet ancien a la même valeur que le nouveau. Le défaut se reproduit
avec TOS 4.04 en VGA et 4 Mio, sur 29 des 2 900 premières trames. La routine graphique
lit des mots à `$FFA206` et les écrit en mémoire vidéo. Lorsqu'un nouveau
mot arrive entre les deux cycles du port à 8 bits, la lecture combine
l'ancien RXM et le nouveau RXL.

En RGB à la trame 1 238, les lectures aux PC `$01834C` et `$01835C` écrivent
`$00F0` et `$F000` aux adresses `$8E2C62` et `$8E2C72`, pour des mots DSP
`$07F0` et `$0000`. La substitution de ces deux valeurs dans une sonde
temporaire, à dates identiques, change sept pixels sur la ligne 135 de
l'image présentée à la trame 1 240. Cette comparaison localise ce trait
dans les données remises au VIDEL.

[B] Motorola *DSP56000/DSP56001 User's Manual* (1990), § 10.2.2.4 et
§ 10.2.6.5 p. 10-57 : RXDF annonce la disponibilité des trois octets. La
GAL ne retient pas le bus en attendant RXDF ([C] `U44.JED` et
[les deux chemins de DSPDS dans U68.JED](SILICIUM_MESURES.md#deux-chemins-dans-u68)).
La cause est
dans la prélecture du vecteur HTDE. Quand le premier saut sur bit
périphérique consomme les deux mots de prélecture, le DSP reprend au
vecteur dès la fin du saut ([B] § 8.2.3 et fig. 8-6). NeoST exécutait
une prélecture normale supplémentaire.

La démo originale exécute un `JCLR` de deux mots pendant que son vecteur
de transmission alimente le port hôte. Si la recherche du vecteur remplace
le deuxième mot, le DSP abandonne l'instruction et la reprend au retour
(Motorola DSP56000/DSP56001 User's Manual, §8.2.3). NeoST applique cette
règle aux sauts sur bit périphérique avant la lecture du port. Une lecture
anticipée de HRX aurait consommé le mot. Le test DSP vérifie cet effet de
bord. Dans Lockup, compter la branche entière à ce stade retardait le mot
suivant et produisait des traits horizontaux. Les captures Firefox montrent
les anneaux, le logo et les cubes après correction. La phase exacte des
transferts de cette démo reste à mesurer sur Falcon physique. Écart avec Hatari :
[HATARI_DIVERGENCES](HATARI_DIVERGENCES.md) § 17, entrée [DSP17].

Après correction, zéro mot mélangé sur trois parcours de 12 000 trames
(EmuTOS RGB, EmuTOS VGA, TOS 4.04 VGA). En tout, trois accès RXM ont
précédé RXDF, et l'octet conservé y était égal à l'octet du nouveau mot.

Les dates de HEN, DSACK0 et de la mise à jour de RX restent à relever sur
le matériel, voir « Cycles de bus du 68030 sur le Falcon et le TT » dans
le plan de travail.

### Lockup : bruit d'intro et filtre de la sortie casque (LM386) (2026-12-12)

La capture publique de référence vient d'un [Falcon030 de série en VGA](https://www.youtube.com/watch?v=m1poIwAvH_Q).
Les craquements audibles à l'entrée de la musique figurent déjà dans cette
capture [A]. Ils font partie du signal à restituer. Les cinq secondes
silencieuses relevées dans NeoST concernent le démarrage de la machine,
avant la musique. Le contrôle des ruptures de la sortie hôte utilise le
compteur d'épuisement du tampon et celui des échantillons jetés.

La piste stéréo à 48 kHz de la vidéo a été alignée par corrélation sur
le WAV de NeoST (TOS 4.04, VGA). Les bandes-son se recalent avec
31,715 s de décalage. Entre 12,34 et 13,04 s dans la vidéo, le bruit
d'intro mesure −23,3 / −25,9 dB RMS (gauche / droite) par rapport à
la musique entre 14,29 et 23,29 s. NeoST donnait −21,5 / −24,4 dB.
Sur le pic vers 12,74 s, l'écart était de 3,5 / 3,7 dB.

La capture montre environ 6 dB de renfort des graves par rapport au
médium, conformément au [Falcon030 Developer Support Package, « Stereo Headphone Output »](https://www.atarimania.com/documents/Atari-Falcon030-Developer-Support-Package.pdf#page=59).
Le premier réglage donnait un pic encore trop fort de 0,9 / 1,5 dB vers
12,76 s. Le [schéma Atari, rév. A, feuille 10](https://retrotechwiki.com/images/0/0a/Atari_Falcon030_Schematic_Rev_A.pdf#page=10)
donne le réseau de contre-réaction du LM386, 10 kΩ et 33 nF en série,
en parallèle des 15 kΩ internes
([Texas Instruments, LM386, § 9.2.1 et 9.2.5](https://www.ti.com/lit/ds/symlink/lm386.pdf)).
Le modèle de cet étage donne un pôle à 193 Hz et un gain en haut de
bande de 0,4 par rapport aux graves. Le gain maximal est normalisé à 1
pour garder la marge de sortie hôte.

Après correction, le pic en TOS 4.04 VGA est à −8,47 / −9,12 dB
par rapport à la musique. Il est donc à 0,44 dB ou moins de la piste
Opus et à 0,36 dB ou moins de la piste AAC. Sous EmuTOS RGB (14 Mio),
les deux voies du passage correspondent en ordre inverse
(corrélations 0,991 et 0,995), avec des écarts de pic d'au plus 0,65 dB
par rapport aux voies correspondantes de l'Opus. La cause de l'ordre
différent et le réglage de la chaîne de capture restent inconnus.

### Obnoxious : TDDR du Timer D écrit avant l'arrêt, course de la démo (2026-12-05)

Symptôme : depuis `e065cc5c` (opérandes du 68030 comptés un à un), Obnoxious (Inter, 1995)
se figeait sur un écran noir 320 × 100 vers la trame 2 080. La VBL n'y joue aucun rôle (une dérive
du Timer D contre la VBL, fenêtre de ~8 %, a été écartée).

Mécanisme, relevé par trace datée (`NEOST_TRACE_CYC`) et un journal temporaire des écritures
du MFP. Juste après une attente de VBL, la démo installe son mixeur sous Timer D :

```
$1FB04  move.b #$F6,$FA25.w     ; TDDR = 246
$1FB0A  andi.b #$F0,$FA1D.w     ; arrête Timer D
$1FB10  ori.b  #$07,$FA1D.w     ; Timer D en délai /200
```

puis initialise le mixeur (`$1FE42`), qui ne pose la taille de bloc `$22BA0` qu'environ
13 800 cycles plus loin (`$1FE68`). Or TOS 4.04 a laissé Timer D en délai /4 avec
TDDR = 2 (horloge de l'USART à 9 600 bauds, [C] ROM exécutée, `[mfp] USART: 9600 baud … TDDR=2,
prescaler /4`) : le compteur passe par 01 toutes les 8 horloges du MFP, 3,26 µs, soit 26,11
cycles de 8 MHz. [B] MC68901 (janv. 1984) § 5.2.1 : TDDR écrit pendant que le timer compte
n'est chargé qu'au prochain passage par 01 ; § 5.2.2, note du tableau : un timer arrêté
garde son compteur, seul le résidu du prescaler est perdu. Deux issues :

- le passage par 01 tombe entre l'écriture de TDDR et l'arrêt (21 cycles chez NeoST : la
  durée de l'`andi.b` sur le MFP) : le compteur est rechargé à 246, la première interruption
  vient 20 ms plus tard, après l'initialisation ; la démo tourne ;
- sinon le compteur reste à 1 ou 2, l'arrêt le fige, et le redémarrage en /200 lève
  l'interruption 200 ou 400 horloges MFP plus tard (653 ou 1 306 cycles) : en pleine
  initialisation. Le mixeur (`$1FE98`) demande au DSP combien d'échantillons mixer (984),
  puis boucle par blocs de `$22BA0` = 0 : sans fin.

Dans le binaire d'avant `e065cc5c`, TDDR était écrit 6,6 cycles avant un passage par 01 ;
après, 21,0 cycles avant, et l'arrêt arrivait 1/256 de cycle trop tôt. La phase dépend de
tout ce qui précède, au cycle près ; sur le fer, le quartz de 2,4576 MHz du MFP est
indépendant de l'oscillateur de 32,084988 MHz qui cadence le 68030 et le VIDEL ([B] schéma
Falcon030 rév. A, f. 1 et 3 : `32MHZ` → `CLK32` du COMBEL et `VID32MHZ` du VIDEL ; quartz du MFP
dans la liste des pièces du Service Guide), si bien qu'elle change à chaque lancement.

Balayage : un lanceur (`Mshrink`, k × `Vsync`, `Pexec` d'`OBNOXI.PRG`) décale le départ de
k trames, soit ~0,53 période du passage par 01 par trame. La proportion attendue d'une phase uniforme est
(26,11 − 21) / 26,11 = 19,6 %. « Remise fiea » désigne la remise du cache de données selon le tableau fiea du
68030, entrée après le premier balayage ([archive du CHANGELOG 0.7](archive/CHANGELOG_0.7.md), 2026-12-05).

| Binaire et méthode | Figés | Détail |
|---|---|---|
| Avant la remise fiea, avec le journal temporaire des écritures du MFP ; k = 0 à 47, captures à 9 000 trames | **9 sur 48 (18,8 %)** | tous ceux où le passage tombait plus de 21 cycles après l'écriture de TDDR (le plus grand reste sain : 20,5 cycles ; le plus petit fatal : 21,2) |
| Final `4205f510`, sans journal, lanceur du banc ; k = 0 à 47, issue lue à 3 600 trames | **10 sur 48 (20,8 %)** | k = 3, 17, 23, 30, 31, 37, 38, 39, 45 et 46 ; la remise fiea a déplacé la phase d'une fraction de cycle (k = 14 et 19, fatals de justesse avant, passent ; 17, 23, 38, 39 et 46 se figent) |
| Avant le décompte engagé à l'arrêt ; balayage sans lanceur, k = 0 à 47 et 8 graines `--mfp-phase-seed`, issue à 3 600 | **15 sur 56 (26,8 %)** | |
| Après le décompte engagé à l'arrêt, même balayage | **6 sur 56 (10,7 %)** | k = 17, 23, 37, 38, 45, 46, aucune graine |

La démo réinstalle son mixeur deux fois de plus (vers 2 440 et
5 300 trames) ; la deuxième court la même course (TDDR y est restauré avec la valeur relue,
le compteur vivant), sans échec dans l'échantillon du premier balayage.

La trace datée
confirme les deux issues : sans lanceur, l'interruption du vecteur `$44` tombe 664 cycles
après l'`ori.b` (compteur à 1), en pleine initialisation (`$1FE42` passé, `$1FE68` pas
encore) ; avec k = 3, 1 303 cycles après (compteur à 2) ; avec k = 0 et 10, elles se
suivent à 160 580 cycles (20 ms, compteur rechargé à 246). Le lancement direct, figé avec la
graine de phase par défaut, passe avec 3 graines `--mfp-phase-seed` sur 8 (27, 45, 63) :
une fraction de cycle du MFP suffit à changer l'issue.

Ce n'est donc pas une durée fausse du modèle qui place NeoST dans la fenêtre : aucun choix
de la période du Timer D (exacte, [B] quartz et prescaler), de la VBL ou du démarrage du
programme ne ferait disparaître la fenêtre, qui ne dépend que de la durée de l'`andi.b`
face à 3,26 µs. Le readme de la démo signale des blocages et les
attribue surtout au disque dur (« There are still some falcons where the demo won't run
correctly. We don't know why, but mostly this is the fault of the harddisk-controller or the
harddisk itself ») : il ne témoigne donc pas de cette course ; aucun témoignage chiffré trouvé
(pouet prod 17786, 39 commentaires, relus le 2026-12-05 ; demozoo 55797 ; atari-forum
inaccessible au robot ; absent de la table de compatibilité d'Hatari).

**Pistes examinées pour la sauver (2026-12-05).**

- Le chemin fatal l'est bien : le gestionnaire `$1FB6A` repasse en IPL 3 et appelle le mixeur,
  qui recharge sa taille de bloc depuis `$22BA0`, que l'initialisation interrompue n'a pas
  posé. Le 984 que rend le DSP est une constante de son programme (`r7 − r6` = `$2BD8 − $2800`
  au premier mot hôte, trace `NEOST_DSP_TRACE`) : aucun minutage du DSP ne rendrait 0.
- Hatari @ `36a8acf0` (rustine Timer D éteinte : `bPatchTimerD = false`, `configuration.c:847`,
  pas « activée par défaut ») passe le cas fatal grâce à sa règle d'arrêt : trace « stopping
  timer while data reg between 1 and 0 : forcing data to 246 » à `pc=$1FB0A`, puis la démo
  tourne (bulles, fil de fer, rayons). Rétablie chez NeoST (essai), elle sauve 56 phases sur
  56 — mais elle casse [ST Connexion](#punish-your-machine--st-connexion-sauve-le-mfp-par-impulsions-de-timer-a-2026-12-05) : refusée.
- Le décompte engagé à l'arrêt ([D] RTL MiSTery, [même étude](#punish-your-machine--st-connexion-sauve-le-mfp-par-impulsions-de-timer-a-2026-12-05)) ferme une partie de la
  fenêtre : deux fronts sauvent désormais (le basculement du prescaler une horloge avant le
  passage par 01, et le passage), la part fatale devient (7 − g)/8 pour un écart de g horloges
  des timers. Balayage : 15 figés sur 56 avant, 6 après (tableau ci-dessus). Pas zéro : le lanceur
  du banc reste.
- Durée des accès au MFP du Falcon : [B] schéma rév. A f. 2 et 3 (MFP U31 sur CLK4 du COMBEL),
  [B] Service Guide C303062-001 § 2.1.5.4 et § 2.1.8.2, [D] listings des GAL U63/U68
  reconstruits par R. Czuba, 1997 (`F030_GALs_Czuba.zip`, SHA-256 `bead7487…`) : DSACK1 est le DTACK
  du MFP validé par AS retardé de deux fronts, sans registre ; un accès dure donc max(4
  horloges, DTACK), ~5 à 12 horloges selon la phase de CLK4, et non 4 + 500 ns (12). L'écart
  entre les deux écritures tomberait vers 1,8 à 2,6 µs (4,5 à 6,3 horloges des timers, sur la
  grille de 250 ns de CLK4) : la part fatale serait de 9 à 31 % avec la correction, de 21 à
  44 % sans. Cela n'aide pas la démo ; non appliqué (changement du minutage de tout le
  Falcon, chiffrage dans `Cpu68k.cpp`). Seule une fenêtre de 7 horloges des timers (2,85 µs)
  ou plus la fermerait.
- Restent ouverts : la fiche MK68901 dit qu'écrire TxDR pendant que le compteur vaut 01 charge
  une valeur **indéterminée** (MK68901, SGS-Thomson, déc. 1988, p. 10/33) ; la démo le fait dans la moitié des phases. Un vrai
  Falcon qui ne se fige jamais désignerait ce point, ou la latence du prescaler au départ en /200,
  que rien ne date pour un départ après un arrêt à 01. Suivi : TODO, « Obnoxious : TxDR écrit pendant
  que le compteur vaut 01 ».

Recette du banc (`tools/run_falcon_demos.py`, `launch_vbls=10`) : le lanceur attend 10 VBL,
phase saine au centre de la fenêtre (passage 14,3 cycles après TDDR à la première
installation, 11,5 à la deuxième, relevés avant la remise fiea ; même issue avec
`--mfp-phase-seed` 0, 21, 42 et 63, et sur le binaire final avec 0, 9, 18 … 63). Toute
retouche du temps du 68030 avant l'installation déplace cette phase : une empreinte
d'Obnoxious qui tombe sur le noir 320 × 100 se tranche par un nouveau balayage, pas par un
réenregistrement.
Empreintes à 3 600 (bulles), 4 800 (transition) et 6 000 (rayons) ; la trame 2 400 (noir
de transition 320 × 100) n'est plus jugée. Tranché sur le fer par : la démo relancée une
vingtaine de fois à froid sur un Falcon (une sur dix environ doit se figer au même endroit,
en noir juste après l'écran 800 × 240 du début), ou la durée d'un `andi.b` sur le MFP mesurée
à l'analyseur logique.

### Sonolumineszenz et Electric Night : VBL du VIDEL datée de VSS (2026-12-09, précisé le 2026-12-30)

État actuel (2026-12-30) : la VBL part de VSS et non de VBB, et la base est prise à la première rafale de la trame
([netlist du COMBEL](COMBEL_NETLIST.md#base-vidéo-et-interruptions) ; modèle : [VIDEL](FALCON_BRINGUP.md#videl)). Avec la
recette ci-dessous, `etos512us.img` : Sonolumineszenz avance de
1 pixel sur chacune des 791 trames du titre, sans saut ; Electric Night garde 200 changements et 0 trame isolée sur 600.
Le premier correctif, du 2026-12-09, datait la VBL de VBB ; il est décrit ci-dessous avec ses mesures et ses sources.
NeoST la donnait à VBB du 2026-12-09 au 2026-12-30, 3 lignes trop tôt en RGB et 11 en VGA. Avant, la VBL tombait 64 cycles
après le rechargement : la base attendait une trame de plus que le défilement fin.

Signalé par l'auteur dans le GUI (Falcon030 16 MHz, 4 Mio, RGB, EmuTOS 512 Ko, disque
GEMDOS hôte) : le titre « SONOLUMINESZENZ » qui suit le logo Avena défile par saccades ;
dans Electric Night, les objets 3D scintillent et les remerciements montrent le haut d'un
mot en double, coupé net.

Recette (`etos512us.img`, `--machine falcon --mem 4m --monitor rgb --no-disk --gemdos DIR
--gemdos-ro`) : Sonolumineszenz `--auto 'C:\SL1_2.PRG' --keys-at 2000 " " --key-hold 10`,
titre aux trames 6 646-7 440 ; Electric Night `--auto 'C:\ELECTRIC.PRG'`, remerciements à
11 500-12 100. Captures `--shot-every 1`.

Mesures avant le correctif :

- Sonolumineszenz : décalage horizontal de l'image d'une trame à l'autre (corrélation du
  profil des colonnes) : +1 pixel par trame, sauf un saut de −15 puis +17 toutes les
  16 trames (50 sur 799). La VBL (`$17EB74`, appelée par `$1B6E6`) écrit `$FF8201/03/0D`
  (base + compteur / 16 × 16), puis `$FF820E` (LOF `$178`, ou `$180` sans défilement) et
  `$FF8264` (compteur modulo 16). NeoST relisait la base au début de la trame, 64 cycles avant
  la VBL, et latchait défilement et LOF à chaque ligne : au passage de 15 à 0, l'image
  prenait le défilement 0 avec l'ancienne base. Hatari `36a8acf0` (même recette, `--harddrive`,
  Espace par `--cmd-fifo`) : 2 pixels par trame dans son image doublée, sans aucun saut
  (300 trames sur 300).
- Electric Night : la VBL (`$193BA`) pose la base `$70310` par `move.l` en `$FF8200` et
  `$FF820D`, puis la boucle principale efface et redessine l'autre tampon. La démo produit une
  image toutes les trois trames : sur 600 trames, 400 changements d'image et 199 trames
  isolées (différentes de la précédente et de la suivante), soit une image sur trois prise
  dans le tampon en cours de dessin. C'est le « D-Bug » ou « EXA » en double, coupé net.
  Mêmes chiffres sur les scènes 3D (tunnel et polyèdre, trames 4 000-4 300 ; points sur fond
  bleu, 6 000-6 300) : 200 changements et 99 ou 100 trames isolées sur 300. Hatari
  `36a8acf0` (`--harddrive`, `--auto`, AVI image par image) : aucune trame isolée sur 300 dans
  chacune des trois scènes (4 100, 6 100, 11 300 de son déroulé), une image toutes les deux
  trames.

Cause et premier correctif (2026-12-09, VBL à VBB, remplacé par VSS le 2026-12-30) : NeoST donnait la VBL du
Falcon comme celle du ST, au début de la trame, après le
rechargement du compteur vidéo. [D] Falcon_MiSTer `rtl/falcon/falcon_videl.sv` @ `03d7ec28`
la donne une fois par champ « at the first line start with VFC >= VBB » (l. 97-98, 778), au
repli seulement si le champ n'atteint pas VBB (l. 767), et latche la base au repli du compteur
vertical (l. 119, 906-908). [B] La spécification Falcon de 1992 (« FALCON », 26 août 1992,
`Falcon_Specification_1992-08-26.html`, SHA-256 94dfa6e5…, § 4.2 « Video RAM ») charge la base dans
le compteur « at the beginning of each frame ». [C] Les deux démos écrivent dans la VBL des
registres qui doivent valoir ensemble pour l'image suivante. Correctif : `Videl::vblAtLine`,
`Machine::onHbl` (VBL au début de la première ligne où `ligne × 2 × doublage ≥ VBB`) et
`Machine::scheduleFrameEvents` (VBL au début de la trame seulement si le champ précédent ne
l'a pas donnée, ou si VBB = 0) ; état `vblDone_`, format v91. TOS RGB 50 Hz (VBB `$265`) :
ligne 307 sur 313 ; Sonolumineszenz (VBB `$211`) : ligne 265.

Après ce premier correctif : Sonolumineszenz +1 pixel par trame sur 798 des 799 trames ; Electric Night 200
changements d'image et 0 trame isolée sur 600 (remerciements), 100 et 0 sur 300 (scènes 3D). Écritures de la base d'Electric Night aux
lignes 306-311 de la trame 600 à la trame 14 000, toujours avant le repli (313).

État du 2026-12-09, avant le passage à VSS (la mesure du 2026-12-30 ne relève plus de saut sur les 791 trames du
titre) : à la trame 7 285 de Sonolumineszenz, une image saute de 128 pixels. Ce n'est
plus la VBL mais sa durée de service : la routine du Timer A (musique, échanges avec le DSP
par le port hôte, `$1BD10`, passée à IPL 5) retarde chaque VBL de 0 à 47 lignes selon sa
phase ; cette fois-là, `$FF8201/03` partent aux cycles 160 237-160 251 de la trame (160 256) et
`$FF820D` au cycle 6 de la suivante : le VIDEL relit `$1D1400` au lieu de `$1D1480`, l'octet
bas venant d'être remis à 0 par l'écriture de `$FF8203`.
Sur le fer, la marge est de 48 lignes (VBB à 265, repli à 313). Tranché par : la durée de
cette routine mesurée sur un Falcon (dépend du DSP et du port hôte), ou une capture du titre.

Reste ouvert, hors de ce correctif : Electric Night compose une image toutes les trois trames
sous NeoST, toutes les deux sous Hatari. Non tranché : vitesse du 68030 ou du DSP de l'un ou
de l'autre ; tranché par le nombre d'images par seconde mesuré sur un Falcon. Suivi : TODO, « Electric Night :
une image toutes les trois trames, deux sous Hatari ».

## TOS 4.04 sans horloge : attente du bit UIP et reset par le pilote du curseur

Défaut corrigé par l'horloge DS1287 ([FALCON_BRINGUP § NVRAM et DS1287](FALCON_BRINGUP.md#nvram-et-ds1287)).

Avant l’implémentation de l’horloge, TOS 4.04
attendait à `$E01FF2–$E01FFE` que le bit UIP du registre A retombe.
Pendant cette attente, une interruption vidéo appelait le pilote du
curseur via le pointeur encore nul à `$3F28`. Le gestionnaire à
`$E0398C` ramenait la machine au reset. Avec la RTC, TOS sort de la boucle
et initialise ce pointeur à `$4D98`.

## NetBSD sur Falcon : ramdisk à un secteur par tour (2026-12-05)

Résumé, réserve sur un vrai Falcon (avec ce qui la trancherait) et sonde de l’esclave IDE absent :
[FALCON_BRINGUP § Systèmes et pilotes réels](FALCON_BRINGUP.md#systèmes-et-pilotes-réels). Trace et décompte :

- **NetBSD 11.1/atari**, noyau FALCON par `loadbsd.ttp` sous EmuTOS : le ramdisk de sysinst se charge depuis A: à un
  secteur par tour (200 ms), parce que le pilote lit un secteur par commande et relance READ SECTOR trop tard pour l’ID
  suivant. Mesuré le
  2026-12-05 (trace, cycles de 8 MHz) : IRQ du FDC → lecture d’état 8 070 cycles → commande
  2 055 de plus, soit 1,29 ms (1 146 instructions, 18 horloges chacune en moyenne, CACR $3111,
  code en ST-RAM ; 22 HBL de niveau 2, 6 % du temps). Entre la fin des données et l’ID suivant,
  la piste de NeoST met 40 × $4E, 12 × $00, 3 × $A1 et $FE : 56 octets, 0,9 ms en HD, comme le
  formatage de TOS ([C] EmuTOS `bios/floppy.c` @ 4fa0deea, `flopfmt` : 40 octets de GAP4 en HD
  comme en DD) et comme Hatari (`FDC_NextSectorID_FdcCycles_ST`, même enchaînement des états,
  source lue ; l’oracle n’a pas été lancé : sa NVRAM vit sous HOME). Le TT relance en 0,54 ms.

## Pacemaker sur STE : sept pixels de la ligne 268 entre la 0.6.5 et la base du port Moira 6 (2026-11-28)

Relevé pendant le port de la 0.7.0 ([bilan](MIGRATION_MOIRA_070.md#verdict-du-comparatif-avec-le-parent)), parcours
`pacemaker_ste`.

Le témoin de la trame 12 000 reproduit le générique de la démo Paradox sur
le tag 0.6.5 (empreinte RGB `1beba5d3…`). Entre ce tag et la base du
portage, sept pixels noirs ont pris une couleur sur la ligne 268, entre
les colonnes 54 et 88 du tampon 416 × 276. Le texte de remerciements et le
motif bleu sont visibles dans les deux captures. La base et Moira 6 rendent
la même image (`e55c6530…`) ainsi que les trois scènes précédentes.
Hatari montre les quatre mêmes images, au pixel près, huit trames plus tard.
Les 1 200 empreintes machine/CPU concordent entre les deux cœurs. Le manifeste
du replay conserve désormais le témoin du parent. La comparaison caractérise
une évolution vidéo antérieure au port, sans mesure de cette scène sur STE réel.

## ACIA 6850 : RDRF après overrun, une fiche mal lue qui bloquait cinq jeux (2026-11-04, réglé le 2026-12-26)

Les deux règles tirées de ce cas : [Règle : fiche contre logiciel réel](REFERENCE_LADDER.md#règle--fiche-contre-logiciel-réel).
Résultat matériel : [IMPLEMENTED § Clavier, souris, joystick (ACIA 6850 / IKBD HD6301)](IMPLEMENTED.md#clavier-souris-joystick-acia-6850--ikbd-hd6301),
« Overrun récepteur » ; écart avec Hatari : [HATARI_DIVERGENCES](HATARI_DIVERGENCES.md), « Overrun du 6850 (clavier et
MIDI) ».

MC6850 § Receiver Overrun p. 8-9 : « The RDRF bit remains set until the Overrun is reset ». Appliqué à la lettre (essai
du 2026-11-04), Enchanted Land, Lemmings, Dynamite Dux, Lethal Xcess et Magic Pockets restent bloqués sur leurs premiers
écrans. Ces programmes tournent sur la machine réelle : ou la phrase ne dit pas ce qu'elle semble dire, ou leur overrun
n'y arrive pas à ce moment.

**Réglé le 2026-12-26** : la phrase était mal lue. La fig. 14 du HD6850 (Hitachi, Data Book U70, 1985, p. 514) montre
que le bit RDRF *lu* est le RDRF interne OU OVRN, et que la lecture de RDR suffit à effacer OVRN. L'essai de novembre
tenait RDRF jusqu'à SR puis RDR. Avec le montage d'Hitachi, les 38 démarrages et parties enregistrés passent. **Une
fiche qui bloque les jeux peut être juste et mal comprise : en chercher une autre édition avant de la déclarer
fausse.** Même cas d'une fiche contredite sur le WD1772, `$D8` et Super Hang-On (`src/io/Fdc.cpp`).

## STinG : premier run en échec DNS, non reproduit (2026-11-04)

P3, [F], retiré du TODO § 6 : rien à faire tant que l'échec ne revient pas. `err -17` au tout premier `--slirp` du
2026-11-04, puis 4 succès d'affilée, alors que le `--slirp-selftest` en ligne passait juste après. Le filtre de l'hôte
reste la piste la plus simple, sans preuve. À regarder si l'échec revient, avec `NEOST_SLIRP_TRACE=1`, qui trace
désormais le DNS (RCODE, délai) et les SYN/RST d'un vrai STinG. Essayé le 2026-11-12 sur quatre premiers runs : non
reproduit (581 ms à froid). `err -17` = toute réponse DNS inutilisable, REFUSED compris.

## Conseils de compatibilité affichés dans Floppies

Chaque conseil décrit une édition précise et le résultat des essais. NeoST
associe les entrées au nom, à la taille et au CRC-32 de l'image. Le montage
seul garde la configuration active. Le redémarrage avec le profil testé
applique les réglages indiqués et démarre avec la disquette dans le lecteur A.

La liste des éditions, de leurs configurations et des profils testés est la table `floppyProfiles` de
`src/gui/MediaPages.cpp`, associée par nom, taille et CRC-32. Ce que le code ne dit pas :

- **Closure, Sync** (1 Mo minimum) :
  [Journal d'enquête](CLOSURE_CHANTIER.md#closure--1-mo-requis-hatari-non-déterministe).
- **Bolo, édition EMT** : le jeu utilise des graphismes conçus pour la haute résolution ; des éditions disposent
  aussi d'un mode couleur. Monochrome 640 × 400 conseillé. La partie n'a pas été vérifiée sur l'image EMT.
  [Comparaison des modes](https://www.mobygames.com/game/13151/bolo/screenshots/atari-st/620321/)
- **Cubase Lite, `cubase_lite.st`** : sous EmuTOS 192 FR, plantage MROS ; sous TOS 1.04 FR en couleur, boîte de
  choix du pilote d'écran. Voir [Cubase Lite (MROS 2.15)](#cubase-lite-mros-215).
- **Operation Wolf, Barbarian II** : rangées du tableau de tête.
- **The Secret of Monkey Island, Automation 483A** : section suivante.

## Monkey Island, Automation 483A : double faute de bus sur STE, comme Hatari

Sur STE, TOS 1.62 UK : double faute de bus après Espace dans `M_LOADER.TOS`. Sur ST, TOS 1.04 UK, 1 Mo, l'intro
passe et Entrée conduit à l'écran de protection. SHA-256 de `A_483_A.ST` :
`b3d238cb0b9f613c3677e1efca765ea4bcee9d5c65820a6db462e63c16106ee4`.
Un démarrage direct de `M_LOADER.TOS` depuis une copie de la disquette (menu
`AUTO` désactivé) reproduit l'arrêt après Espace dans NeoST `43c5f3dd` et dans
Hatari `36a8acf0`. La dernière écriture faute à `$FEFFFE` sur le bus 24 bits.
NeoST indique le PC de début d'instruction `$E09608`, Hatari `$E0960C`. Les
essais comparent les deux profils complets. La cause n'a pas été isolée entre
le modèle STE et la version du TOS, et le comportement sur le fer reste à
vérifier.
Reste ouvert : TODO, « Monkey Island Automation 483A : double faute de bus sur STE sous TOS 1.62 ».
