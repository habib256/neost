<!-- Relevé de lecture du 2026-12-12, Steem SSE 4.2.1 @ SVN r1514, NeoST @ 6ace3e47, Hatari @ 36a8acf0. Rédigé par un agent ; seuls les points repris dans docs/STEEM_DIVERGENCES.md ont été vérifiés. -->

# Steem SSE 4.2.1 (SVN r1514) contre NeoST et Hatari : MFP, interruptions, 68000, blitter

Lecture seule, 2026-12-12. NeoST @ `6ace3e47`, Hatari @ `36a8acf0`, MiSTery @ `a00deb5`, gstmcu @ sous-module de MiSTery.
Chemins Steem relatifs à `src/steem/`. Rien n'a été compilé ni exécuté ; les durées totales sont calculées à la main
d'après le code. **[lu]** = dans la source ; **[déduit]** = mon calcul ou mon interprétation.
Steem compte en 1/4 de cycle dans ses versions 64 bits (`TICKS8` = 4, `headers/conditions.h:549`) ; les valeurs sont
ramenées ici en cycles de 8 MHz. Les réglages cités sont les valeurs par défaut (`options.cpp:158-191`).

## 1. YM2149 : `MOVEM` vers `$FF8800`, attentes manquantes dans NeoST

- NeoST [lu] : 4 cycles au premier accès de l'instruction, rien ensuite. `src/core/Cpu68k.cpp:2405-2413` : « le cas
  movem +4 cyc tous les 4 accès est omis : aucun logiciel réel n'accède au PSG via movem ». Même phrase dans
  `Cpu68k.hpp:185-188` et `docs/HATARI_MAPPING.md:223` (« impact RÉFUTÉ »).
- Hatari [lu] : 4 cycles, puis 4 de plus au 5e, 9e, 13e… accès d'un MOVEM (`psg.c:477-503`). [A] rapporté, `psg.c:124-150`,
  « verified wait states » et `psg.c:475` « measured on real STF » : `movem.l d1-d3,(a1) ; 40 32+4+4`,
  `movem.l d0-d7,(a1) ; 88 72+4+4+4+4`.
- Steem [lu] : 1 cycle par accès, arrondi ensuite par le créneau RAM. `iow.cpp:688`, `ior.cpp:437` :
  « GLUE delays DTACK by one cycle (often rounded up) ». Aucune mesure citée.
- [déduit] Les deux modèles donnent les totaux de la table d'Hatari quand le code est en RAM. Steem et Hatari s'accordent
  contre NeoST.
- **La prémisse de NeoST est fausse** [lu, recherche d'octets dans `disks/`] : le code `48F8 xxxx 8800`
  (`movem.l …,$FFFF8800.w`) est dans 70 des 3 607 fichiers, masque `$07FF` (D0-A2) 109 fois, `$000F` (D0-D3) 57 fois.
  Exemples : Stormlords [cr MCA] décalage 27088 (`4CD4 07FF 48F8 07FF 8800 4E75`), Wings of Death disque 1 décalage 449080,
  Rick Dangerous II [cr Empire], Enchanted Land, The LoSTE Screens. Contexte : MOVEM de lecture, MOVEM d'écriture, RTS.
- Effet [déduit] : masque `$07FF`, 22 accès : Hatari 4 + 5 × 4 = 24 cycles d'attente, NeoST 4, soit 20 cycles de moins par
  passage. Masque `$000F`, 8 accès : 8 contre 4.
- Témoin : ces titres, trace datée de l'instruction ; ou une ROM de test avec la table de `psg.c:139-150`.
- Confiance : haute.

## 2. Timer B en comptage d'événements : TBI échantillonnée par le quartz du MFP

- NeoST et Hatari [lu] : date fixe, fin de DE + 24 cycles, puis 4 cycles vers le CPU. `src/core/Shifter.hpp:513`,
  `src/core/VideoGlue.cpp:87` ; Hatari `includes/video.h:123`, `mfp.c:379`. Aucune gigue.
- Steem [lu] : fin de DE, + 2 (« from HDE to DE »), + décalage de wakestate (« Super Neo », « looks suspect »), + attente du
  5e front à venir de l'horloge des timers, + 2 ; puis + 2 vers l'IRQ. `mfp.cpp:758-763`, `mfp.cpp:850-860`,
  `headers/parameters.h:430-431` : « logically 5 ticks for 4 intervals ».
- [D] indépendant de Steem, MiSTery `atarist/mfp_timer.v:95-102` [lu] : TBI passe dans un registre à décalage cadencé
  par XCLK, impulsion sur `trigger_shift[5:2] == 4'b0011`. Commentaire : « a 4 stage shift register doesn't have enough
  delay for most of the bottom border opening code ». [déduit] Décompte au 5e front, donc le même délai que Steem.
- [B] MC68901 janv. 1984 § 7.8 et MK68901 p. 23 : TAI et TBI actives au moins 4 tCLK, inactives au moins 4 tCLK. Cohérent
  avec un échantillonnage par tCLK ; la fiche ne décrit pas le circuit.
- [déduit] Délai de 4 à 5 périodes, 13,06 à 16,3 cycles, soit une gigue de 3,26 cycles selon la phase des deux quartz.
  Décompte à DE + 17,1..20,3 dans Steem (WS3 ou STE), DE + 24 dans NeoST et Hatari. La gigue est le fait le mieux
  soutenu ; la moyenne absolue dépend aussi du délai vers le CPU, que les trois comptent différemment.
- Rapport avec le TODO : § 3.2 « Jitter des périodes Timer B » (NeoST {512, 516, 508, 520}, Hatari {512, 520, 504}).
  La même logique vaut pour TAI.
- Témoin : Super Hang-On ; Super Neo ; tout retrait de bordure basse par Timer B. Essai direct : compter 1 000 écarts entre
  deux IRQ Timer B au compteur vidéo ; aucune gigue attendue avec le modèle actuel, hors prise d'IRQ.
- Confiance : haute sur le mécanisme, moyenne sur la moyenne de 5 fronts.

## 3. Vecteur MFP choisi trop tôt dans l'IACK

- Steem [lu] : après l'écriture du mot bas du PC, 12 cycles, puis les événements échus sont servis et le vecteur est
  choisi. `mfp.cpp:456-476`. Motif cité, sans mesure : « another higher irq could trigger during IACK (Anomaly Menu) or the
  same irq could trigger again (Final Conflict) ».
- NeoST [lu] : vecteur lu 0 cycle après cette écriture (`iackSyncBefore` rend 0 au niveau 6), puis 12 + 4.
  `src/core/Cpu68k.cpp:1844-1866`, `Mfp::iack` `src/io/Mfp.cpp:1781`.
- Hatari [lu] : même ordre que NeoST, `cpu/newcpu.c:2946-2952`. `CPU_IACK_CYCLES_MFP_CE` 12, « value not measured on real
  STF » (`includes/m68000.h:192`).
- Durée totale identique dans les trois : 16 cycles de l'écriture du PC bas à celle du SR. Seule la date du choix diffère.
- [B] MK68901 p. 9 (texte de l'IACK) : « When the common IACK goes low, all parts freeze and prioritize interrupts in
  parallel ». Le gel se fait à la descente d'IACK. [D] `mfp.v:143,455-460` : vecteur figé au premier front d'horloge de
  4 MHz après IACK.
- [déduit] IACK descend avec AS, après les 4 cycles internes qui suivent l'empilement (Moira d'origine : `SYNC(4)` avant la
  lecture du vecteur). La bonne date est donc vers + 5 à + 8 : après NeoST, avant Steem. Une IRQ plus prioritaire
  échue dans cet intervalle change le vecteur sur la puce, pas dans NeoST.
- Correctif possible : rendre 4 ou 6 dans `iackSyncBefore` et 8 ou 6 dans `iackSyncAfter`, total inchangé.
- Témoin : Anomaly Menu, Final Conflict. Essai : Timer A et Timer D décalés d'un cycle à la fois, relever le vecteur servi.
- Confiance : haute sur le sens, moyenne sur la valeur. La latence totale reste à mesurer (`docs/MFP_IACK_MEASUREMENT.md`).

## 4. Lecture de TxDR : le sens de l'écart est établi

- NeoST [lu] : 4 cycles d'attente facturés, puis lecture à l'horloge courante, soit début d'accès + 6.
  `src/core/Bus.cpp:1469-1472`, `src/io/Mfp.cpp:1062`. `mfp_poll` concorde avec Hatari.
- Steem [lu] : compteur calculé 2 cycles avant la fin des 4 cycles normaux, soit début + 2 ; l'attente de 4 vient après.
  `ior.cpp:898-920`, `headers/parameters.h:410-427` (il y cite la fiche et MiSTery).
- [B] MC68901 § 5.2.1 p. 5-5 : valeur « captured on the last low-to-high transition of the DS pin ». [D]
  `mfp_timer.v:84-90` la lit comme la remontée de DS du cycle **précédent**. [déduit] Soit vers début - 1, si ce cycle
  utilisait LDS.
- Conclusion [déduit] : NeoST lit trop tard, de 4 cycles contre Steem et d'environ 7 contre la lecture de MiSTery. Le TODO
  § 3.2 disait « de sens non établi » : le sens l'est par deux modèles et la fiche, la valeur reste ouverte.
- Témoin : `mfp_poll` (deviendrait différent d'Hatari) ; un relevé de TADR en boucle sur machine, /4.
- Confiance : moyenne à haute.

## 5. Prescaler changé timer en marche

- NeoST et Hatari [lu] : période entière relancée. `src/io/Mfp.cpp:892-897, 903-…, 1148` ; sonde
  `mfp.prescaler_change_running`. Hatari `mfp.c:1388-1449`.
- Steem [lu] : le compteur vivant est relu et le résidu du prescaler est déduit du premier délai. `mfp.cpp:151-176` :
  « precise_cycles0-=prescale_count; // we count it here now ».
- [D] `mfp_timer.v:148-157` [lu] : le compteur du prescaler continue ; il bascule en atteignant la nouvelle valeur, ou à
  199. Commentaire tiré de la fiche.
- [B] MC68901 § 5.1.1 p. 5-1 : premier délai de 1 à 200 cycles d'horloge. La période entière de NeoST sort de cette
  borne dès que donnée × prescaler dépasse 200.
- [déduit] Steem et MiSTery s'accordent sur « compteur et résidu gardés », contre NeoST et Hatari ; la règle exacte
  diffère. Celle de MiSTery est la seule qui explique la borne de 200.
- Témoin : aucun titre cité. Essai : TACR 1 → 7 sans arrêt, IPRA relue en boucle.
- Confiance : moyenne à haute ; effet logiciel inconnu.

## 6. Accès du blitter : attentes de DTACK et bus error

- Steem [lu] : un accès du blitter à une adresse fautive coûte 70 cycles d'attente de plus. `blitter.cpp:498-503, 547-552` :
  « no crash, just delay, blitter takes BERR as DTACK ». Les attentes du YM, du MFP, des ACIA et du Shifter
  s'appliquent aussi, car ses accès passent par `io_read` et `io_write`.
- NeoST [lu] : 4 cycles quoi qu'il arrive. `src/core/Blitter.cpp:152-176` : « une zone fautive coûte le même temps de bus
  qu'une lecture normale » ; MFP exclu et marqué [F], `src/core/Bus.cpp:1464-1470, 1481`. Hatari : idem (`blitter.c:501-530`).
- [D] `stBlitter.sv:332-349` (J. Cwik) [lu] : la machine de bus reste en S4 tant que ni DTACK ni BERR ne sont vus
  (`busEnd = !rBerr | !rDtack | !busOe`). [D] `gstmcu.v:326-332` : le compteur de BERR suit AS, sans regarder le maître.
- [déduit] Sur STE, deux RTL et Steem disent qu'un accès fautif du blitter dure environ 66 cycles et qu'un accès au MFP en
  dure 8. Cela répond par le modèle à la question [F] de `Bus.cpp:1466`.
- Valeur lue en zone fautive : `$FFFF` dans Steem (`blitter.cpp:427`), `$0000` dans NeoST et Hatari. Non tranché.
- Alignement RAM : Steem aligne chaque accès du blitter sur le créneau de 4 cycles (`cpu.cpp:956-975`), NeoST non
  (`src/core/Shifter.cpp:1181-1184`) ; écart possible de 2 cycles sur les dates si le blit part en phase 2 (après MULU).
- Témoin : un blit vers `$FFFA01` et un blit sur une adresse sans RAM, mesurés au Timer A. Aucun titre connu.
- Confiance : haute sur le mécanisme, faible sur l'intérêt pour un titre.

## 7. Tranche du blitter sous EXG : Steem rend la valeur réglable

- Steem [lu] : la reprise part 2 ou 4 cycles après le 64e accès du CPU ; défaut 4. `headers/parameters.h:43-51` :
  « should be 2 or 4 ». `options_create.cpp:241` : « considered as HW difference and not WU ».
- [déduit] À 4, une boucle d'EXG donne 63 accès, comme Hatari ; à 2, elle en donne 64, comme NeoST et le RTL
  (`src/core/Blitter.cpp:32-43`). Accès immédiat : 63 partout. Quatre cycles internes ou plus : 64 partout.
- Aucune mesure citée. C'est la première source qui dise que les deux valeurs existent selon la machine. À rapprocher du
  test d'ijor (t=40138 p=412763) : `$003F` sur SGS-Thomson, `$0040` sur National et IST.
- **Relevé de Cyprian, TODO § 3.3** (65 accès sur STE, 66 sur Mega STE, dont 63 de données) [déduit] : 63 accès + prise +
  restitution = 65 ; la prise du Mega STE dure un accès de plus = 66. C'est ce que donnent NeoST (`arbIn` 4 ou 8,
  `kArbOut` 4, `Blitter.cpp:44, 401`) et Hatari. L'item semble clos, sous réserve de lire le fil.
- Mega STE : prise de 6 cycles dans Steem (« goes through PAL U002 and U011 -> more delay », « or 4+4? »,
  `blitter.cpp:127-130`), 8 dans NeoST et Hatari ; après alignement RAM l'écart disparaît le plus souvent.
- Confiance : haute sur la lecture, faible sur la réalité matérielle des deux valeurs.

## 8. STOP qui efface S : PC empilé

- Steem [lu] : `cpu_op.cpp:3031-3110` : « Privilege is constantly checked and PC on the stack will be different if the
  exception triggers after the first iteration (Audio Sculpture) ». PC empilé = STOP + 4 [déduit de `cpu.cpp:1878-1890`].
- Hatari [lu] : `m68k_resumestopped` avance le PC de 4 avant l'empilement (`cpu/newcpu.c:3871, 9293-9303`) : STOP + 4.
  Notes de version : « Audio Sculpture 1.3 and 1.5 beta (timer B in mono mode, bit S=0 in STOP, IKBD) ».
- NeoST [lu, calcul] : `execStop` porte le PC à STOP + 6 (`MoiraExec_cpp.h:5543, 5555`) ; la branche STOPPED retire 2
  (`Moira.cpp`, « Initiate a privilege exception if the supervisor bit is cleared ») et `execException(PRIVILEGE)` empile
  PC - 2, soit **STOP + 2**.
- Steem et Hatari s'accordent contre NeoST. Le retrait de 2 est dans le Moira d'origine : il peut venir d'un relevé sur
  Amiga, à chercher avant de corriger.
- La garde [CPU1] de `HATARI_DIVERGENCES.md` § 12 (« Motifs exotiques ») a donc un titre réel : Audio Sculpture.
- Témoin : Audio Sculpture 1.3 et 1.5 bêta ; ou `stop #$0000` avec un gestionnaire de privilège qui relève le PC. Le banc
  fx68k peut trancher.
- Confiance : haute sur la divergence, non tranchée sur le bon côté.

## 9. Bus error : 4 cycles de plus dans Steem

- Steem [lu] : accès de 4 cycles, 70 d'attente, 4 internes, puis la trame. `cpu.cpp:1497-1507` : « 64 cycles + 4 see error +
  2 internal CPU propagation? », « timing on STE (BUSERRT1.TOS) ». Ce dernier commentaire est un [A] rapporté : calage sur un
  STE avec un programme nommé ; le chiffre lu sur la machine n'est pas donné.
- NeoST [lu] : 2 cycles d'accès, 60 d'attente (`src/core/Cpu68k.cpp:35, 745`), 12 (`MoiraExceptions_cpp.h`, `execBusError`).
  Hatari : aucune attente de chien de garde (déjà tranché contre lui, § 7 des divergences).
- [déduit] Du début de l'accès fautif à la première écriture de trame : Steem 78, NeoST 74. Avec fx68k (14 cycles depuis AS
  pour une BERR immédiate, `docs/FX68K_BENCH.md`) et `berr_cnt[6]` au 64e front (`gstmcu.v:326-332`) : 76 à 78.
- Témoin : BUSERRT1.TOS (absent du dépôt). Le banc STE (fx68k + gstmcu) peut trancher tout de suite.
- Confiance : moyenne.

## 10. Interruption parasite (vecteur `$60`)

- Steem [lu] : si l'IRQ a disparu au choix du vecteur, vecteur 24 après 64 + 4 + 2 cycles de bus (« This hasn't been
  tested », `mfp.cpp:497`), puis 4. L'écriture qui annule une IRQ ne fait retomber la ligne à temps qu'une fois sur deux
  (« randomisation for spurious interrupt », `iow.cpp:1743-1745`). Témoins : « SPURIOUS.TOS, and triggers in some demos (have a
  convenient RTE) » (`mfp.cpp:478`).
- NeoST [lu] : vecteur `$60` rendu si plus rien n'est pendant, mais au prix d'un IACK normal, 12 + 4
  (`Cpu68k.cpp:1865, 1928`) ; retombée d'IRQ immédiate (`Mfp.cpp:1683`). Hatari : vecteur 24 aussi ; retombée « need to be
  measured on STF » (`mfp.c:777`).
- [D] `gstmcu.v:326-332` : le compteur de BERR court pendant l'IACK. [B] MC68901 § 2.2.2 : sans requête, pas de DTACK.
  [déduit] L'IACK parasite dure donc environ 66 cycles, pas 16.
- [déduit] Avec la retombée immédiate, NeoST ne produit presque jamais ce cas : SPURIOUS.TOS y montrerait sans doute 0.
- Confiance : haute sur la durée, faible sur la fréquence.

## 11. Quartz du MFP différent sur STE

- Steem [lu] : 2 457 600 Hz sur STF, 2 457 700 Hz sur STE, réglable de 2 457 500 à 2 457 800. `headers/parameters.h:390-394` :
  « we consider many STE have a faster crystal (Japtro) ». CPU : Mega ST 32,04245 MHz, « Some STFs 32.02480 »
  (`parameters.h:62-72`).
- NeoST [lu] : 2 457 600 partout (`src/io/Mfp.cpp`, `setClock`), phase en option. Hatari : idem.
- [déduit] + 41 ppm. La plage de Steem, - 41 à + 81 ppm, est une borne utile pour la graine demandée au TODO § 3.2
  « Tolérance du quartz MFP ». Japtro est un titre, pas une mesure.
- Confiance : moyenne.

## 12. Départ et arrêt des timers, délai vers l'IRQ

- Steem [lu] : départ ramené au front précédent de l'horloge des timers, + 1 cycle (« sync for Froggies menu, problem Audio
  Sculpture can HALT », `parameters.h:398-405`, `mfp.cpp:159-168`) ; arrêt de même (« new theory v412 for Froggies »,
  `mfp.cpp:231-241`) ; fin de comptage → IRQ : 2 cycles (« Cool STE some flicker OK not too much ») et 0,75 cycle de
  stabilisation des IPL (`parameters.h:90, 428`).
- NeoST [lu] : départ au front **suivant** (`Mfp.cpp:1148-1180`), IRQ vue 4 cycles après.
- [déduit] Depuis la fin de l'écriture de TxCR, et au-delà de la durée nominale : Steem + 0,5 à + 3,8 ; NeoST + 2 à + 5,3.
  Même gigue de 3,26, moyenne décalée de 1,5 cycle.
- [B] MC68901 § 7.8, « Start Timer to Interrupt Request Error » : - 2 tCLK à - (4 tCLK + 800 ns), avec erreur = valeur
  indiquée - valeur réelle. La fiche annonce donc + 6,5 à + 19,5 cycles à la broche IRQ : **les trois émulateurs sont en
  dessous**. À ajouter au dossier ; ne pas corriger sans mesure, les bordures hautes sont calées dessus.
- Témoin : Lethal Xcess STE, menu Froggies, Audio Sculpture, MFPFROG.S.
- Confiance : haute sur la lecture, faible sur le bon réglage.

## 13. HBL et VBL : date d'effacement de la requête

- Steem [lu] : requête effacée 10 cycles + attente d'E-clock après l'écriture du PC bas ; un événement échu avant est perdu
  avec elle (« in case hbl is pending again: Monaco GP », « European Demos WS1 C2 », `glue.cpp:527-552`).
- NeoST [lu] : effacée juste après l'attente d'E-clock, puis 14 (`Cpu68k.cpp:1844-1863, 1943`). Hatari : idem.
- [D] `gstmcu.v:154, 319-322` : `hclrb` tient la bascule à zéro pendant tout le cycle d'IACK.
- Durée totale identique (14 + 0 à 8). L'écart ne compte que si un HSYNC tombe dans ces 10 cycles.
- Confiance : moyenne ; le banc STE donne déjà 256/256 sur la HBL, risque faible.

## 14. Retard de TAI par le 74LS164

- Steem [lu] : aucun retard ; le front compte aussitôt (`mmu.cpp:445-456`). Aucune mention du 74LS164 dans les sources lues.
- Hatari [lu] : décrit le retard de 32 cycles des STE récents et ne le modélise pas (`dmaSnd.c:498-508`). NeoST : modélisé
  sur TT seulement (`src/core/DmaSound.cpp:99-143`), pas sur STE.
- Steem n'apporte rien sur ce point.

## Écarté : déjà tranché, ou sans apport

- Chien de garde de BERR de 64 cycles, Timer de départ sur l'horloge XTAL, élection par priorité fixe, GPIP3 = BUSY,
  SMUDGE en HOP 0, arrêt dans le dernier intervalle : tranchés dans `HATARI_DIVERGENCES.md` § 1, 7, 8.
- NFSR avec une ligne d'un mot : Steem relit la source et décale deux fois (`blitter.cpp:253-267`), contre NeoST, Hatari et le
  RTL, qui concordent (`fxsr_nfsr_x1` du banc). Steem a tort, grade D contre D.
- `$FF8A3E` : `$0000` dans Steem et le RTL (`stBlitter.sv:146`), `$FF` dans NeoST et Hatari. [D] contre [D], cosmétique.
- Accès du blitter sous `$800` refusé si le CPU est en mode utilisateur (Steem `blitter.cpp:441`) : contredit par
  `stBlitter.sv:813` (FC = 101, toujours superviseur). Steem a tort.
- E-clock : même plage (0 à 8 par pas de 2) et mêmes totaux, IACK comme ACIA. Phase tirée au sort au démarrage à froid dans
  Steem (`cpu.cpp:2028`), 0 dans NeoST et Hatari. Sur `$FFFD00-$FFFDFF`, cycle VPA : déjà dans NeoST (`steVpaVoidWait`).
- STOP : IPL testée avant l'écriture du masque, pas de 4 cycles : accord. TAS sans blitter au milieu : accord.
- Mot d'état de la trame de bus error : Steem pose le bit I/N (`cpu.cpp:1484-1545`, d'après ijor, t=37890 p=387686) ; Moira ne le
  pose que pour les fautes pendant une exception (`AE_SET_CB3`). Cas rare, non approfondi.
- Écritures d'IER, IPR, ISR, IMR, VR : mêmes règles. USART : Steem est un modèle instantané, sans apport.
