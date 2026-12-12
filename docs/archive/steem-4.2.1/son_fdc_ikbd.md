<!-- Relevé de lecture du 2026-12-12, Steem SSE 4.2.1 @ SVN r1514, NeoST @ 6ace3e47, Hatari @ 36a8acf0. Rédigé par un agent ; seuls les points repris dans docs/STEEM_DIVERGENCES.md ont été vérifiés. -->

# Steem SSE 4.2.1 (r1514) ↔ NeoST ↔ Hatari 36a8acf0 — son, disquette, clavier (2026-12-12)

Abréviations : `S:` = steem/src/steem, `N:` = src (NeoST), `H:` = extern/hatari/src.
[LU] = lu dans les sources. [DÉDUIT] = raisonnement. [MESURÉ ICI] = script sur les STX locaux.
Aucun programme n'a été exécuté dans un émulateur : lecture seule.
Steem contient plusieurs moteurs. Son : « legacy » et `SSE_YM2149_LL` (type MAME), décrit ici.
FDC : moteur « natif » à la ligne (ST, MSA, STX, `agenda_fdc_*`) et moteur bas niveau (STW, SCP,
HFE, `TWD1772::OnUpdate`). IKBD : vraie ROM 6301 (`OPTION_C1`) et moteur haut niveau.

# A. CONSTATS UTILES

## A1. ACIA : la lecture de RDR suffit à acquitter l'overrun, et RDRF tient jusque-là
- Steem [LU] S:ior.cpp:962-1000. Première lecture de RDR après une perte : OVRN posé, RDRF GARDÉ,
  IRQ gardée. Deuxième lecture de RDR, sans condition sur SR : RDRF et OVRN effacés ensemble.
  IRQ = RDRF ou OVRN (S:acia.cpp `CheckIrq`).
- NeoST [LU] N:io/Ikbd.cpp:218-233 et N:io/MidiAcia.cpp:60-66 ; Hatari [LU] H:acia.c:850-885 : RDRF
  effacé dès la première lecture ; OVRN effacé seulement si SR a été lu avant.
- Preuve Steem, mot pour mot : « ACIA02.TOS: reading ACIA RDR once after overrun bit is set is enough
  to clear overrun » (ior.cpp) ; doc/SSE/ACIA6850.txt : « Doc says one should read SR then RDR to clear
  overrun condition (and allow transfer of bytes to RDR), but reading RDR once is enough (ACIA02.TOS) ».
  Le document liste « Some tests on real hardware » dans ses sources, sans dire que ACIA02.TOS en est.
  → [A] rapporté PROBABLE, à ne pas inscrire [A] sans le test ou son relevé.
- Intérêt [DÉDUIT] : répond à la question [F] écrite dans Ikbd.cpp (« Tranché par : deux lectures de RDR
  sans SR après un overrun », sonde `ikbd.ovrn_clear_rdr_only`) et offre une autre règle pour l'écart
  ouvert « RDRF tenu jusqu'à l'acquittement de l'overrun ». L'essai du 2026-11-04 exigeait SR PUIS RDR et
  bloquait cinq jeux ; la règle de Steem (RDR seul) respecte « RDRF remains set until the Overrun is
  reset » ([B] MC6850 p. 8-9) et laisse l'IRQ retomber à la 2e lecture.
- Réserve : le gestionnaire lit alors deux fois le même octet. À vérifier sur les cinq jeux.
- Révélateurs : Enchanted Land, Lemmings, Dynamite Dux, Lethal Xcess, Magic Pockets ; menu de Froggies
  (« 2 bytes are ignored due to ACIA OVR, the program reads the 2 remaining bytes », HD6301V1 on ST.txt).
- Confiance : élevée sur le code, moyenne sur le matériel.

## A2. WRITE TRACK : chaque $F5 recharge le CRC, à $CDB4
- Steem [LU] S:fdc.cpp:2719-2729 `TWD1772Crc::Reset` : crc=0xCDB4, appelé à CHAQUE $F5 (cas WD_TYPEIII_WRITE_DATA).
- NeoST [LU] N:io/WrittenTrack.cpp:59 et N:io/Fdc.cpp:1875 : $FFFF au PREMIER $F5 d'une suite, puis
  $A1 ajoutés. Hatari : ne relit pas une piste écrite (H:fdc.c, LOST DATA en .ST).
- Preuve Steem : « Contrary to what the doc states, the CRC Register isn't preset to ones ($FFFF) prior to
  data being shifted through the circuit, but to $CDB4. This happens for each $A1 address mark (read or
  written), so the register value after $A1 is the same no matter how many address marks (Dragonflight) ».
- Calcul refait ici : CRC($FFFF ; A1 A1 A1) = $CDB4 ; avec 4 × A1 = $192A, avec 2 = $968B, avec 1 = $443B.
- Intérêt [DÉDUIT] : c'est exactement la réconciliation qui manquait. La fiche ([B] p. 1-13, 1-15) dit
  « chaque $F5 » ; NeoST l'écarte parce que 3 × $FFFF donnerait un CRC refusé. Avec $CDB4, chaque $F5
  recharge ET les 3 $F5 standard donnent le même CRC qu'aujourd'hui. Seuls les formats à un nombre de
  $F5 différent de 3 changent : avec 4 $F5, NeoST écrit un CRC que sa propre relecture déclare faux.
- Révélateur : formateur à 4+ $F5, puis READ SECTOR ; Dragonflight (Thalion) en protection.
- Confiance : élevée (règle de fiche + cohérence de calcul + titre témoin).

## A3. WRITE TRACK : $F7 alimente le CRC, et l'octet qui suit $F7 est littéral
- Steem [LU] S:fdc.cpp:3684-3745 : les deux octets de CRC écrits sont ajoutés au CRC (résultat 0) ;
  l'octet suivant, même $F5, $F6 ou $F7, est écrit tel quel (`F7_escaping`).
- NeoST [LU] WrittenTrack.cpp:61, Fdc.cpp:1877 : le registre CRC n'est PAS mis à jour par les deux octets,
  et l'octet suivant est interprété normalement.
- Preuve Steem : « The format code $F7 may be used inside an ID field. The CRC bytes are added to the CRC,
  so that this is correct. […] A byte following F7 isn't interpreted as a format byte, it can be considered
  as an escape character, dubious use but complicates emulation (DrCoolZic) ».
- Conséquence [DÉDUIT] : un champ contenant un $F7 au milieu puis un $F7 final sort avec un CRC faux
  dans NeoST, juste dans Steem. La partie « CRC ajouté » découle de la règle de lecture (la puce
  accumule tous les octets relus) ; la partie « échappement » n'a que le témoignage de DrCoolZic.
- Révélateur : protections à ID fabriqué ; test maison `F5 F5 F5 FE 00 00 F7 F7`.
- Confiance : moyenne à élevée (CRC), moyenne (échappement).

## A4. READ TRACK : le premier $A1 d'une synchro ne se relit jamais $A1
- Steem [LU] S:fdc.cpp:3632-3645 : premier A1 d'un groupe rendu $14 (« CAPS-like code produces the $14, it's
  quite intricate ») pour STW et HFE ; le moteur natif (.ST) rend A1 A1 A1.
- NeoST [LU] Fdc.cpp:1891-1898 (readTrackST) et 2594-2600 (STX sans image de piste) : A1 A1 A1.
  Hatari : idem (H:fdc.c:5410-5504, H:floppies/stx.c:1956, 1974).
- [MESURÉ ICI] sur les 21 STX de disks/, images de piste, en principe lues par un vrai WD1772 (outil Pasti $0001 pour
  13 d'entre eux ; $00AF pour 7 et $00CC pour 1, origine de ces huit-là à vérifier) :
  16 623 marques de données, AUCUNE précédée de trois A1 ; 16 624 ID retrouvés dans le dump, 980 avec trois A1 (tous sur Wings of Death,
  où la synchro est vraisemblablement écrite plus longue [DÉDUIT]). Le premier octet vaut $14 le plus souvent
  (derrière $00 : 14 363 DAM), sinon $C2, $E1, $0B, $0A, $05 selon le décalage de bits.
- Défaut annexe de NeoST [LU + MESURÉ] : `stxTrackWithSectorWrites` (Fdc.cpp:2460-2463, lambda `sync`) exige
  trois $A1 consécutifs dans le DUMP pour fusionner un secteur réécrit. Aucune DAM du corpus ne remplit la
  condition : la fusion promise par HATARI_DIVERGENCES (« STX : READ TRACK sur image décodée ») ne peut se
  déclencher sur aucun des 21 disques. Il faut accepter « xx A1 A1 ». Le même motif sert à
  `wdtrack::parseReadback` (STT).
- Révélateurs : copieurs et analyseurs (ProCopy Analyze) ; WRITE SECTOR puis READ TRACK sur un STX.
- Confiance : élevée. C'est le seul constat tranché par des données locales.

## A5. IKBD : souris branchée au port 0 lue comme joystick 0 après $14
- Steem [LU] 3rdparty 6301/ireg.c:340-380 (`dr4_getb`) : sans joystick 0, le quartet bas de DR4 porte les
  lignes XB/XA/YA/YB du compteur en quadrature ; phase de repos tirée au hasard au démarrage
  (6301.c:180-191, « internal mouse state is random: A239/Jumping Jackson, Droid SE WIP »).
- NeoST [LU] Ikbd.cpp:605-621 et `readJoystickState` : joystick 0 = état hôte, donc 0 avec une souris.
  Hatari : idem, aucune trace de ces lignes dans H:ikbd.c.
- Preuve Steem (HD6301V1 on ST.txt) : « This explains the oddity of 'Jumping Jackson Auto239'. The DISABLE
  MOUSE command causes a last reading of the mouse […] which is sent by the 6301 to the CPU as a joystick
  event, because '0' means movement for the joystick. [Note: maybe, this is an interpretation] Without
  emulating that, the game switches to a buggy black screen ». Plus bas : « On the ST, moving the mouse when
  joystick moves were expected would trigger endless movements […] IIRC ».
- Appui [C] : ROM $F160-$F16E et $F681-$F6CC, la ROM lit DR4 sans savoir ce qui est branché.
- Révélateur : Automation 239 (Jumping Jackson) ; tout programme qui envoie $14 avec la souris en place
  doit recevoir un paquet $FE dans 3 phases de repos sur 4 par axe [DÉDUIT de la ROM].
- Confiance : élevée sur le mécanisme, moyenne sur le titre. Effet de bord : directions fantômes au joueur 0,
  comme sur la machine ; phase de repos à fixer pour garder le déterminisme.

## A6. Commande FDC $FF ignorée (Infestation)
- Steem [LU] S:fdc.cpp:2373-2377 : « FDC ignores $FF » // Infestation, avant tout décodage, tous moteurs.
- NeoST [LU] Fdc.cpp:3413-3480 : $FF = type III, WRITE TRACK (h=1, E=1, P=1). Sur un .ST non protégé la piste est
  réellement réécrite (`writeTrackBuffer`, Fdc.cpp:1925) et gardée en `stOverride`. Hatari : WRITE TRACK
  aussi, mais sans effet sur l'image .ST (LOST DATA).
- Preuve : le seul nom du jeu. Aucune mesure ; l'original protégé en écriture rendrait WPRT sur le fer,
  si bien que le contournement de Steem ne décrit pas forcément la puce [DÉDUIT].
- Risque propre à NeoST [DÉDUIT] : avec un dump .ST inscriptible, NeoST est le seul des trois à abîmer la piste.
- Révélateur : Infestation (Psygnosis), NEOST_FDC_DEBUG=1, chercher `cmd=ff`.
- Confiance : élevée sur le code, faible sur la cause matérielle.

## A7. Commande type I remplacée en plein SEEK (Awesome)
- Steem [LU] S:fdc.cpp:266 et 3811-3817 : une type I remplace une type I en cours à TOUT moment, même après le spin-up
  (commentaire « Awesome ») ; pendant le spin-up, toute commande remplace.
- NeoST [LU] Fdc.cpp:3800-3810 et Hatari [LU] H:fdc.c:4650-4670 : remplacement I→I ou II→II, seulement pendant
  préparation et spin-up (`replaceCommandPossible_` retombe en 2768, 2856).
- Preuve : le nom « Awesome » (jeu Psygnosis ou menus du même nom : non précisé) ; « Froggies: ignore $17 on $80 (motor on) / Overdrive: replace $00 (motor
  off) with $13 ». La fiche [B] p. 1-5 dit BUSY levé → rien n'est chargé ; Steem note que les versions
  de la fiche divergent (« should not be loaded » puis « is not loaded ») et que la première est juste.
- Révélateur : Awesome, chargement. Confiance : moyenne.

## A8. Bas de l'enveloppe du YM : pas E1 à E3 trop forts
- Steem [LU] S:psg.cpp:1010-1035 : E1 → L0, E2 → moyenne(L1,L0), E3 → L1, E4 → moyenne(L2,L1).
- NeoST [LU] YM2149.cpp:22-31 et `dacTable` ; Hatari H:sound.c:205-208, 505-543 : E1 → L1, E3 → entre L1 et L2.
- Steem rejoint la fiche [B] YM2149 § 2 Fig. 1 p. 8 (deux pas d'enveloppe par niveau fixe), déjà notée
  « écart non corrigé » dans YM2149.cpp. Aucune mesure citée. Effet vers -50 dB, presque inaudible.
- Révélateur : sonde d'enveloppe lente en forme 8, WAV. Confiance : élevée, portée faible.

## A9. Préchargement et compteur du DMA en écriture
- Steem [LU] S:iow.cpp:485-512, 540-558 ; S:dma.cpp:95-113, 120-155 : en mode écriture, écrire le compteur de secteurs remplit
  AUSSITÔT les deux tampons (32 octets), avant toute commande ; le compteur tombe au 32e bloc de 16 octets.
- NeoST [LU] Fdc.cpp `fifoPull` et Hatari H:fdc.c : rien avant le premier DRQ ; décompte au 33e bloc.
- Steem rejoint MiSTery (dma.v) sur les deux points : second témoin [D] pour les items TODO « Préchargement DMA
  en écriture » et « Compteur DMA en écriture ». Preuve : un usage laser (« the program sees it while the
  printer is in the margin »), condition sur l'opcode avouée « hacky ».
- Observable : $FF8609-0D relu juste après l'écriture du compteur vaut base + 32. Confiance : moyenne.

## A10. Mixage LMC1992 = 00 : trois comportements
- Steem [LU] S:psg.cpp:770-803 : YM à plein niveau, « the -12 dB setting doesn't work (hardware bug) […] Pacemaker
  writes 0 ». Hatari H:dmaSnd.c:557-577, commit 5ebdb9e0 : YM coupé, « Atari's docs are wrong ».
  NeoST DmaSound.cpp `lmcYmFactor` : -12 dB ([B] addendum STE 1989).
- La preuve de Steem ne tient pas [DÉDUIT] : Hatari e9c0416f montre que Pacemaker envoie masque $C1FF / donnée
  $8000, commande INVALIDE d'après la fiche du LMC1992. Steem (S:iow.cpp:862-880) la décode comme mixage 0 parce
  qu'il n'exige pas une suite continue de bits ; NeoST et Hatari l'ignorent.
- Conclusion : ne rien changer. À retenir : deux émulateurs sur deux disent la note d'Atari fausse, mais
  aucun ne donne de mesure. L'item TODO (routage de la feuille 5) garde sa valeur.

## A11. Horloge du YM et du WD1772 sur STE : oscillateur à 8 010 613 Hz
- Steem [LU] S:psg.cpp:904-909, 1078-1082, S:floppy_drive.cpp:262-285 ; parameters.h:160 : YM et WD1772 sur STE_CLOCK8.
  Hatari fait de même (clocks_timings.c). NeoST le fait pour le WD1772 mais garde 250 663 Hz pour le YM.
- Second témoin [D] pour l'item TODO « YM du STE sur SCLK ? ». Aucune mesure citée (« independent quartz »).
  Écart : -2,3 cents. Tranché par le schéma C300780. Confiance : moyenne.

## A12. Type I : délai avant exécution
- Steem [LU] S:fdc.cpp:2874-2884 : 256 cycles si le moteur tourne, « 256 My Socks Are Weapons, Suretrip II ».
- NeoST Fdc.cpp:188 et Hatari H:fdc.c:427 : 90 × 8 = 720 cycles (mesure de tiers sur 520 STF chez Hatari).
- L'[A] rapporté par Hatari prime. Les deux démos restent de bons témoins si le 720 est revu. Confiance : faible.

## A13. Début de READ TRACK décalé au hasard avant la première synchro
- Steem [LU] S:fdc.cpp:869 puis `agenda_fdc_read_track` (STX), S:floppy_disk.cpp `GetMfmData` : décalage de 0 à 4 bits avant le premier A1
  (« War Heli »). NeoST et Hatari : octets fixes. Révélateur : War Heli, protection qui compare deux lectures.
  Le générateur de NeoST étant déterministe, l'ajout est possible. Confiance : moyenne.

## A14. Index ignoré pendant l'écriture d'un CRC
- Steem [LU] S:fdc.cpp:2976 : « ijor: WD1772 ignores IP when writing CRC ». NeoST et Hatari n'en tiennent pas compte
  (Fdc.cpp:3386-3392 coupe un $F7 final). Effet : un octet en fin de piste. Confiance : élevée, portée minime.

## A15. Bogue de la puce DMA de certains STE
- Steem [LU] S:iow.cpp:622-630, option BadDma (valeur par défaut non vérifiée) : deux écritures de registre DMA à 4 cycles
  d'écart avancent l'adresse de 2 octets (« HW bug »). Absent de NeoST et Hatari. Aucune source citée.

# B. CONCORDANCES STEEM + NEOST CONTRE HATARI (déjà tranchées, renfort [D])
- Bruit YM R6 = 0 ≡ 1 (S:psg.cpp:930-950) : « Bruit du YM à R6 = 0 ».
- $FF8921 masqué à 0x83 (S:shifter.cpp:891) : « $FF8921 relu sous le masque 0x83 ».
- Fin de trame du son DMA hors de DE, avant le HBL : S:mmu.cpp:366-377 cite Light.prg et E605 (intro), qui
  donnent deux témoins de plus à « Fin de trame du son DMA sur STE ».
- Compteur son sur 22 bits (S:mmu.cpp:497, `&=0x3FFFFE`).
- Restore : DR ← 0 (S:fdc.cpp « like in CAPSimg ») ; écritures de TR et SR pendant BUSY acceptées (trois d'accord).

# C. DÉJÀ TRANCHÉ OU SANS SUITE
- Tenue du dernier échantillon DMA : Steem tient (S:shifter.cpp `SoundGetLastSample`), avec Hatari et MiSTery.
- $D8 non effaçable par la seule commande suivante, $D4 à chaque index : accord des trois à l'usage.
- Retenue des bits 7 de $FF860B/0D sur ST (ijor, S:iow.cpp:575-607) : déjà dans « Concordant » (§ 3).
- Microwire : fenêtre de blocage de 144 cycles (MW_LATENCY_CYCLES, « quite the hack, TODO », XMas2004) contre 128.
  Hatari a retiré son cas XMas 2004 (30a25cdb) avec le modèle à 16 × 8 que NeoST porte. Ne pas suivre.
- LMC1992 hors plage : Steem met le volume > 47 à 0 et les graves/aigus > 12 à 0 dB (« ? »), NeoST et Hatari saturent
  à 0 dB et +12 dB. Aucune source : [F], fiche du LMC1992 absente de extern/datasheets.
- Passe-bas YM : Steem, FIR à 10,5 kHz réglable, sans rapport avec C10. Table de volume : même relevé (ljbk).
- Durée de l'index : 4 ms (Steem) contre 3,71 ms (NeoST, Hatari).
- TDR→TSR de l'ACIA : Steem attend 1024 cycles fixes, NeoST se cale sur la grille. NeoST est plus fin.
- TDRE pendant le master reset : Steem 1 comme Hatari ; NeoST 0 [B]. Déjà voulu.
- Cadence de l'IKBD : Steem fait tourner le 6301 sur 1 MHz indépendant, mais compte 10 240 cycles CPU par octet,
  comme NeoST. Ne tranche pas l'item TODO.
- Horloge IKBD : à zéro sans l'option pile, comme Hatari. Déjà assumé.
- Programmes 6301 : Steem exécute la ROM et le code chargé ; NeoST reconnaît six programmes par empreinte.
  Steem nomme en plus « Dragonnels (Unlimited Bobs, Great Plazma) » : à vérifier que leur code est celui du menu.
- SCP/HFE/STW, DPLL (brevet US 4808884, Powerdrome, flux > 12 µs) : pas de moteur équivalent dans NeoST, hors périmètre.
