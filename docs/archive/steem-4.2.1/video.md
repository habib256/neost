<!-- Relevé de lecture du 2026-12-12, Steem SSE 4.2.1 @ SVN r1514, NeoST @ 6ace3e47, Hatari @ 36a8acf0. Rédigé par un agent ; seuls les points repris dans docs/STEEM_DIVERGENCES.md ont été vérifiés. -->

# Steem SSE 4.2.1 (SVN r1514) face à NeoST et Hatari 36a8acf0 — vidéo
Notes de lecture, remplies au fil de l'eau. Chemins Steem relatifs à src/steem/. Steem = grade D.
Repère : cycle Steem = cycle Hatari/NeoST + 8 (glue.cpp:2099-2103 : « old emulator cycle 56 is now 64, 376 is 384 »).

## 1. Scroll STE avec prefetch sur une ligne à bordure gauche ouverte : 2 octets de plus, pas 8 (NeoST seul de son avis)
LU.
- Steem : `glue.cpp:705-715` (AdaptScanlineValues, ligne 712) — `ExtraBytesForHscroll=(ShiftMode&HIRES) ? 2 : (8-ShiftMode*4)`, fixé au R2
  de début de ligne (le R0 arrive après StartCycle, plus de mise à jour) ; retrait court : `glue.cpp:1025-1032`, « -2 … +8 ».
  Ligne plein écran avec prefetch = 230+2 = 232, ou 224+8 = 232.
- Hatari : `video.c:4228-4240` — « we must read 6 bytes less than expected if scrolling is using prefetching » :
  +8 puis `pVideoRaster -= 6` si LEFT_OFF ET RIGHT_OFF → 232. (Sans RIGHT_OFF, Hatari garde +8 : contredit par Steem et le RTL.)
- NeoST : `Shifter.cpp:560-570` (scrollCounterAdvance) rend 8 en basse résolution avec prefetch sans regarder LEFT_OFF ;
  ajouté par `VideoCounter.cpp:129` au pas de `VideoGlue.cpp:309` (+26). Rejeu identique : `Shifter.cpp:1857`. Ligne = 238.
  Le masque 336 px (steBorderBytes, `Shifter.cpp:553-558`) rend 0 avec LEFT_OFF : 230, là où Steem et le RTL donnent 232.
- RTL [D] `gstmcu.v:892-893` : NOSCROLL=1 haute → hde_set_r1 ; NOSCROLL=0 (mde0=0) → hde_set_ste, un tic 2 MHz plus tôt =
  4 cycles = 1 mot = 2 octets. En basse : r4 contre ste = 4 tics = 8 octets. Moyenne : r2 contre r4 = 4 octets.
- DÉDUIT, non exécuté : TODO § 3.1 « E605 (Light), partie Earth » : pas rendu 326, pas attendu 320, écart 6. Deux explications
  donnent 6 et se départagent en lisant DEUX registres sur ces lignes : 238+88 au lieu de 232+88 ($FF8265≠0, $FF820F=44)
  = ce constat ; ou 230+96 au lieu de 224+96 ($FF8265=0, $FF820F=48) = retrait court mal classé (piste du TODO).
- Programmes cités par Steem : D4/Tekila, Big Wobble, Hard as Ice, We Were (`glue.cpp:988,1055,1061`). Confiance : forte (arithmétique et 3 sources), cause d'E605 : moyenne.

## 2. La LECTURE de $FF8265 (ou du mot $FF8264) change NOSCROLL
LU.
- Steem `ior.cpp:130-152` : « MCU schematics show that SCRLSEL is the clock of the NOSCROLL register (sheet 10). This tests the
  address and LDS but not R/W. That means that the value is changed on reading the GSTShifter register! Case: Kultur Melk ».
  Effet : `Glue.hscroll=(d16!=0)` avec d16 = décalage du Shifter. Donc lire le registre après la séquence 336 px ($8265>0 puis
  octet $8264=0) ANNULE le mode 336.
- RTL [D] `gstmcu.v:233` (scrlsel sans irwz), `gstmcu.v:340` (verrou NOSCROLL). [B] ST-4081 f. 3 et 10, déjà cité par NeoST.
- Hatari `video.c:5930-5941` : la lecture ne fait qu'attendre le bus. NeoST `Shifter.cpp:2125-2131` : idem, marqué [F]
  (`shifter.scroll_read_lds_a/b`), TODO § 3.1 « NOSCROLL et décalage du Shifter STE ».
- Apport : un programme témoin NOMMÉ (Kultur Melk) et un second lecteur indépendant du schéma. Confiance : forte.

## 3. $FF8264 relu : Steem rend le décalage (4 bits) dans un mot, octet haut 0
LU. Steem `ior.cpp:131` d16=shifter_hscroll → `$FF8264` relu = 0, `$FF8265` = décalage. NeoST `Shifter.cpp:2125` et Hatari
(`video.c:5930`) rendent le dernier octet brut écrit en $FF8264. Le registre n'a que 4 bits, sur D0-D3 : l'octet haut d'un
Shifter de mots ne peut pas se souvenir d'un octet $FF8264 qu'il a pris sur D0-D3. RTL : voir gstshifter.v (vérification plus bas).
Vérifié : RTL `gstshifter.v:103` rend `{12'h000, pixel_offset}` : accord Steem + RTL contre Hatari et NeoST. [D][D]. Témoin : un
`move.b #$35,$FF8264` puis lecture : 00/05 attendu, NeoST rend $35. Aucun logiciel connu. Confiance : forte.
Même lecture : $FF8261 relu sur STE = 0 chez Steem (`ior.cpp:126-129` : hibyte seul) comme dans le RTL (`gstshifter.v:121`), alias chez
NeoST/Hatari (TODO « Octet $FF8261 relu »). Sur STF Steem y met le bus (`0xFCFF&dbus`).

## 4. Palette relue sur STF : bits 3, 7, 11 (et 12-15) = dernier mot du bus, avec trois programmes nommés
LU. Steem `ior.cpp:156-163` : « Shifter unused bits replaced with data bus bits eg UMD 8730, Wings of Death-SUP, KCD001 » :
`d16|=(0xF888&dbus)` ; résolution `ior.cpp:126-129` `0xFCFF&dbus` ; $FF8264 et registres vides : le bus entier (`ior.cpp:153,165`).
Hatari `video.c:5578-5613` : hasard sur $888 si PC en RAM, 0 sinon (protection d'Union Demo). NeoST `Shifter.cpp:2024-2029` : 0 ;
`Shifter.cpp:2119` : $FC sur la résolution. TODO § 3.1 « Bits 3, 7 et 11 » demande un relevé ou un modèle du dernier mot :
Steem apporte le modèle (dbus = dernier accès, en général le préchargement) et les témoins. Pas une mesure. Confiance : bonne
sur le mécanisme, moyenne sur la phase.

## 5. Hardscroll LO/MED/LO : Steem donne 0/4/8/12 px comme NeoST, contre 13/9/5/1 chez Hatari
LU. Steem `glue.cpp:1330-1336` cite LJBK (Beeshift) : « 3 (screen shifted by 12 pixels because only 1 word will be read before the 4
are available to draw the bitmap) […] 0 (screen shifted by 0 pixels…) ». Effet `glue.cpp:1370-1385` : sdp −2·Preload, bord −4·Preload px,
Preload = (cycles/4)%4 → 8 cy = 8 px, 12 = 12, 16 = 0, 20 = 4 : table identique à `VideoGlue.cpp:1084-1098` (detectPhaseScroll).
Hatari `video.c:1770-1803` : +13/+9/+5/+1, pVideoRaster reculé. DÉJÀ tranché (§ 2 « Hardscroll 4 px ») ; nouveau :
 a) PERSISTANCE : Preload n'est remis à 0 que par un stabilisateur (`glue.cpp:1519-1520`) ou le reset (`shifter.cpp:100`), jamais à la
    VBL : « there's no restabilising at the start of next scanline » (`glue.cpp:1324-1326`), « the screen gets shifted, also next frame »
    (NPG_WOM, `glue.cpp:1270-1277`). NeoST remet la phase à 0 à chaque trame ([F]) : Steem + RTL contre NeoST + Hatari.
 b) FENÊTRE : Steem accepte toute bascule de DE à 84+8k (repère Hatari, `glue.cpp:1346`, « generic, dangerous! (84+, 204+) ») ; NeoST la seule 84.
 c) WS1 : « if only 1 word it gets restabilised in WS1! » (`glue.cpp:1367`).
Témoins : Beeshift (ljbk), Dragon/Overdrive, NPG World of Music, nordlicht_stniccc2015 (STE : +2 accidentel = 1 mot de phase).
Réserve de Steem lui-même : « on real STE, flicker depends on some unidentified state » (`glue.cpp:1276`). Confiance : bonne sur a).

## 6. Compteur vidéo écrit pendant DE (STE)
LU. Steem `mmu.cpp:689-704` : « a simple test program allowed us to demystify writes to the video counter. […] The byte in the MMU register
is replaced with the byte on the bus, that's it, even if the counter is running at the time […] 1) The video counter increment happens
(if DE) before the write. 2) The video counter resides in the MMU and the Shifter never sees it. » Aucune rustine par opcode.
Code `mmu.cpp:715-735` ; l'image ne suit la nouvelle adresse dans la ligne que pour $FF8209 (`mmu.cpp:745-746`,
« TalkTalk2 bees, Tekila, VibeCoding », « this is hacky ») ; latence de rendu 16 cycles (`options.cpp:200`).
Hatari `video.c:5321-5345` : écart appliqué en fin de ligne, +6 (E605) et +2 (Tekila) par opcode. NeoST `VideoCounter.cpp:497-527` :
écart en fin de ligne, sans rustine. RTL `gstmcu.v:1069-1090` : remplacement immédiat d'octet, accord avec Steem.
Le lot existe au TODO (« écritures du compteur vidéo pendant DE »). Nouveaux témoins : TalkTalk2 (abeilles), VibeCoding,
20 Years STE Megademo (écran de reset). Confiance : forte sur la règle.

## 7. LINEWID perdu si l'écriture du compteur recouvre la fin de DE
LU. Steem `mmu.cpp:764-766` : « writing the counter inhibits LINEWID addition (hypothesis based on a reading of schematics) », au seul
cycle EndCycle+6 (= 382 repère NeoST), drapeau no_LW (`mmu.cpp:654`, `run.cpp:823`).
RTL `gstmcu.v:1069-1090` : l'ajout de HOFF vient du front de pf071 (`gstmcu.v:1085`), forcé à 0 tant qu'un strobe d'écriture est bas ; si le front montant
de VIDB tombe dedans, HOFF n'est pas ajouté de toute la ligne. L'hypothèse de Steem est donc CONFIRMÉE par le RTL [D].
Hatari et NeoST n'ont pas la règle, mais (DÉDUIT) l'approchent : une écriture datée (376, 382] prend l'adresse absolue, calculée sur une
lecture à −6/−8 qui n'a pas encore ajouté LINEWID (`VideoCounter.cpp:411-417`, 518-526). Ailleurs, NeoST l'ajoute une fois. Reste la largeur de
la fenêtre, à balayer au banc (`run_stcpu_raster.py --kind counter`, avec $FF820F≠0). Confiance : bonne sur le mécanisme, effet rare.

## 8. Base vidéo écrite entre le début de trame et la VBL (cycles 0 à 64/68)
LU. Steem `run.cpp:1833-1836` : VSYNC tient VCOUNT=VBASE (« the MMU keeps on copying VBASE to VCOUNT ») et relit VBASE à la levée de la VBL
(cycle 64 ; 68 sur STE). Écriture du compteur ignorée pendant VSYNC (`mmu.cpp:722`). Hatari : relecture dans Video_ClearOnVBL (`video.c:4672`), à la VBL.
RTL : `gstmcu.v:1071-1081` (frame) et `gstmcu.v:322` : VINTB est armée par le même front iivsync que la fin du rechargement.
NeoST : rechargement continu depuis 310 (`VideoCounter.cpp:311`, accord avec Steem contre le latch unique d'Hatari) mais fermé au cycle 0 de la
trame : `Machine.cpp:835` → `Shifter.cpp:419` → `restartBase=-1` (`Shifter.hpp:239-249`), après quoi `baseWritten` ne fait plus rien. Une base
écrite aux cycles 0-63/67 de la ligne 0 attend donc la trame suivante ; un $FF8205/07/09 écrit là est pris alors que le fer le recouvre.
Témoin : programme synchronisé écrivant $FF8201/03 à 0:20 ; aucun logiciel nommé. Confiance : forte sur la lecture, effet rare. Correction courte.

## 9. VBL en monochrome : 64/68 cycles trop tard chez NeoST et Hatari
LU. Steem `glue.cpp:2182` : ENABLE_VBI[71 Hz]=0, la VBL est levée avec la HBL ; `glue.cpp:776-777` : VSYNC (rechargement du compteur) à
nLines-1 (500) en mono, nLines-3 en couleur, `GLU_RELOADVC_70 0` (parameters.h:294). Aucune preuve citée.
RTL [D] : `gstmcu.v:804,819` fin de HSYNC à hsc=127 en haute (111 en couleur) ; `gstmcu.v:931` VERTCLK = hsc_reload (127) sur ST,
hsc_load (un tic de 4 cycles après) sur STE. HBL→VBL = 16 tics = 64 cycles (ST), 68 (STE) en couleur : les valeurs connues ; et 0 (ST),
4 (STE) en mono. `gstmcu.v:938` ivsync_set 510 contre 508 : VSYNC d'une ligne en mono, trois en couleur. Les deux sources concordent.
`hsyncgen.v:26` (transcription du schéma du GST MCU, « 1111111 = 127 ») dit la même chose ; feuille à relire dans ST-4081 pour passer en [B].
NeoST `Machine.cpp:875-886` : 68/64/60 sans cas mono ; `Machine.cpp:898-904` : aucun restart en 71 Hz. Hatari : VblVideoCycleOffset unique
(`video.c:981-1059, 5066`), pas de restart en 71 Hz.
Témoin : ROM synchronisée en mono mesurant HBL→VBL, ou lecture de $FF8205-09 ligne 500 (base attendue). À rejouer au banc
run_stcpu_bench en haute résolution (non fait : il ne couvre que 50 et 60 Hz, STCPU_BENCH.md). Confiance : bonne (deux D indépendants).
À rejeter : Steem avance aussi la VBL de 4 cycles à 60 Hz (`glue.cpp:2181`) ; le RTL compte les mêmes 16 tics à 50 et 60 Hz.

## 10. Haute résolution tenue jusqu'au cycle 16 (STF) : deux mots perdus, pas trois
LU. Steem `glue.cpp:1068-1082` : R0 à 24 (=16) : « Closure STE, DOLB, Kryos, Xmas 2004 — 2 words lost in the Shifter », +4 octets, toutes machines ;
`glue.cpp:1083-1097` : R0 à 28 (=20), STF WS2 seulement : « Closure STF WS2, Omega WS2 — 3 words lost », +6 octets ;
`glue.cpp:1187-1200` : stab moyen WS1/3/4, +6 octets, bord 13 px.
Hatari : DOLB par PC (`video.c:1841-1854`) → VideoOffset +2, scroll 13−8 ; soit +4 octets et 9 px dans l'algèbre d'A40.
NeoST `VideoGlue.cpp:1042-1048` : HI_STAB pour toute tenue de 16 cycles sur la ligne ; rendu `Shifter.cpp:1620-1656` : STE −4 o/−7 px
(≡ +4 octets, 9 px : accord avec Steem), STF −2 o/−4 px (≡ +6 octets, 12 px) quel que soit R0.
DÉDUIT : sur STF, hi@0/lo@16 (DOLB, Kryos, Xmas 2004) sort chez NeoST avec la géométrie de WS2, plans tournés d'un mot de trop. La géométrie du
STE convient ; celle de WS2 ne vaut que pour lo@20. Témoins : DOLB (TODO « Démos de bordures à reproduire »), Kryos, Xmas 2004, Omega.
Les pixels de Steem varient de ±2 selon la taille de bordure choisie : ne retenir que les mots. Confiance : bonne.

## 11. Même effet avec prefetch STE et R0 à 12
LU. Steem `glue.cpp:1058-1066` : `hscroll && r0cycle==20` (=12) : « Big Wobble, D4/Tekila — 2 words lost in the Shifter », bord 16 px.
DÉDUIT : avec prefetch, DE commence 4 cycles plus tôt (constat 1), donc quatre mots arrivent en haute dès 12 : même mécanisme que le constat 10.
NeoST et Hatari : rien. À traiter avec le constat 1. Confiance : moyenne.

## 12. Accords Steem-NeoST contre Hatari (écarts voulus renforcés, rien à changer)
 - Longueur de ligne sur STE décidée à 58 : Steem 62+4 → 58 (`glue.cpp:2185-2187`, parameters.h:290) ; NeoST 58 (VideoGlue.hpp, kSte) ; Hatari 56.
 - Haute posée à 4 sur STE : trop tard chez Steem (limite 14-5=9 → 1, `glue.cpp:2133-2136`, « 3615GEN4 nitrowave ») et NeoST (<4) ; Hatari accepte 4.
 - Haute tardive (40,56] sur STE : Steem donne aussi la longueur 224 jusqu'à 58 (`glue.cpp:735-738`), mais pas NO_DE si elle est posée après 40.
 - $FF820F pris après la fin de DE : Steem `iow.cpp:429` `< EndCycle+8` ; NeoST `cyc-8 <= deEnd` (`Shifter.cpp:2215`) ; Hatari `<= DisplayEndCycle`.
 - NOSCROLL sans fenêtre de temps, deux registres : `shifter.cpp:473-488` « Timing doesn't matter, there are two registers ».
 - $FF8265 en plein DE : décalage immédiat (`iow.cpp:262-294`, « Krig », « VibeCoding ») : contredit « aucun logiciel connu » du commentaire NeoST.

## 13. Concordants aux trois
Seuils latéraux STF : table ljbk citée en glue.cpp:1112,1295,1391,1429. −106 : 172/174/174/176 (WS1/3/4/2) = 164/166/166/168 ; −2 et +44 identiques
après les incréments 0/1/2/3 et le −1 des résolutions. Haut/bas : 502 (WS1,3), 504 (WS2,4), 500 (STE) aux trois (`glue.cpp:2189-2190`).
WS : option Steem 1,2,3,4 = WS2,WS4,WS3,WS1 (headers/mmu.h:57-76) ; DL 3,4,5,6. STE = DL6 = WS1. HBL 4 cycles plus tôt en WS1 (« HBITMG.TOS »).
Ligne 0 octet, +26/+20/+2/−2/+44, +24/232 (Enchanted Land, STF 464/472, STE 460/468) : mêmes octets.
Palette : écriture d'un octet dupliquée, masques $777/$FFF : identiques.

## 14. À noter, preuve faible
 - WS1 STF : HBL→VBL 68 chez Steem (glue.cpp:2177-2180, « VBITMG.TOS, idealised! »), 64 chez Hatari/NeoST (60+4). Trouver VBITMG.TOS/HBITMG.TOS. Faible.
 - Rechargement du compteur : 62 (repère NeoST) sur STF et STE chez Steem (GLU_RELOADVC_50 70), 56/60 chez Hatari et NeoST. Le RTL place le début de
   VSYNC au même point de ligne que la VBL. Joue sur un sondage « compteur == base » à la ligne 310 (shforstv, overscan_top). Faible.
 - Lecture du compteur : arrondi au mot SUPÉRIEUR à phase impaire (`mmu.cpp:658-661`, « Nostalgic HW test broken v380! »). Test : menu Nostalgia. Faible.
 - Palette décalée d'un pixel selon un « wakeup » du Shifter (`shifter.cpp:101-111`), tiré à 1/8 ; inverse sur Mega STE (« maybe »). Sans source.
 - Lecture d'une banque RAM vide : Steem rend le mot vidéo courant (`cpu_ea.cpp:605-609`) ; cf. TODO « bus ouvert ».
 - 1 mot de désynchronisation sur STE par un +2 accidentel : deux adresses testées en dur, rustine.
 - Bus error : 64+4+2 cycles « timing on STE (BUSERRT1.TOS) » (`cpu.cpp:1499-1501`) : source pour TODO « Délai de bus error » (hors vidéo, STE et non Mega STE).

## 15. Déjà tranché ou déjà au TODO
 - $FF820A bit 0 : Steem noircit la ligne, « it's a simplification » (`glue.cpp:824-825`, `shifter.cpp:351`), sur STF comme sur STE ; commentaire
   `glue.cpp:341-342` : « If set, bit 0 paralyses the video logic, unless there's real external sync ». NeoST et Hatari : aucun effet. Déjà au TODO.
 - Décalage non symétrique ($FF8261 seul) : `iow.cpp:197` « czietz: if you write a byte on $FF8261, the Glue isn't affected » : identique aux trois.
 - Résolution 3 : GLUE = haute aux trois (« The World is my Oyster screen #2 », glue.cpp:230) ; Steem C2 NE modélise PAS l'arrêt du Shifter : sans apport.
 - Couleur de BLANK : Steem noir (`memset(PCpal,0)`, glue.cpp:1128), comme le RTL, contre palette 0 chez NeoST/Hatari. Aucune mesure citée. Décision de l'auteur inchangée.
 - STVL (logique vidéo basse) est une DLL absente des sources : `interface_stvl.cpp` ne fait que l'interfacer.
 - « Confirmed on real STE » : une seule occurrence vidéo, `glue.cpp:1037-1038` : « A 'left off' grants 26 more bytes, that is 52 pixels (in low res) from
   cycle 14 to 66 at 50hz. Confirmed on real STE: Overscan Demos F6 » = [A] rapporté, protocole non donné ; concorde avec NeoST (LEFT_OFF, +26).
 - Hors Steem, vu dans le RTL : `gstmcu.v:946-954` — sur STE le compteur de lignes se recharge DEUX fois, la longueur de trame dépend donc des registres
   une ligne après la VBL : « Confirmed by Level 16 fullscreen demo behavior on a real STe » [A] rapporté. Ni Steem, ni Hatari, ni NeoST (onVbl seul).
