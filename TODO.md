# TODO — NeoST

(c) 2026 VERHILLE Arnaud. **Ce qui reste à faire — uniquement l'OUVERT.**

## Priorités Falcon030 — port DSP à 16 MHz, puis DFB1 à 50 MHz

### 1. Corriger le port hôte du DSP sur le Falcon de série · P1 ◐

1. **Relever sur Falcon les accès ST-RAM → DSP avec le cache de données actif puis coupé.** Le débit séquentiel avec cache atteint 2,337 Mo/s dans NeoST pour 2,343 sur le relevé matériel. Il reste à départager les temps de remplissage du cache et de préparation de l’écriture. [Mesures et protocole](docs/PERFORMANCE.md#flux-séquentiel-de-mots-vers-le-dsp)
2. **Corriger la datation des accès.** Tracer les deux cycles d’octet d’un mot, l’acquittement du port et l’accès à la ST-RAM. Distinguer les attentes du bus et le recouvrement des écritures du 68030. Vérifier les débits RX et TX sur 8, 16 et 24 bits, ainsi que le calcul interne du DSP à 16 Mips sur le test MAC en mémoire interne. Justifier chaque attente encore estimée [F] et confronter le débit résultant aux mesures [A]. [Modèle du port hôte](docs/FALCON_BRINGUP.md#port-hôte-vu-du-68030)
3. **Vérifier qu’aucun mot ne se perd.** Comparer mot par mot une séquence connue, dans les deux sens et en rafale, pour détecter les pertes, doublons et inversions. Exiger zéro écart, y compris au cas 5 du banc DSP, puis rejouer Warum, Autowaschen Verboten, Sonolumineszenz et Lockup en surveillant les écrasements. [Banc de régression DSP](tools/run_falcon_dsp.py)
4. **Mesurer le bénéfice pour BadMooD.** Rejouer avant et après correction la même rotation dans Hangar avec le jeu d’origine, la MMU et les caches actifs. Comparer les changements de tampon par seconde émulée et les cycles de la boucle DSP → RAM. Publier le gain observé avec les résultats de débit et d’intégrité. [Parcours de référence](docs/PERFORMANCE.md#attribution-de-lécart-de-cadence-de-hangar)

### 2. Confronter la DFB1 à 50 MHz au matériel de même révision · P2 ◐

Relever les débits de la DFB1 rév. 5 à 50 MHz avec la GAL U68 d’origine, les mêmes réglages vidéo et la même version de DSPBench. Capturer XAS, XDTACK, XCPUCLK et STERM sur un parcours mêlant ST-RAM, Alt-RAM et DSP. Ces mesures permettront de préciser la bascule des horloges, la latence du premier battement et l’attente de rafraîchissement de la SDRAM. [Profil implémenté](docs/FALCON_BRINGUP.md#falcon030-avec-dfb1-à-50-mhz) · [Banc de jeu](tools/bench_badmood_dfb1.py)

## Prochains chantiers — cinq propositions *(proposé)*

Le TT030 et le Falcon030 ne sont plus expérimentaux depuis le 2026-12-09. La feuille de route
du TT (§ 1) attend toute entière des mesures sur le fer : ces cinq chantiers avancent sans
elles, ou servent à les obtenir. **À choisir par l'auteur** ; les items cités gardent leur
place dans leur section.

| # | Chantier | Pourquoi maintenant | Premier pas | Items |
| --- | --- | --- | --- | --- |
| 1 | **Cache à écriture différée du 68040** | [A] juillet 2026 (debian-68k, CT60) : ataboot sans `cpusha` ne démarre plus Linux sur un vrai 040/060, et passe dans NeoST, dont les caches sont toujours cohérents (`Cpu68k.cpp:382`). Le Falcon 040 est désormais un modèle du menu. | Modéliser le cache de données 040 en copy-back, en accord avec Dirk (Moira amont ou patch consigné dans `docs/CPU_SWAP_GATE.md`). Juge prêt : l'ataboot Debian brut doit échouer, le corrigé passer. | Falcon à 68040 générique : restes |
| 2 | **Démos du Falcon comme juges** | Les démos DSP sont ce qu'on lance en premier sur un Falcon ; Hatari y est faible. Elles tranchent le DSP, le Crossbar et le VIDEL d'un coup. | Faire passer le corpus restant dans `run_falcon_demos`, puis les DSP en charge (`.LOD`, flux, HF0-HF3). | Démos Falcon et TT : titres restants du corpus · DSP56001 et Crossbar |
| 3 | **Systèmes réels sur le Falcon 040** | FreeMiNT `816d5f70` démarre sur le Falcon 040 jusqu'à TeraDesk (essai GUI et headless du 2026-12-09) ; `040sp.prg` s'y installe. Gain rapide : un juge de plus et le FPSP040 essayé. | Cas `mint-falcon040` dans `tools/run_os_judges.py` (noyau `mint040`, instantané à jour), puis le NetUSBee sous MiNT. | Systèmes réels sur TT et Falcon : restes · NetUSBee : validation MiNT et matériel |
| 4 | **Kit de mesure pour les possesseurs** | Le code compte 23 affirmations [A] pour 403 [F] ; tout le § 1 et l'IACK du MFP attendent un vrai TT, Falcon ou Mega STE. | Réunir cartouches de mesure et protocoles en une image disque avec un rapport à renvoyer. | Kit de mesure pour les possesseurs de TT, Falcon et Mega STE |
| 5 | **Horloge vidéo externe du Falcon** | Matériel d'époque (BlowUP030, adaptateur 3-in-1) qui ouvre 800 × 600 à 1024 × 768 ; le menu de résolution du 2026-12-09 en est la suite logique. | Extension « oscillateur externe » sur la broche 15, puis la pénurie de bande passante du VIDEL. | Horloge vidéo externe : adaptateur 3-in-1 et BlowUP030 |

Reste ouvert en P1 hors de ces cinq : **Le module dans un vrai RetroArch : Pi, Android,
Windows, Linux** (§ 7), qui attend des appareils.

## 1. Feuille de route du TT030 — mesures sur le fer

| Priorité et état | Chantier | Critère de clôture |
| --- | --- | --- |
| **P3 ⏸ matériel** | **Octets vides des E/S du TT** | `$FF8716-871F`, `$FF8C16-8C1F`, `$FF8C88-8C8F`, `$FF820B/0C/8261/8266-827F`. Relevé le 2026-12-04 au 68030 : aucune erreur de bus ; NeoST rend `$FF`, sauf `$FF8261` (`$00`). Hatari a03cd7c3 rend `$00` partout, mais son commit `f3e908da` dit des registres vidéo « for TT, use the same behaviour as Falcon for now (not verified) », et les plages SCSI/SCC (`b7dd0579`, `ac44c49f`) ne citent aucune mesure : pas de source pour changer. Même cas pour `$FF820E/0F` et `$FF8264/65` (pas de défilement fin sur TT) : l'en-tête de `ioMemTabTT.c` @ 36a8acf0 cite une lecture sur TT (`$FF`, `$01`, `$82`, `$65`, « data last seen on the bus ») ; NeoST rend `$FF`. Tranche : une lecture sur un TT. |
| **P2 ⏸ matériel** | **Diviseur du son DMA du TT** | Horloge CLK16F [B], diviseurs /640 [D] Hatari : mesurer 50 337 Hz contre 50 066 Hz à la sortie audio d’un TT. |
| **P1 ⏸ pilote** | **Compatibilité LocalTalk** | Rejouer une session avec un pilote LocalTalk tiers. Les cartouches du banc échangent RTS, CTS et données LLAP après sélection du LAN. La réception d’une trame interrompue et les collisions restent à comparer au réseau physique. |
| **P1 ⏸ matériel** | **Décodage de la ST-RAM** | Relever les alias à 4 Kio et à 8 Mio avant et après écriture de $FF8001 sur une carte 2 + 2 Mio. Le manuel ne précise pas le décodage de la dernière fenêtre sur cette variante. |
| **P1 ⏸ matériel** | **Balayage couleur et ECL** | Dater DE, HBL, VBL, les lectures du FIFO et une écriture de mode en cours de ligne. Relever la couleur initiale du sample-and-hold après le retour horizontal. |
| **P2 ⏸ matériel** | **Arbitrage des DMA SCSI et SCC** | Mesurer le service des requêtes, les deux tampons du DMAC et l’arrivée des IRQ sous contention CPU/vidéo. Conserver ensemble trace du bus, paramètres du pilote et révision de la carte. Les reprises ECO 1322/1323 (CA400961 rév. K) rééchantillonnent l’octroi vers les DMAC sur CLK16 et CLK2 ([F] non modélisé, `TtScsi::runDma`) : dater BG → BGACK sur une carte reprise. |
| **P3 ⏸ matériel** | **Double chemin des IRQ MFP et SCC dans le SCU** | [B] schéma C301762-001 f. 6 : XSCCIRQ et XMFPIRQ entrent sur SIR5/SIR6 **et**, recopiées sur XIRQ5/XIRQ6 du VME, sur BIR5/BIR6. NeoST (comme Hatari) ne prend les niveaux 5 et 6 que du côté VME ([F], `Scu::gatedLevel`). Tranche : une sonde qui n’ouvre que le bit 5 ou 6 de SysIntMask. |
| **P3 ⏸ matériel** | **GPIP3 du MFP-ST du TT (CLKDIR)** | [B] f. 3 et 7 : IO3 = CLKDIR, sortie du PAL16L8 U702 (équations absentes), rappel 10 k. NeoST lit 1 ([F], `Mfp.cpp`, lecture de GPIP). Tranche : GPIP lu sur un TT, avec et sans horloge sur SYNCLKI. |
| **P2 ⏸ matériel** | **Acquittement des interruptions** | Dater les fronts des deux MFP et du SCC jusqu’au cycle IACK. Vérifier le bus ouvert du port d’index RTC et les valeurs des registres généraux du SCU à la mise sous tension. |

Les [cartouches de mesure](docs/TT_BRINGUP.md#relever-les-alias-sur-une-carte-2--2-mio)
couvrent la mémoire, le balayage, les DMA et les interruptions. Les conditions
de reproduction figurent dans le [guide TT](docs/TT_BRINGUP.md). Le manuel matériel, les fiches du NCR5380 et
du RTC sont épinglés dans `tools/setup_silicon_refs.sh`.
Les comparaisons avec Hatari indiquent la révision et les options
`--cpu-exact` et `--compatible`. [Échelle des preuves](docs/REFERENCE_LADDER.md)

### Références du projet

- Ce qui est fait, par puce → [`docs/IMPLEMENTED.md`](docs/IMPLEMENTED.md)
- Titres déjà diagnostiqués (corrigés **ou** jugés fidèles) → [`docs/CASE_STUDIES.md`](docs/CASE_STUDIES.md)
- Chronologie (tout ce qui a été retiré d'ici) → [`CHANGELOG.md`](CHANGELOG.md)
- Écarts NeoST↔Hatari, `fichier:ligne` des deux côtés → [`docs/HATARI_DIVERGENCES.md`](docs/HATARI_DIVERGENCES.md)
- Écarts Moira↔fx68k, cycle bus par cycle bus → [`docs/FX68K_BENCH.md`](docs/FX68K_BENCH.md)
- Précision cycle (modèle, acquis, restant) → [`docs/CYCLE_ACCURACY.md`](docs/CYCLE_ACCURACY.md)
- Logiciels étalons par sous-système → [`docs/TEST_SOFTWARE.md`](docs/TEST_SOFTWARE.md)
- Contre quoi chaque verdict est vrai → [`docs/REFERENCE_LADDER.md`](docs/REFERENCE_LADDER.md)
- Échange du cœur : porte et contrat → [`docs/CPU_SWAP_GATE.md`](docs/CPU_SWAP_GATE.md)

### Règles de tenue de ce fichier

- Une entrée = **titre · priorité · statut**, puis 1 à 3 lignes et un lien. Le récit
  (mesures, pièges, preuves) va au `CHANGELOG.md` ou dans la doc du sous-système.
- **Ce fichier est la seule liste de l'ouvert.** Une doc de sous-système décrit un modèle,
  un banc ou un cas ; son « reste à faire » tient en un renvoi ici.
- **Priorité** : **P1** prochain chantier · **P2** utile, à planifier · **P3** à rendement
  faible ou « si un jour ». Elle se lit à l'aune du cap : gain de grade, titres touchés,
  verdicts montés d'un échelon, échange rendu plus sûr.
- **Statut** : ⭘ ouvert · ◐ entamé · ⏸ attend une ressource externe (matériel, média,
  schéma, décision, cœur). Dans chaque section, **ce qui est faisable vient d'abord, les ⏸
  ensuite**.
- **Une question sur le silicium vit au § 3, sous sa puce**, avec son grade actuel et ce
  qui la tranche ; ce qui relève de l'intérieur du 68000 vit au § 9. **aligné Hatari**
  marque une décision dont la seule justification était l'égalité avec Hatari : le code ne
  bouge pas avant une source de rang supérieur.
- Un item clos est **supprimé dans le commit qui l'ajoute au `CHANGELOG.md`**, jamais coché
  ni barré sur place.
- Les identifiants `A`*n* (dette d'architecture) sont stables ; un trou de numérotation
  est du travail fait. Les autres docs citent un item **par son titre**, pas par son
  numéro de section.
- **Grade d'une entrée** : une entrée qui touche au matériel dit le grade actuel du point et celui
  que vise la source attendue, `[F → A]`, et ce qui la tranche (« Tranché par », comme dans le
  code) ; une entrée du harnais dit l'échelon que gagne son verdict (`→ hardware`). Les sources
  se rangent au § 5 : en main (5.1), à obtenir (5.3).
- *(proposé)* marque un item ajouté lors d'une réorganisation et pas encore validé par
  l'auteur : à garder, reformuler ou supprimer.

---

### Autres travaux du projet

| Domaine | Où reprendre |
| --- | --- |
| Validation du port Moira 0.7.0 et questions du 68000 | Filet de comparaison au § 2, mesures et budget temps réel au § 9 |
| Fidélité ST, STE et Mega STE | Puces au § 3, logithèque au § 4, bancs et étalons au § 5 |
| Extensions et livraison | Réseau et périphériques au § 6, paquets et validation libretro au § 7 |
| Dette d’architecture | § 8 |
| Suites du Falcon et travaux communs avec le TT | § 10 |

---

## 2. 🥅 Le filet de l'échange

Procédure et contrat → [`docs/CPU_SWAP_GATE.md`](docs/CPU_SWAP_GATE.md). La référence
enregistrée sur le parent du portage (`4bccff0f`) couvre **68 étalons, 29 parcours**
(28 de compatibilité et le diagnostic Magic Pockets), **294 scénarios de collection**
en ST, STE et Mega STE et **42 sondes Mega STE** (8, 16 et 16 MHz + cache).

Le [bilan du port](docs/MIGRATION_MOIRA_070.md) donne le détail des 353 scénarios
strictement identiques et des 80 écarts attribués. La référence historique du tag
0.6.5 couvre 422 scénarios. Les questions de mesure sur matériel restent au § 9.

---

## 3. 🔬 Fidélité au silicium, hors cœur — par puce

Sources citées à leurs épingles : `tools/setup_silicon_refs.sh`. Le matériel tranche là où
il est mesuré. Les documents primaires et le RTL épinglé aident à expliquer les écarts
selon leur provenance ([`docs/REFERENCE_LADDER.md`](docs/REFERENCE_LADDER.md)). Les écarts de sévérité basse déjà
consignés face à Hatari restent dans [`docs/HATARI_DIVERGENCES.md`](docs/HATARI_DIVERGENCES.md) ;
ici ne figure que ce qui demande une décision ou une source. Le 68000 lui-même → § 9.

### 3.1 GLUE, MMU, Shifter — vidéo et bus

- **Bit 0 de `$FF820A` sur STE : écran noir** · P2 ⭘ · [F → A] — [A] tiers, Steven Seagal (Steem SSE),
  atari-forum p=291746 : « on my STE + CRT monitor […] instant black display, reset necessary ».
  NeoST mémorise le bit sans effet visible apparent : vérifier, puis modéliser.
- **Haute résolution sur moniteur couleur : l'image réelle** · P3 ⏸ source · [F] — depuis le 2026-11-18,
  NeoST présente noire une trame démarrée en résolution 2 sur moniteur couleur (synchros 71 Hz hors
  plage), Hatari la rend en basse résolution. Tranche : le schéma des sorties RGB du Shifter, ou une
  capture sur un moniteur couleur. → `docs/HATARI_DIVERGENCES.md` § 2.
- **Plan mémoire : bus ouvert** · P3 ⏸ source · [F] — trois valeurs selon la zone (`$00` fenêtre
  ROM, dernier mot sur banque RAM vide, `$FF` cartouche et octets pairs du MFP) ; MAME rend `$FF`
  partout. L'attente MFP d'un accès du blitter n'est pas facturée au CPU. Tranche : une lecture
  sur un vrai STE. La carte des bus errors en lecture donne 0 écart contre les relevés de vraies
  machines sur les quatre modèles.

- **Restes vidéo au cycle** · P3 ⭘ — la VBL est datée à la fin de trame + 64/68 (`Machine.cpp`), la
  fin de DE a son événement Timer B distinct du HBL, et la lecture du compteur concorde au RTL sur STE
  (47 999 sur 48 000, `docs/STCPU_BENCH.md`). Restent ST et Mega ST, sans netlist, et la tolérance du quartz
  MFP (→ « Tolérance du quartz MFP »). → `docs/CYCLE_ACCURACY.md` § 4
- **Bord de fin STOP_MIDDLE et signaux HSYNC/VDE** · P3 ⭘ · [F] — la fin de DE à 164 et les 54 octets concordent avec le modèle au pixel (`run_stcpu_raster`, cas `hi_96_460`), contre les trois pixels de plus d'Hatari. Le HSYNC parasite vers le cycle 28 vient d'un comparateur du compteur horizontal (`gstmcu.v:803-819`) et arme aussi la requête HBL dans le modèle (`gstmcu.v:320`) : un programme pourrait le voir. Rien n'est porté. → `docs/GLUE_SWEEP.md`
- **STE, impulsions restantes face au modèle** · P3 ⭘ · [D] — DE précoce à 44, 14 impulsions sur 2560 en écart à 50 Hz, 42 sur 2560 à 60 Hz, toutes en haute résolution, et les
  largeurs au-delà de 32 qui enjambent HSYNC. Hors logiciel connu. Cause lue dans le modèle : la décision de DE
  passe par 4 étages en basse résolution, 1 en haute (`gstmcu.v:860-893`) ; non portée. → `docs/GLUE_SWEEP.md`
- **`$FF8207` en plein DE sur STE** · P3 ⭘ · [D] — le modèle lit le reste de la ligne à la nouvelle adresse ;
  NeoST et Hatari attendent la ligne suivante. `$FF8265` est fait (2026-11-12). Il faut changer de source au
  milieu de la capture d'une ligne. Aucun logiciel connu n'en dépend.
- **Hardscroll LO/MED/LO : persistance d'une trame à l'autre** · P3 ⏸ source · [F] — le modèle garde la phase du
  Shifter au-delà de la VBL, NeoST la remet à 0 comme Hatari. Tranché par : beescrn4.prg, ou une capture sur STF.
- **NOSCROLL et décalage du Shifter STE** · P3 ⏸ source · [F] — depuis le 2026-11-12 le latch
  suit tout accès LDS à `$FF8264-5` ([B] ST-4081 f. 3 et 10). Restent : une LECTURE de `$FF8265`
  active-t-elle SCRLSEL (porte sans R/W) ? le GST Shifter efface-t-il son décalage au RESET ?
  Tranche : une mesure sur un STE, ou le schéma du GST Shifter.
- **Offsets de datation dérivés d'Hatari** · P2 ⏸ source — la lecture du compteur est confirmée sur STE (47 999 lectures sur 48 000, `docs/STCPU_BENCH.md`). `kVideoCounterReadOffsetCyc`,
  `kSyncWriteOffsetCyc`, `kSpec512AlignCyc` : fidèles à `Video_CalculateAddress`, donc [D].
  `$FF820A` : le modèle réagit à AS + 5, NeoST et Hatari datent à AS + 8. Avancer casse de vraies démos STE, donc non retenu,
  et la palette, contredite de même par 13 images réelles, va dans ce sens : le modèle prend les écritures trop tôt (`docs/REFERENCE_LADDER.md`). ⚠ read et write bougent par paire. Tranche : la date d'une écriture `$FF820A`/`$FF8240` mesurée sur le fer, ou une netlist du ST pour la lecture.
- **Basse résolution PAL issue du reset** · P2 ⏸ source · [F] — le modèle GSTMCU garde une phase de
  plans décalée jusqu'à un passage par 60 Hz. Artefact du modèle ou effet réel ? Relevé de tiers.
- **Wakestate WS3 par défaut** · P2 ⏸ source · aligné Hatari — le modèle des quatre états est confirmé par le détecteur de Troed (`tools/run_wsdetect.py`, 162, 54, 206, 204 octets, et 180 sur STE). Le choix de WS3 comme défaut a une première source, faible : Troed, sur un STFM, « Cold: WS3 — possible to get into WS2 quite easily with a short power off/on. WS4 very seldom. WS1 almost never. Warm: WS1 » (atari-forum p=254222, 24 avril 2014, relu par web.archive.org) — une machine, de mémoire, sans comptage. Tranche : une statistique de relevés de tiers, ou un tirage au reset en option. Un tirage au reset demande d'abord de sortir le wakestate des constantes figées avant `main()` (`kWsInc`, `VideoGlue.hpp`).
- **Délai de bus error sur Mega STE** · P3 ⏸ source · [F] — ST et Mega ST comptent les 64 cycles depuis
  le 2026-11-11 ([B] Atari, « MegaST Bus », 1991, DOIT_ST § 3.11 : « The ST will automatically generate
  this signal if a bus cycle does not complete within 64 clock cycles ») ; étalons pixel inchangés. Le Mega
  STE reste sans source.
- **Couleur pendant BLANK** · P3 ⏸ source · [F] palette 0 — `gstshifter.v:263-265 @ 4a6db7cc` force le
  noir hors mono, et le banc le confirme (étalons `rtl_low_*` : seul écart, 2 lignes en PAL,
  13 en NTSC). Hatari l'admet (`video.c:4008-4009 @ f0736b24`). Décision de l'auteur
  (2026-11-11) : palette 0 tant qu'aucune mesure ni document ne tranche ; passer au noir
  déplacerait les références `hatari` à bordure visible. Tranche : une capture sur machine.
  ⚠ Le schéma 4118 est le shifter de la Panther ; aucun schéma du Shifter ST n'est disponible.
- **Closure : ligne stabilisée en haute résolution** · P2 ⏸ matériel · [F] · 2026-12-05 — la ligne `hi@0 · 50 Hz@8 · lo@16` (STE) / `hi@4 · 50 Hz@12 · lo@20` (WS2) est recopiée en ligne stabilisée (`HI_STAB`, étalons `closure_ste`, `closure_ws2`). Restent inconnus : (1) le pixel du STE, décalage −7 (banc RTL corrigé de 2 à 4 cycles) contre −6 (Hatari), image entière à 1 px ; (2) la fenêtre : seuls 16 cycles sont reconnus, le RTL corrigé rend une autre géométrie à 20 et une ligne instable à 24 ; (3) la géométrie WS2, reprise du stab moyen sans modèle du STF, alors que l'auteur annonce WS2 « depending on Shifter state » (STNICCC 2015, diapo 20) ; (4) le défaut rapporté sur un vrai 1040 STe (Buckethead, pouet 2017-02-18 : lignes noires de ~32 px toutes les 2-3 lignes, écran non nommé), que rien ne modélise (sous-état « every other 16 pixels black » ?). Tranche : une capture vidéo de Closure sur un vrai STE et sur un STF en WS2 (aucune trouvée : la vidéo MiSTer `LUEsgcTHlDI` tourne sur le cœur FX CAST en mode ST). Sondes : `NEOST_F` `glue.hi_stab_window`, `shifter.hi_stab_ste_geometry`, `shifter.hi_stab_stf_geometry`. → `docs/CLOSURE_CHANTIER.md` § Cycle 8
- **E605 (Light), partie Earth sur STE** · P2 ◐ — à la trame 5700 (STE 1 Mio, EmuTOS 256 US, disquette à vitesse réelle, Espace tenu de 2600 à 2630), le pas rendu de 326 octets produit des bandes diagonales. L'image en RAM indique un pas de 320 octets. Vérifier la phase de la boucle de synchronisation sur `$FF8209` et le classement en retrait gauche court à la bascule haute → basse. Le stabilisateur de fin de ligne (haute à 440, basse à 456) déclenche aussi `HI_STAB` ; vérifier la fenêtre par un banc par phase, avec `closure_ste` et `closure_ws2` comme gardes. Désactiver `HI_STAB` sur STE déplace l'image horizontalement ; les bandes persistent. Cause du décalage temporel encore [F].
- **STE : écritures du compteur vidéo pendant DE (E605, Tekila)** · P2 ⭘ — [B] Atari, *STE Developer Addendum*, 25 mai 1989, « Video Modifications », p. PDF 7 : l'écriture agit immédiatement. Dater le strobe de chaque octet de `MOVE.B` et `MOVEP` contre les lectures vidéo avec le banc fx68k/GSTMCU, puis appliquer le changement d'adresse aux mots restants de la ligne. Rejouer E605 et Tekila après la correction. Les bandes d'E605 ont leur propre enquête ci-dessus.
- **Retraits de bordure : phase de rechargement du Shifter** · P2 ⭘ · [F] — balayer la bascule MED et le retrait court STE avec scroll 336 dans le banc au pixel. Comparer les décalages au modèle `shifter_video.v` @ `4a6db7cc` [D-RTL], puis les vérifier sur le fer. Gardes : No Cooper, Punish Your Machine et les démos DHS. [Banc CPU + GSTMCU](docs/STCPU_BENCH.md)
- **Démos de bordures encore à reproduire** · P3 ⏸ média · [F] — obtenir les démos libres Death of the Left Border (TNT), Gen4 Demo et HighResMode (Paradox). Relever respectivement le retrait sans stabilisateur, le réveil de STOP avant le retrait haut et la phase MED sur une ligne STE de 508 cycles. Hatari @ `36a8acf0` fournit des points de comparaison. [Écarts Hatari](docs/HATARI_DIVERGENCES.md)
- **Vidéo — mesures sur Atari** · P2 ⏸ matériel · [F] — comportement électrique de
  NO_SYNC/SYNC_HIGH et confirmation au fer de tout ce § 3.1.
- **Bits 3, 7 et 11 de la palette relue sur ST** · P3 ⏸ matériel · [F] — NeoST les rend à 0. Hatari les tire au hasard (`video.c:5507 @ f0736b24`, « not defined », selon la dernière activité du bus), sauf si le PC est hors RAM. Pirates [cr Delight] relit ainsi sa palette, sans effet à l'image. Tranche : relire ces bits sur le fer, ou modéliser le dernier mot du bus.
- **Octet `$FF8261` relu** · P3 ⏸ source · [F] — `gstshifter.v:121 @ 4a6db7cc` rend $00 en octet bas ; NeoST garde l'alias de
  `$FF8260`, comme Hatari. Bloc « moyen » : le RTL ne l'emporte pas. Tranche : relevé sur STE.
- **Shifter arrêté (res 3 / `$FF8261`)** · P3 ⏸ matériel · [F] — exercé depuis le 2026-11-26 par
  what.if.game (SYNC, 2022, étalon `whatifgame`) : identique à Hatari au pixel, scrolling fluide par pas de
  4 px. Banc au pixel (`run_stcpu_raster.py --kind res3`) : 15 dates sur 64 identiques avec une impulsion de
  16 cycles, 5 et 7 avec 8 et 12 cycles. Le modèle garde la phase d'une trame à l'autre et la cumule modulo
  16 px ; NeoST la remet à 0 à la VBL, comme Hatari (qui note lui-même en TODO, `video.c:1915`, que le STF
  devrait la garder). what.if.game ne départage pas : elle place des stabilisateurs (haute résolution aux
  cycles 444-456) avant son arrêt, qui réalignent le Shifter d'après ijor. Restent : noir franc ou
  couleur 0, comportement sur STE. Le vrai modèle passe par la logique de recharge (item suivant).
- **Logique de recharge du Shifter ST (relevé d'ijor)** · P2 ⭘ · [D-schéma] — registre des 4 LOAD,
  compteur de pixels chargé à 4 dans les bordures, recharge quand il déborde, horloge pixel coupée en
  résolution 3 : schémas d'ijor (atari-forum t=29658, `extern/mistery/doc/ShifterSchemWip.zip`), RTL de
  slingshot qui les suit (`shifter_video.v @ 4a6db7cc`). C'est lui qui décide quand une phase persiste et
  quand un stabilisateur la réaligne ; il expliquerait aussi le défaut « un bloc de 16 pixels sur deux »
  et le hardscroll LO/MED/LO. NeoST rend ligne par ligne comme Hatari : il faudrait suivre ces deux
  compteurs à chaque LOAD et à chaque bascule de résolution, puis vérifier au banc (`res3`, `med2`) et sur
  les démos plein écran (étalons `hatari`) sans en déplacer aucune. Notes du forum :
  `~/Downloads/atarist-silicon/atari_forum_decap_notes.md`.
- **Décodage Mega STE** · P3 ⏸ schéma · [D] — le STE suit la netlist 4081 ; le Mega STE reste au
  modèle Hatari faute de netlist.

### 3.2 MFP 68901

- **Fiche contre code, restes de l'audit** · P2 ⏸ source · [B] contre [D] — marqués `⚠` dans `src/io/Mfp.cpp` et `Mfp.hpp`. TxDR : la fiche fixe la règle (« captured on the last low-to-high transition of the DS pin », MC68901 § 5.2.1 p. 5-5, relu le 2026-11-11) mais pas la date de ce front face à l'horloge où NeoST lit (`liveNow`), qui dépend du placement des états d'attente du MFP dans le cycle : 2 à 6 cycles, de sens non établi, et `mfp_poll` concorde aujourd'hui à l'octet avec Hatari. Prescaler changé en marche : MC68901 (1 à 200 cycles) contre MK68901 (jusqu'à 200 fois la donnée). Tranche : la datation des états S d'un accès MFP sur le fer, ou un relevé de tiers. UE corrigé (`0ce2471`).
- **Jitter des périodes Timer B** · P2 ⏸ cœur · [F] — sonde Super Hang-On : NeoST {512, 516, 508,
  520}, Hatari {512, 520, 504}. Dépend de la prise d'IPL (§ 9) : à rejouer sur le cœur de la 0.7.0.
- **Tolérance du quartz MFP** · P3 ⭘ · [F] — la phase au reset est posée en option (`--mfp-phase-seed`, pas
  d'1/64 de cycle MFP) et ne change rien à la course de TOS 2.06 UK (3/256 sous 7 phases) : elle décale un
  timer d'au plus 3,26 cycles CPU. Ce qui fige le réseau de trajectoires, c'est le rapport exact CPU/MFP ; un
  autre quartz (`--quartz 32042|32216`) donne 0/256. Sur le fer, les deux quartz s'écartent de quelques
  dizaines de ppm (HWTST : STE PAL 8 020 7xx-8 021 2xx Hz), soit ~50 cycles par ppm sur ce trajet. À poser :
  une graine de tolérance du quartz MFP (±ppm), en option (`docs/CASE_STUDIES.md`). Tranché par : la
  dispersion des quartz MFP relevée sur plusieurs machines.
- **USART** · P3 ⭘ — modèle synchrone (SCR, M, F/S), réacquisition et CIP au milieu d'un caractère (récepteur
  bit à bit, § 6.1.1), phase du premier front TC. BREAK reçu en bouclage fait le 2026-11-12 ; [F] sa date de
  détection et le canal de l'IRQ de fin de BREAK : tranché par SO et IPRA relevés sur un 68901.

### 3.3 Blitter

- **Largeur de tranche du blitter : relevé de Cyprian** · P2 ⭘ · [F → A] — [A] rapporté, atari-forum
  t=38994 : 65 accès sur STE, 66 sur Mega STE, dont 63 de données. Lire le fil ; `Blitter.cpp`
  garde « [F] La largeur reste sans relevé ».
- **Blit HOG long : Windows, Android et Safari non vérifiés** · P3 ⭘ — coroutine compilée seulement en croisé
  pour Windows (fibres) et Android (fil dédié). Web : vérifié sous Chrome 157 et Firefox 160
  (`tools/check_web_jspi.mjs --browser`, WebDriver BiDi) ; cadence de Firefox sans écran non établie (sous
  60 tours rAF/s avant le blit, contrôles sautés). Safari non pilotable sans « Allow remote automation ».
- **DMA externe prioritaire sur le blitter en HOG** · P3 ⭘ · [F] — netlist 4082, DMARQ,
  confiance basse.
- **Ligne GPIP3 du blitter inversée sur GSTMCU + blitter intégré** · P2 ⭘ — [A] tiers,
  atari-forum t=46862 p=506829 (Darren Birks, `BLITBUG.PRG`, décembre 2026) : sur les STE et
  Mega STE à GSTMCU et blitter intégrés C302183-001, le niveau de GPIP3 (fin de blit) est inversé
  avant, pendant et après un blit (DaveHarrison ; Christian Zietz p=506923 sur Mega STE ;
  neanderthal p=507017) ; normal avec un blitter externe. Sans objet sur Falcon (GPIP3 au DSP,
  Cyprian p=506896). Programme à rapatrier (§ 5), puis modéliser selon la révision de carte.
- **Accès bus du blitter sur Falcon : 5 horloges** · P2 ⭘ — [A] tiers : traces d'analyseur
  logique d'un Falcon réel (redpixel, t=45254 p=484654, liens OneDrive publics) sur
  `FalconBLiTTER.zip` de Cyprian (p=484606, avec le source) ; ijor, p=484666 : « Blitter bus
  cycles take 5 clock cycles ». NeoST prend les valeurs du STE ([F], item « Câblage d'entrées
  Falcon restant » du § 10). Rapatrier programme et traces, puis dater.
- **Registre de version du blitter : $0040 ou $003F selon le fondeur** · P3 ⭘ — [A] tiers,
  ijor, t=40138 p=412763 (test qui compte les mots d'une passe non-HOG, une vingtaine de machines) :
  $003F sur les blitters SGS-Thomson C101643-011 (1040 STfm datecode 9018, 1040 STE datecode 8942,
  Mega STE, Mega ST 1), $0040 sur National MM9092V, IST et la plupart des STE. Hatari rend $003F,
  MiST et MiSTer $0040. Choix du fondeur à exposer ou à documenter.
- **Débit HOG/BLIT relevé par Cyprian** · P3 ⭘ — [A] tiers, t=26988 p=259999 (2014) : pour 52 Mo,
  Falcon 030 16 MHz HOG 17,9 s et BLIT 69,7 s ; 1040 STE HOG 26,5 s et BLIT 58,5 s. Rejouer avec
  son programme (à rapatrier) et comparer.
- **Variante `BLiT_H6a4c` de Cyprian** · P3 ⏸ utilisateur — t=30908 p=313292 (2017) : blit retardé
  par 30 DIVS, « delays the BLiTTER pass by about 8.5 raster lines (about 4456 CPU cycles) » sur
  un 1040 STE réel (p=313395). NeoST a `4f` et `4h`, pas `4c`. À rapatrier, puis à ajouter au banc
  de Cyprian (son accord du 2026-12-10 couvre ses tests).
- **Résidu blitter/IRQ Mega STE 16 MHz** · P2 ⏸ IACK — comparaison temporelle exacte ; deux
  défauts Hatari isolés, 12-24 cycles résiduels après corrections expérimentales. Attend la
  latence IACK (§ 9). → `docs/HATARI_MEGASTE_AUDIT.md`

### 3.4 Son — YM2149, DMA STE, Microwire

- **Étiquette des coupures du LMC1992** · P3 ⭘ · [D → B] — `DmaSound.cpp` dit « coupures MESURÉES » pour des
  valeurs reprises d'Hatari ([D]). Ré-étiqueter d'après la fiche et le schéma STE, feuille 5
  (C528-C536 = 8,2 nF [B] ; the-st annonce 6,8 nF d'après un magazine, à tort). Code de mixage 00 :
  la fiche dit « OPEN », l'addendum STE −12 dB (NeoST suit l'addendum) ; tranché par le routage de
  la feuille 5.
- **Retard de TAI par le 74LS164 U900 sur STE** · P2 ⭘ · [D → B] — [B] schéma STE C300780-001 rév. A,
  feuille 2 (`extern/mistery/doc`) : XSINT passe par U211A puis U900 cadencé par CLK2, sortie QH
  (broche 13) vers TAI (broche 19) ; un front arrive ~4 µs (~32 cycles) plus tard, l'autre est
  immédiat (remise à zéro). NeoST ne le modélise que sur TT (`DmaSound.cpp`, `DmaSound.hpp`) et
  `docs/HATARI_MAPPING.md` le dit non émulé ; Hatari le réserve aux « later revisions », ce que la
  rév. A contredit. Lire la polarité sur la feuille 2, puis l'activer sur STE et Mega STE.
- **Filtre de sortie du son DMA** · P3 ⏸ voulu · [B] — l'addendum STE d'Atari (25 mai 1989,
  § « Overview » du son DMA) décrit un passe-bas à quatre pôles, à capacités commutées, coupant à
  40 % de la fréquence d'échantillonnage, puis un deux-pôles fixe à 16 kHz, avant le LMC1992 ; le
  schéma STE C300780-001 f. 5 porte le MF4 (cf. `DmaSound.hpp`). NeoST, comme Hatari, n'a que le FIR
  (1,2,1)/4 d'anti-repliement : à 6 258 Hz, le vrai STE coupe vers 2,5 kHz. Changement audible de
  tout son DMA. Gardé comme possibilité, sans intérêt pour l'instant : décision de l'auteur
  (2026-11-27), le filtre dégrade la qualité du son. Si on y revient, le type de filtre se tranche
  par la fiche du MF4 (National). Le TT a le même ([B] TT030 Field Service Manual C302483-001
  rév. B § 2.3.2.2 : quatre pôles à 40 % de la fréquence d'échantillonnage, puis deux pôles à
  15 kHz ; [B] schéma C301762-001 f. 8 : MF4-100 U802/U809 cadencés par FCLK, br. 25 du
  SNDSHIFTR, puis deux étages LF347), non modélisé non plus. FCLK du TT : [F], à relever à
  l'oscilloscope à chaque fréquence d'échantillonnage.
- **YM du STE sur SCLK ?** · P3 ⏸ source · [D] — Hatari `clocks_timings.c:222-223,243 @ f0736b24` tire CLK2
  du YM de l'oscillateur U303 (8 010 613 Hz) sur STE/Mega STE : 250 331 pas/s contre 250 663 chez NeoST,
  −2,3 cents. Tranché par : le schéma STE C300780 (feuille de l'U303) ou une fréquence de sortie mesurée.

- **Mega STE : l'instruction RESET coupe-t-elle le son DMA ?** · P3 ⭘ · [F] — sur STE, oui
  (2026-12-05, `DmaSound::resbReset` : schéma C300780-001 f. 1 et 4, netlist ST-4081 f. 9, 7, 1,
  13, 14, 17). Le schéma du Mega STE (rév. 2 du 25 avril 1990, archive.org
  « Atari_Mega_STE_Schematic_Rev_2_Apr_25_1990 », PDF SHA-256 db281030…) montre f. 2 un LM556
  et des 74LS05/7406 sur XRESET et un XPOR séparé, f. 5 XRESET sur la broche RESET du GST MCU ;
  la broche RESET du 68000 (f. 1) part vers les PAL du cache et n'a pas été suivie jusqu'à
  XRESET. Le Mega STE garde le comportement d'Hatari (sonde `dmasnd.reset_instr_megaste`).
  Tranché par ce tracé sur un meilleur scan, ou par un RESET en pleine lecture sur un Mega STE.
- **Bits 2-3 de `$FF8921` et relecture de `$FF8920` sur STE** · P3 ⏸ matériel · [B] — `$FF8920`
  relu 0 : [B] STE Developer Information Addendum (25 mai 1989), « FF8920 0000 0000 m000 00rr »,
  sans légende (« 0 » = relu 0 ou écrire 0 ?). Masque de `$FF8921` : 0x83 (addendum, MAME,
  MiSTery) contre 0x8F (Hatari, FAQ STE de Paranoid, sans mesure décrite). Tranche : une lecture
  sur un STE.
- **Tenue du dernier échantillon DMA** · P3 ⏸ décision · [B]/[F] — schéma STE C300780-001 f. 5 : registre
  74F374 chargé par XLD avant le DAC0802, donc le DAC tient son octet ; inconnu : XLD cesse-t-il FIFO vide
  (Shifter sans netlist). Hatari et MiSTery tiennent. Proposition : tenir sur STE. Le mixage du YM au
  repos est tranché ([B] addendum STE 1989, `DmaSound::lmcYmFactor`). Sources dans
  `src/core/DmaSound.hpp`. À trancher avant toute comparaison de WAV bit à bit.
- **Préchargement DMA en écriture** · P3 ⏸ source · [F] — `dma.v:277 @ a00deb5b`, modèle comportemental :
  simple témoin. ST-4081 n'a que le compteur d'adresse (f. 16) ; la FIFO est dans la puce DMA, absente de
  l'archive ASIC. Tranche : netlist du DMA.
- **WRITE TRACK / READ TRACK sur STX** · P3 ⭘ · [D] D1/D2 — la piste réécrite est
  réinterprétée en secteurs (CRC régénéré, statut neutralisé), READ TRACK rend cette
  reconstruction : seule divergence de sévérité moyenne assumée, sans promesse de flux brut.
  Tranche : relecture sur un vrai lecteur d'une piste écrite par un jeu (sauvegarde), ou IPF.
- **Densité `$FF860E` après XRESET** · P3 ⏸ source · [F] — registre en écriture seule sur Mega
  STE ([B] TOS `bios/sparrow/flop.s`, Pratt 1990), latch dans la PAL22V10 U407 qui reçoit XRESET
  (mise sous tension et bouton, schéma Mega STE Rev 2 f. 2 et 4/11) ; équations non publiées.
  NeoST : DD au reset à froid, gardée à chaud, relue `$FF`. Inobservable par le logiciel, réécrite
  par le TOS avant tout accès. Tranche : un dump JEDEC de U407/UA02.
- **ACSI : essai Idris OS** · P3 ⏸ média — délai de fin de DMA repris d'Hatari pour lui ; jamais tenté. Aucune
  image libre : le dépôt de préservation 9nut/IDRIS-OS-for-Atari-ST n'a pas de licence (vérifié le 2026-11-12).
  Relever sur un disque ACSI la fin du transfert, la phase de statut et le front d'IRQ, puis
  confronter le délai fixe à ces trois dates ([B] *Atari ACSI Application Notes*, 1985, p. PDF 5 et 7 ; délai de la cible [F]).
- **Compteur DMA en écriture** · P3 ⏸ source · [F] — décrémenté au 33ᵉ rechargement de 16 octets
  (Hatari, NeoST) contre le 32ᵉ (MiSTery `dma.v`) ; ni l'archive des ASIC Atari ni le manuel TT ne
  décrivent la puce C025913. L'ID sans données relancé jusqu'au 5ᵉ index n'a pas encore été
  observé sur un titre (seul cas : Lethal Xcess disque 1, piste 79 face 1, jamais lu par la
  recette). Tranche : la fiche ou le schéma du C025913.
- **WD1772, restes de l'audit** · P3 ⭘ · [B] contre [D] — marqués `⚠ [B]` dans `src/io/Fdc.cpp` : INTRQ de $D8 effaçable par toute commande, gardé car la fiche à la lettre fait diverger Super Hang-On ; $Dx annulé si une commande suit à moins de 16 µs. Deux écarts voulus protègent de vrais programmes : TR/SR écrits pendant BUSY (Delirious Demo IV) et commande remplacée pendant BUSY (Overdrive Demos).
- **Horloge du WD1772 vers le bus : arrondi par événement sur STE et TT, délais HD** · P3 ⭘ · [B] contre [D] — `Fdc::fdcToBusCycles` arrondit chaque délai du STE et du TT (SCLK 8,010613 MHz) comme Hatari : un octet MFM vaut 256 cycles bus au lieu de 256,34 (−0,13 %) : 6 250 octets durent 1 600 000 cycles bus au lieu de 1 602 124. Le Falcon porte le reste depuis le 2026-12-05 (`fdcToBusChained`) ; l'étendre au STE et au TT déplacerait des étalons Hatari, à refaire contre l'oracle. En HD, les délais hors transfert (pas de tête, stabilisation, préparation) restent comptés à 8 MHz ([F] dans `fdcClockHz`) : tranché par la durée d'un SEEK avec `$FF860E` = 3 sur un Falcon ou un TT.
- **Face absente d’un fichier ST** · P3 ⭘ · [F] — aucun contenu de la face omise : vierge ou formatée à l’origine ? Les cinq index avant RNF sont vérifiés sur une piste réellement sans ID (WRITE TRACK de $4E). La synthèse d’ID sur une face absente reste une convention héritée d’Hatari, à trancher par un dump ou une convention de format. → `docs/HATARI_DIVERGENCES.md`

### 3.6 Clavier — IKBD HD6301, ACIA 6850, MIDI

- **Citation de Christian Zietz sur les touches tenues au reset (IKBD)** · P3 ⭘ · [A] — [A] rapporté
  dans le source d'EmuTOS ; cohérent avec `src/io/Ikbd.cpp`, à citer.
- **Liaison série physique** · P3 ⭘ — formats du 6850 émis bit à bit au /64, erreur de trame et BREAK vus par
  la ROM depuis le 2026-11-12. Restent : diviseurs /16 et /1 côté CPU→IKBD (échantillonnage du SCI, 8 × 7812,5
  bauds, HD6301 p. 1247) ; PE/FE de l'ACIA clavier pour les formats non 8N1 ; phase SCI sortante. [F] erreur
  de trame pendant la fenêtre de reset.
- **Cadence du SCI de l'IKBD** · P3 ⏸ source · [D] — 1024 cycles par bit, comme Hatari, qui
  suppose un CPU à 8 MHz. La fiche du HD6301 (table 2-6-1 p. 153) donne 128 µs par bit avec un
  quartz de 4 MHz, soit 1026,7 cycles du CPU PAL : 27 cycles de plus par octet. Tranche : le
  quartz sur le schéma de la carte ST, ou le document Atari du protocole IKBD ; puis A/B de la
  porte et des parcours.
- **Firmware IKBD, restes face à la ROM** · P3 ⭘ — `$19` suit la ROM depuis le 2026-11-12. Restent : code 6301
  custom (`Execute`) sans cœur HD6301 ; délais de `$18` comptés sur la ROM, pas mesurés sur un IKBD ; [F] latence
  du tour de boucle de `$19` et valeur de `$9F` à l'entrée. Pour `$14`, remplacer l'émission immédiate et la scrutation espacée par l'anti-rebond sur les tics OCF de la ROM ([C] HD6301V1, `$F681–$F6C0`, `$FE67–$FE6C`, `$FA47–$FA58`) ; vérifier la latence et rejouer Utopos et Double Bubble.
- **IKBD : débordement SCI au reset** · P3 ⭘ — ajouter au banc un envoi `$80 $01 $11 $13` pendant la fenêtre d'initialisation et vérifier `$F1` puis la reprise des rapports sans pause. La ROM HD6301V1 [C] traite ORFE avant RDRF à `$FEE2–$FEF6` ; rejouer aussi Just Bugging (ACF) quand le média est disponible.
- **ACIA MIDI** · P3 ⭘ — source RX hôte au câble 8N1 : le 7 bits + parité (strip D7, PE) est tranché par la fiche
  ([B] MC6850 p. 6 et 9) mais pas modélisé ; le format TX est figé au chargement du TSR (comme Hatari) alors
  que la fiche le rend effectif immédiatement ; BREAK non simulé.
- **ACIA : octets impairs sur ST et Mega STE** · P3 ⏸ source · [F] — vides comme Hatari ; le STE
  suit le GST MCU depuis le 2026-11-11 (cycle de la puce, écriture sur le registre pair, attente
  E-clock sur `$FFFC00-$FFFDFF`). Tranche : la netlist du GLUE du ST, ou de la MCU du Mega STE.

### 3.7 Mega STE — SCC Z85C30, RTC RP5C15, cache

- **SCC, restes** · P3 ⭘ — caractère nul de fin de BREAK fait le 2026-11-12. Restent : délai de la détection BREAK
  et garde WR3 Rx Enable (le test « I SCC » du diagnostic s'en sert) ; parité RX (PE du caractère nul en parité
  impaire) ; autres fonctions de WR7', FIFO SDLC, DPLL, série hôte, X21, Hunt bit à bit, formats discordants.
- **RTC, restes** · P3 ⏸ source — TEST (« LSI inspection », fiche EK-086-9908), relecture de Eh/Fh non définie
  par la fiche, CLKOUT/ALARM sans câblage sourcé. Tranché par : le schéma Mega ST/STE, ou une relecture de
  `$FFFC3D/3F` sur le fer.
- **Matrice DD/HD × cache** · P3 ⭘ — balayage systématique si un titre l'exige.
- **Carte SFP004 du Mega ST** · P3 ⭘ — le Mega ST n'a pas de support de FPU : Atari vendait la carte SFP004 (MC68881) pour son bus d'extension interne. [E] Forum AtariAge t=192508 ; [B] à lire : manuel *Atari 68881 Co-Processor SFP004* (1988, archive.org « Atari_68881_Co-Processor_SFP004_1988 »). Le modèle de la FPU en périphérique existe déjà pour le support du Mega STE (`src/io/Fpu.hpp`, registres CIR en `$FFFA40-$FFFA5F`, que la glue SFP004 de la MiNTLib vise aussi) : reste à confirmer l'adresse et le décodage de la carte d'après son manuel, à ouvrir `Bus::claimsFpu` au Mega ST, puis à proposer la carte dans la page Machine (le profil « Mega ST » reste sans FPU, comme livré).

### 3.8 TOS, GEMDOS, cartouche

- **GEMDOS : conventions du montage** · P3 ⏸ décision — 79 écarts au banc
  (`tools/run_gemdos_ab.py`, TOS 1.04, 2.06, EmuTOS), tous de convention : ordre de listage (FAT
  contre hôte trié), lecteur de boot, carte des lecteurs, Dfree, étiquette de volume, octets
  après le NUL d'un nom. Les E/S sur un fichier détruit encore ouvert rendent EINTRN [F].
- **Tailles de RAM sans source** · P3 ⏸ source · [E] — 256k et 2176k sur STE/Mega STE, Mega STE
  sous 1 Mo : acceptées sans document (barrettes 30 broches, banque minimale probable de 512 Ko).

---

## 4. 🕹️ Logithèque — ce qui doit tourner comme sur la machine

TOS 1.02fr sauf mention ; chemins sous `disks/st/` ou `disks/stx/`. Avant de déclarer un bug :
**vérifier la RAM, puis la ROM** ; les cas tranchés (Captain Blood, Enchanted Land, Cuddly, Rick
Dangerous II, Stardust, Spectrum 512 STE, Blood Money, Arkanoid, Wings of Death…) sont dans
[`docs/CASE_STUDIES.md`](docs/CASE_STUDIES.md) — ne pas les rouvrir.

### Bugs ouverts

| Titre | Prio | Symptôme | Piste |
|-------|------|----------|-------|
| **Lemmings** `[cr BBC][a]` | P3 ◐ | Menu, premier niveau terminé avec un Digger, bilan et présentation du niveau 2 gardés (`lemmings_first_level`, `lemmings_level1_complete`, 0,0 %). | Niveaux suivants (Floater au niveau 2). |
| **Vroom** `[cr Elite]`, intro sous TOS 2.06 | P2 ⏸ matériel | Trame rayée transitoire, 20/1 000 trames, reproduite aussi par Hatari ; la sonde GSTMCU retrouve 230/184 octets. | Mesurer latence VBL et fréquence de la séquence sur STE réel avant tout recalage CPU/GLUE (`tools/probe_vroom_intro_glue.py`). |
| **Switchblade** `[cr Replicants][t +2]` | P3 ⏸ relevé | Graine 8 débloquée par la cadence FDC/DMA ; seule la datation émulée change. | Relever la probabilité de collision sur un vrai ST. |
| **Obsession** (démo v1.1, STE) | P3 ⏸ matériel | La trajectoire et le score divergent après le tir face à Hatari. | Même phase de départ au relâchement nominal. La trace `obsession_ste_launch` isole la fenêtre de divergence. Rejouer le tir sur un vrai STE pour départager. |
| **Shadow Warriors** (2Hot2Handle) | P3 ⏸ média | Version Ocean jouée sans écart (`shadow_warrior_st`) ; le disque 2Hot2Handle manque. | S'il revient, essayer la touche 1. |

Récit, traces et recettes de chacun : [`docs/CASE_STUDIES.md`](docs/CASE_STUDIES.md).

### Campagnes à mener

- **Logithèque jouée** · P2 ◐ — `tools/run_game_replay.py` garde 29 parcours de compatibilité
  contre Hatari (médias originaux, changements de disquette, souris et glisser-déposer) ; le
  diagnostic Magic Pockets est exclu par défaut. À étendre : parties plus longues, disques STE.
  Son : première passe du 2026-11-11 (`tools/compare_sound.py`, enveloppe contre Hatari, 60 s après
  le boot, ST et STE) : 21 et 24 titres sonores concordants, niveau médian 0,985 et 1,0. Parmi les
  muets, `--launch` en ajoute 6 et 7, concordants ; 17 et 16 restent muets une fois lancés, 48 et 46
  n'ont pas de programme à la racine (amorçage ou dossier). Dynamite Dux (0,64) est jugé : son
  morceau dépend de l'angle de disquette tiré au démarrage, les mêmes écritures YM se retrouvent des
  deux côtés selon la graine.
  Un script joystick tient chaque commande plus que la période
  d'interrogation du jeu. Chaque parcours ajouté entre aussi dans la porte d'échange (§ 2).
  Essais du 2026-11-10 : Rick Dangerous et Pang joués (lancés du bureau). Bombjack et Xenon 2
  atteignent le jeu mais divergent au joystick générique (chargement décalé de quelques trames) ;
  New Zealand Story affiche des barres noires, identiques chez Hatari ; Giana Sisters passe par un
  menu D-Bug qu'ESPACE quitte ; Onslaught attend ses touches. Rainbow Islands (Ocean, deux STX)
  exige **4 Mo** : en 4 Mo, disque B à 7000, l'entrée en jeu concorde (0,02 % à 13000), puis la
  partie dérive ; en 1 Mo, NeoST et Hatari se séparent dès le chargement. CarVup passe trainer
  (N), niveau (F1) et instructions à l'identique, puis diverge, même avec `--hatari-delay`.
  Super Hang-On, Nitro, Dynamite Dux et Cybernoid II : en jeu, parties divergentes.
  → `docs/CASE_STUDIES.md`, `docs/SERVER.md`
- **Passe de la collection** · P3 ⭘ — 96 images (`cpu_swap_gate.py --suite collection` : ST, STE et Mega STE) ; A/B du 2026-11-10 identique à
  l'octet sur 185 cas sur 188 ; passe d'angle du 2026-11-04 (5 graines), seul Vroom change de
  sort. À refaire après tout changement de timing. Super Off Road attend son disque de données
  et Chessmaster plante sous TOS 1.62, chez les deux émulateurs.
- **Infinite Live of the Blitter — rangées de O, nuage de points et scroll final** · P2 ⭘ — signalement visuel utilisateur le 2026-11-15 dans NeoST : les lignes/colonnes de « O » tournent, un autre élément semble devenir un nuage de points anormal ; le tout dernier scroll est lisible mais clignote, comportement soupçonné incorrect. Configuration lue dans `neost.cfg` : STE, 2 Mo, TOS 1.62 UK, couleur, quartz PAL, FDC réel, disque `Infinite Live of the Blitter - No Extra (STE 2MB).st`. Les six captures isolées exactes contre Hatari ne contrôlent ni les transitions ni le clignotement, et ne tranchent pas le matériel. À reproduire avec cette configuration ; enregistrer des trames consécutives de l'effet et du scroll, comparer la cadence et les zones texte/points avec Hatari et une capture matérielle. Reprise le 2026-11-15 à la demande de l’utilisateur : images 8000 et 12000 exactes contre Hatari (−2 VBL), écart 0,52 % à 9000. Les motifs et le scroll suspects existent aussi dans l’oracle ; cela ne prouve pas leur fidélité matérielle. Capture DHS ID 393 explicitement issue de Hatari 1.5, donc pas une mesure matérielle. Séquence consécutive vérifiée : trames NeoST 11996–12011, offset fixe Hatari −2, zéro pixel divergent sur les seize trames, variations du texte comprises. Une capture de vrai STE reste nécessaire avant de modifier l’émulation.
  Reprise complémentaire : `INFLIVE.ZIP` contient une version de débogage « Special version for Evil/Dhs ». En AUTO, la scène des O utilise le VDI logiciel ; depuis le bureau TOS (DESKTOP.INF `#Z`), le blitter est utilisé, le bruit au bord droit disparaît et le déroulement accélère. Mais ce lancement provoque une double faute vers la fin dans NeoST ET Hatari, alors que l’AUTO revient au bureau avant 16000 trames. Sous TOS 2.06 UK, le lancement GEM atteint les scènes tardives et revient au bureau avant 14500 trames, sans arrêt CPU jusqu’à 18000 ; cela ne tranche pas le rendu de la scène des O. Conteneur GEM expérimental conservé dans `build/demo-fixes/infinite-desktop.st`, pas installé dans Floppies. Ne pas déclarer l’effet corrigé ni remplacer l’AUTO sans confirmer cette version sur matériel.
- **Punish Your Machine — ordre des plans après deux Espace** · P2 ⭘ — retour utilisateur le 2026-11-15 : deuxième/troisième écran suspect, ensuite affichage déclaré stable, ordre des plans à vérifier. Recette : TOS 1.04 UK, ST, 2 Mo, PAL, FDC réel, Espace aux trames 4000 puis 7500, capture à 9000. Le résultat 2 Mo est identique à 1 Mo ; à 1 Mo il est identique à Hatari à la même VBL 9000. Ne pas prendre cet accord pour une preuve matérielle. L’utilisateur accepte le diagnostic d’accord avec Hatari ; conserver la réserve matérielle sans inverser arbitrairement les plans.
- **Démos du 15 novembre : rendu et couverture à compléter** · P2 ⭘ — Ika I Compofylla : busdisplay CPU corrigé, motifs et texte retrouvés ; confirmer la phase absolue des LOAD sur un ST réel et les effets où un autre maître pilote le bus. Overscan Demos et Suretrip 49% : écarts résolus le 2026-11-18 (retrait gauche standard décalé de 4 px), oracles Hatari posés. LoSTE : divergences Hatari non tranchées (Hatari montre un autre contenu), ne pas aligner sans preuve matérielle. Punish Your Machine : atteindre Best Part Of The Creation (ST Connexion couvert par `punish_your_machine_stcnx` depuis le 2026-12-05) ; Overscan : ajouter les écrans Spectrum 512. Les snapshots conservent le comportement observé, pas un verdict de fidélité. → `docs/TEST_SOFTWARE.md`, campagne du 15 novembre.

---

## 5. 🪜 Harnais et preuve — monter chaque verdict sur l'échelle

Un vert ne vaut que son échelon (`hardware` > `primary` > `rom` > `rtl` > `hatari` > `snapshot`,
[`docs/REFERENCE_LADDER.md`](docs/REFERENCE_LADDER.md)). Au contact du fer, par des relevés de
tiers, au 2026-12-10 : 14 verdicts de bus errors (ST, Mega ST, STE, Mega STE, TT, Falcon dans ses
deux modes de bus), HWTST (Mega STE, horloges), quatre tests BLiTTER de Cyprian jugés sur ses photos,
quatre configurations CoreMark (ST, Mega STE). Ailleurs : 40 étalons `hatari`, 10 `snapshot`,
7 `rtl`, et 48 variantes `rtl` du banc fx68k. Sources, provenances et licences :
[`docs/HARDWARE_SOURCES.md`](docs/HARDWARE_SOURCES.md). **Règle du projet** : un programme ou un
relevé publié librement sans licence se versionne tel quel, avec auteur, source et empreinte
(`disks/etalons/<auteur>/README.txt`) ; exceptions : logiciel commercial, restriction écrite de
l'auteur. Une pièce jointe réservée aux membres d'un forum se rapatrie par l'auteur du projet.

Ordre de ce § : ce qu'on peut brancher tout de suite (5.1), les verdicts à faire monter (5.2), ce
qu'il faut obtenir (5.3), l'outillage (5.4), la tenue des grades (5.5). Les questions sur le
silicium que ces sources tranchent vivent sous leur puce, au § 3.

### 5.1 Juges du fer à brancher — sources A ou B en main, sans permission

- **Fréquence du son DMA du STE (HWTST)** · P2 ⭘ · → `hardware` — [A] tiers, atari-forum t=24862 et t=24853 :
  sur sept STE et Mega STE de six membres, de 50 065 à 50 068 Hz (Jungsi 50 065, devo 50 066,
  wietze 50 065, Cyprian 50 065 à 50 068, bullis1 en NTSC 50 066-50 067, AtariZoll 50 065 et
  50 067), précision annoncée ±4 Hz ([E] par l'auteur, p=229528). Les 49 172 Hz de DarkLord
  viennent d'un Falcon modifié à 95 MHz : hors jeu. Ajouter ce verdict, dans la fourchette, à
  `tools/run_hwtst_loop.py`, qui ne juge aujourd'hui que l'horloge du CPU. Tableau complet des
  relevés : `docs/HARDWARE_SOURCES.md`.
- **Loi de volume du YM2149 de gwEm** · P2 ⭘ · [D → A] — [A] tiers, *Alive* n° 9 (2004) : 16 niveaux d'une
  voie, mesurés à l'oscilloscope Tektronix sur un Mega ST 2. Comparer à `YM2149::dacTable()` (table
  de Paulo Simoes, citée [D]) et consigner l'écart ; valeurs citées avec attribution.
- **Banc OSSC des bordures d'overscan** · P2 ⭘ · [F → A] — page et images versionnées dans
  `disks/etalons/ossc_overscan/` (page personnelle d'Anders Eriksson ; les PNG sont des schémas de
  la trame qui encodent les mesures, pas des captures). [A] tiers, https://ae.dhs.nu/hatari_overscan :
  STfm WS1 à WS4 et STe à 50,03 Hz capturés par un OSSC 0.79 ; bordure gauche 51/48/51/49 px selon
  le wakestate (Hatari 48), droite 41-42 px (Hatari 44), 9 lignes de fond au-dessus de l'image
  (Hatari 0). Réassembler la boucle publiée (`m68k-elf-as` est installé sur le Mac de dev), juger
  d'abord le relatif (écarts entre wakestates, gauche/droite, 4 px face à ST-LOW), puis rouvrir les
  items `flixfull` et `shforstv`.
- **Débits mémoire du TT et du Falcon (NemBench, CoreMark, CENTEK)** · P2 ⭘ · → `hardware` — premiers juges
  `hardware` possibles du TT et du Falcon. [A] NemBench 2.1, Falcon de série (Xerus, atari-forum
  p=212023) : ST-RAM 5,475 Mo/s en lecture et 6,660 en écriture en 2 couleurs, ×0,75 en True Color
  — la contention vidéo que `FALCON_BRINGUP.md` tient en [F] ; TT (t=17970, Cyprian p=463354) :
  ST-RAM 7,867 Mo/s ; le « Falcon 5,345 » du tableau de Cyprian vient d'un Falcon à carte
  Magnum. NemBench 2.1 (Douglas Little, sa référence intégrée est un Falcon de série) est versionné
  dans `disks/etalons/nembench/`. [A] CoreMark de Christian Zietz, versionné dans
  `disks/etalons/coremark/` (Apache-2.0, https://github.com/czietz/coremark/wiki/Results) : ST 1,92 ; Mega STE 16 MHz 2,12 sans cache, 3,62 avec ; Falcon 3,17 à 6,49 selon le
  mode ; TT 7,80 et 8,70. Relire la configuration de chaque ligne avant d'en faire une référence.
  [A] Archive CENTEK (`bench.zip`, R. Czuba) : à citer seulement, publication interdite sans
  accord écrit ; la colonne « F030 » de `CT2SPEED.TXT` est un Falcon à carte CT2A.
- **Banc NemBench automatisé** · P3 ⭘ · → `hardware` — `tools/run_nembench.py` : jouer `NEMBENCH.PRG` (EmuTOS 512, ST haute VGA) sur le Falcon et le TT, lire le tableau à l'écran (police système 8 × 16 reconnue dans la capture, ou valeurs lues en mémoire), comparer ligne à ligne aux relevés de Xerus et du TT. Échelon `hardware`, écarts connus affichés sans échec comme CoreMark.
- **Extraire tout `ASICs-new.zip`** · P2 ⭘ · [D → B] — `tools/setup_silicon_refs.sh` ne garde que `*.pdf`,
  `*.PDF` et `*.txt` : restent dehors `TXL/DWG/SMOD.TXT` (mémo d'avril 1988 : impulsion SINT de
  480 ns, fins de trame — NeoST fait retomber et remonter XSINT au même instant,
  `DmaSound.cpp`), `4081GATE.DOC`, les chaînes des `.DWG` et `SIM/4082C.OPF` (brochage du blitter
  en texte). `4021.pdf` (blitter TA-4021, 1986) est extrait mais cité nulle part. Lire aussi
  `ST4081S.PDF` p. 22 (table du multiplexeur d'adresses, que `CYCLE_ACCURACY.md` cite d'après le
  RTL [D]) et p. 47-49 (« ST TIMING », chronogramme des créneaux).
- **Relevés de tiers** · P2 ◐ · → `hardware` — passe du 2026-11-11 (sources relues par web.archive.org) : bus error à
  64 cycles sur ST/Mega ST (document Atari, appliqué), YM2149 (N. Pomarède, STF : `per`=0 ≡ 1 pour
  le bruit et l'enveloppe, bruit deux fois plus lent que le ton, R13 relance forme et phase —
  concordant), wakestate à froid (Troed, WS3), machines des relevés bus error d'Hatari, HWTST
  (atari-forum t=24862) : horloges CPU de huit machines et son DMA à 50 066 Hz concordants, et
  rapport de vitesse du Mega STE à 16 MHz (2,1816 avec cache, 0,9999 sans) reproduit à 0,0003
  près — `tools/run_hwtst_loop.py`, palier fast, verdict `hardware`. À exploiter : la
  bride BLANK du ST (diodes CR1-CR3, transcription KiCad du schéma C070231). Les notes de Steven
  Tattersall ne contiennent aucune mesure. Un relevé entre en `hardware` s'il nomme machine et
  protocole.
- **Oracles de grade D/E, priorité basse** · P3 ⭘ · [— → D/E] — `div68kCycleAccurate.c` d'ijor (GPL-2.0+,
  cycles exacts de DIVU 76-136 et DIVS 120-156, méthode non dite : [E]) comme oracle dans
  `neost-selftest` ; cible Atari de cputest de WinUAE (`cputest/atari.S`, `makefile.st`, GPL-2.0,
  attendus du cœur UAE : [D]) pour les trames d'exception dans le vrai plan mémoire.

### 5.2 Verdicts à monter d'échelon — étalons `snapshot`, `hatari`, `rtl`

- **`screen/flixfull.prg`** · P3 ⭘ · [F] — NeoST est 4 px à gauche d'Hatari sur toute la ligne, ST comme STE. Écritures et décisions du GLUE identiques (LEFT_OFF + RIGHT_OFF, DE 5 à 463, 230 octets) :
  l'écart est dans la recopie de la ligne. Aucun témoin réel ne dit qui a raison, et le Shifter du modèle n'est pas fiable à ce grain. Tranche : une capture sur machine.
- **shforstv — géométrie matérielle à confirmer** · P2 ⭘ · [F → A] — défilement STF, flash après Espace et désynchronisation STE corrigés (voir CASE_STUDIES). Le retrait gauche STE ratait une écriture après un réveil STOP retardé de 12 cycles par le chemin HBL préarmé. Étalon STE ajouté. Le décalage horizontal statique STF de 4 pixels face à Hatari est résolu le 2026-11-18 : c'était le retrait gauche standard (cf. CASE_STUDIES, « Plein écran : 4 px à gauche »), corrigé par l'algèbre du repère d'A40 et non par alignement, exhibé par Transbeauce 2 et confirmé sur Overscan Demos, Suretrip 49 % et shforstv (0,0 %). Reste [F] : le repère suppose le même retard pipeline après DE sur les lignes normales et left-off ; une capture réelle d'un écran mêlant les deux sous un même motif vertical le trancherait.
- **Étendre les étalons `rtl`** · P2 ⏸ source · → `rtl` — `rtl_low_pal`, `rtl_low_ntsc` et `rtl_med_pal` posés, ce dernier à 0 pixel. Reste ce qui bouge en cours de ligne (palette, fréquence), là où NeoST et le
  modèle peuvent vraiment diverger. Confronter aussi `ST4081S.PDF`. En attente : le modèle date les écritures 3 à 4 cycles trop tôt face à de vraies images (`docs/REFERENCE_LADDER.md`) ; un étalon en cours de ligne contre lui ne trancherait rien sans relevé.
- **`union_demo` à monter en `hatari`** · P3 ⭘ · `snapshot` → `hatari` — référence `snapshot`. `compare_titles` en 1 Mo sans `--fastfdc` concorde, 0,04 % au plus à 3000, 3900 et 6000. L'oracle de l'étalon, en 512 Ko, ne trouve aucune trame exacte dans ±90, avec ou sans `--fastfdc`. Tenter 1 Mo ; une égalité exacte manque peut-être à cause de 46 pixels résiduels, situés sur le scroller du bas : sur certaines lignes, quelques pixels prennent la couleur d'un cran voisin, 43 à la trame 3900. Cause non cherchée. Tenté en 1 Mo le 2026-11-11 : aucune trame identique dans ±90, ni avec ni sans `--fastfdc` ; la plus proche diffère de 5 213 px (avec) et 9 077 px (sans), toutes au bord de la fenêtre. Une fenêtre de ±300 (avec `--fastfdc`) ne trouve rien non plus : l'écart n'est pas un décalage de numérotation.
- **Monter les 10 snapshots** · P3 ⭘ · `snapshot` → `rtl`/`hatari` — `blankline_stop_ste` et `blankline_node_late_ste` sont montés en `rtl`
  (2026-11-12). `freq_switch` et `blankline_*_st` n'ont pas de modèle ST ; `closure` et `overscan_top`
  s'expliquent déjà face à Hatari (A41, définitif pour les 27 px de la ligne 0).
- **A10 — étalons adossés à une ROM Atari** · P3 ◐ — **47 étalons pixel sur 71** tournent
  sans TOS Atari. Les trois `spectrum512_diapo*` restent des SKIP recensés (migration EmuTOS
  réfutée, ne pas retenter) ; leur motif est rendu par `spec512_view`. `union_demo` → ci-dessus.
- **Suite de tests d'Hatari : restes** · P2 ⏸ source — `run_hatari_suite.py` rejoue cycles, blitter,
  bus errors, `cpu`, `gemdos` et `serial`. Reste `screen` (référence PNG au format Hatari) ; `xbios`/`mem_end` hors périmètre. `screen` attend que l'écart de 4 px de `flixfull.prg` soit tranché (§ 5, Instruments, P3 [F]).
- **Écarts MAME [F] à trancher** · P3 ⭘ — MA-1 (remappage RAS/CAS du ST : 4 cas sur 6 diffèrent de MAME, NeoST
  suit Hatari) et MA-20 (FIFO DMA en écriture, 32ᵉ contre 33ᵉ bloc) ; le blitter, la vidéo et le Mega STE de
  MAME ne sont pas dans le clone. → [`docs/MAME_DIVERGENCES.md`](docs/MAME_DIVERGENCES.md)
- **Étalon spec512 en overscan** · P3 ⏸ média — aucune démo libre à bordures ouvertes et palette Spectrum 512
  trouvée (2026-11-12) ; à défaut, un étalon généré à bordures ouvertes, sur le modèle de `make_spec512_test.py`.

### 5.3 Sources à obtenir — matériel, pièces jointes, documents, auteurs

- **Kit de mesure pour les possesseurs de TT, Falcon et Mega STE** · P2 ⭘ *(proposé)* · [F → A] — réunir les cartouches de mesure du TT ([guide](docs/TT_BRINGUP.md#relever-les-alias-sur-une-carte-2--2-mio)) et le [protocole de l'IACK](docs/MFP_IACK_MEASUREMENT.md) en une image disque à lancer sur la machine, qui écrit un rapport (machine, révision, relevés) à renvoyer. Chaque relevé reçu monte des items du § 1 et du § 3 au grade A. Communication publique : constats et mode d'emploi, sans promesse.
- **Pièces jointes atari-forum à rapatrier (connecté)** · P2 ⏸ utilisateur · → `hardware` — introuvables sur les
  miroirs publics (Wayback compris) le 2026-12-10. Par priorité :
  1. HWTST : t=24862 p=229310 (v004), p=229264 (v003), p=229221 (v2A), p=229120 ; t=24853
     p=229092, p=229069, p=229063, p=229009 (photo du quartz 32,02840 MHz) ;
  2. hardscroll de ljbk : t=24855 p=236184 d'abord, puis p=236047, 236038, 235998, 235590,
     235571 (WAKE_UP), 233392 et 233406 (4bit.prg d'origine et V05), 236067, 235779, 235815 ;
  3. tests blitter de Cyprian : t=30908 p=313060, 313181, 313292 (`BLiT_H6a4c`) ; t=11630 p=96197
     (2007, capture d'un STE réel) ; t=24488 p=224344 ; t=26988 p=259999 (débit HOG/BLIT) ;
  4. Falcon : t=45254 p=484606 (`FalconBLiTTER.zip`, source) et les traces OneDrive de p=484654 ;
  5. t=40138 p=412763 (version du blitter, ijor) ; t=46862 p=506829 (`BLITBUG.PRG`) ;
  6. GLUE et overscan : p=76105, fil « 68000 clock cycles table » (programmes de bascules
     d'overscan et relevés sur STF et STE réels, par wakestate : « 44 cases… none of these 24
     work on my STF ») ; p=238938 (début de ligne haute résolution 4 cycles plus tôt sur STE,
     fil à lire : bloqué par Cloudflare en invité) ;
  7. blitter : t=38994, « STE Blitter » (65 accès sur STE, 66 sur Mega STE, à lire) ;
  8. NemBench : p=233999 et p=234074 (capture `Falcon 030 Magnum.jpg`, Falcon à carte Magnum) ;
  9. YACHT (table de cycles du 68000 de Nemesis, 2013) : t=24710 ;
  10. decap du Falcon (mikro) : t=45152, p=486755, p=502155 (photos et netlist du VIDEL et du
      Combel, quand elles seront publiées) ; decap ST d'ijor : item « Pièces jointes des fils
      decap d'atari-forum » ci-dessus (t=29658, t=30241).
  Sans licence déclarée : versionnables tels quels avec attribution (règle ci-dessus). Une fois
  rapatriés : `disks/etalons/<auteur>/` avec `README.txt` (source, empreinte), comme Cyprian.
- **Hardscroll 4 px de Paulo Simoes** · P3 ⏸ utilisateur · `rtl` → `hardware` — fil t=24855, lot final TOSHIFT,
  BEEMOVE0, BEESHFT1/2/3 en p=236184 (affichent le wakestate détecté), pièces jointes réservées
  aux membres (liste ci-dessous) ;
  relevés écrits, wakestate par wakestate, sur les STF de ljbk et de Nicolas Pomarède. Jugement
  qualitatif possible (plans décalés, bandes). NeoST n'a ce sujet qu'en `rtl` (`rtl_lomedlo`).
- **Pièces jointes des fils decap d'atari-forum** · P2 ⏸ utilisateur · [F → B] — l'auteur doit **s'inscrire
  sur atari-forum.com** : les pièces jointes n'y sont visibles qu'une fois connecté, et le site
  refuse les accès automatiques (Cloudflare). Le texte des deux fils est lu (2026-11-26), notes
  dans `~/Downloads/atarist-silicon/atari_forum_decap_notes.md` (hors dépôt). À rapatrier :
  t=29658 (ijor, *ST Chipset decap*) `ShifterReloadControl`, `ShifterClockGen`,
  `ShiftArrayLogic`/`ShiftArrayDetail`, `ReloadCtrl-Low-Start/End`, `ReStabilize`, chronogrammes
  `Low/Mono/Med-ok/bug` (`ShifterSchemWip.zip` est déjà dans `extern/mistery/doc/`) ;
  t=30241 (*MMU schematics WIP*) `C025912-Top`, `MmuClock-075`, `Mmu-Cmpcs`, `Clock-Skew-*`,
  `Shifter-Cs-Delay`, `Ricoh-5GH-Datasheet.pdf`. Ces fils ne traitent ni du bus ouvert ni du
  retard d'IRQ du MFP ; ijor y promet un fil à part sur la gigue du Timer B, à chercher.
- **Documents primaires manquants** · P2 ⏸ source · [F → B] — HD6301 rapatrié le 2026-11-10 (Hitachi, *HD6301/HD6303 Series Handbook*, 1989) ; restent les schémas GLUE/MMU ST et Mega STE,
  schéma du Shifter ST. chzsoft.de consulté le 2026-11-10 : seul le GSTMCU du STE y est.
- **Documents primaires à rapatrier** · P2 ⭘ · [F → B] — manuel Atari du BLiTTER du 25 janvier 1990
  (`web.archive.org/web/2020id_/http://dev-docs.atariforge.org/files/BLiTTER_1-25-1990.pdf` ; il
  dirait que le blitter « will yield to other DMA devices », à vérifier sur le PDF : monterait en
  [B] l'item « DMA externe prioritaire sur le blitter en HOG ») ; ACSI/DMA Integration Guide
  d'Atari (1991, double strobe non modélisé) ; fiche du LMC1992 (TL/H/10789, recueil National
  1995) ; manuels de service du SM124 (répartition verticale en mono : the-st y lit 66 lignes
  au-dessus et 34 en dessous, NeoST suit Hatari et `gstmcu.v:934-1007 @ 4a6db7cc`). Épingler
  chacun dans `setup_silicon_refs.sh`.
- **Auteurs à solliciter** · P2 ⏸ utilisateur · → [A] — constats et demandes, sans engagement public :
  Paulo Simoes (protocole et machine de la table YM 16³ ; ses programmes, sans licence, se
  versionnent avec attribution) ; Cyprian (ses relevés NemBench du TT, ses « good test programs » remerciés par Steem SSE,
  le kit de mesure TT/Falcon/Mega STE ci-dessus) ; Christian Zietz (configuration de ses machines, `blitemu` relevé ou non sur un STE) ; auteur de la page OSSC
  (révision des cartes ; PNG et boucle versionnables avec attribution) ; Rodolphe Czuba (accord
  écrit exigé pour l'archive CENTEK) ; ijor (pièces jointes des schémas Shifter t=29658 et MMU
  t=30241) ; Miro Kropáček
  (netlist et photos du VIDEL et du Combel, https://mikrosk.github.io/decap) ; qq1975b et Xerus
  (configuration exacte de leurs Falcon). Chaque relevé `hardware` nomme la machine exacte : les
  relevés connus viennent souvent de machines modifiées (Magnum, CT2A, Falcon à 95 MHz, VME).
- **Recherches restées sans réponse** · P3 ⏸ source — binaires et licences de HWTST (GemBench 6 : obtenu, « free for personal nonprofit usage only » — joué en local depuis
  `disks/st/gembench/`, non versionné) ; identité de `FRACTAL.PRG` v2 (CENTEK) ; page
  wiki `ST_STE_Scanlines` de Troed et ses traces d'analyseur logique ; documentation des tests
  matériels de Steem SSE et notes de `SSEShifter.cpp` (piste la plus prometteuse) ; fils de mesures
  d'exxosforum hors celui de Cyprian ; atari-forum p=238938 (début de ligne STE 4 cycles plus tôt) ;
  pages de projets de chzsoft.de ; licence EEMBC de CoreMark ; fil d'origine de la table YM de
  Paulo Simoes ; fil EAB où Toni Wilen décrit la vérification de cputest sur le fer ; résultat du
  test de Cyprian sur la lecture du compteur DMA du STE (t=24853) ; relevés de `blitemu`. Aucune
  source trouvée pour : VIDEL et vidéo TT sur moniteur réel, SCSI, IACK des MFP et du SCC, blitter
  du Falcon, port hôte du DSP, vecteurs de test du DSP56001, palette à l'oscilloscope, contention
  DMA/vidéo du ST, LMC1992, RP5C15, disquette libre relue sur un vrai WD1772.

### 5.4 Instruments du harnais

- **Corpus Falcon et TT : téléchargement automatisé** · P2 ⭘ — `run_falcon_demos.py` exige un
  corpus local, reconstruit à la main le 2026-12-10 (39 archives, URL de `docs/TEST_SOFTWARE.md`,
  empreintes vérifiées ; l'API de Demozoo exige désormais une authentification, ses pages sont
  derrière Cloudflare). Ajouter `--fetch DIR` : table archive → URL (miroirs de `TEST_SOFTWARE.md`),
  SHA-256 vérifié, extraction par `cmake -E tar` (lisible, contrairement à `unzip` sur les
  archives Atari), disposition attendue par `TITLES`. Quatre titres (`bragg`, `beams-falcon`,
  `falkenflug`, `super-scaler`) n'ont pas encore d'entrée dans `ARCHIVES`.
- **Corpus : noms de programmes en minuscules** · P3 ⭘ — `falcon/falkenflug/demo.tos`,
  `tt/bragg/bragg256.tos` et `falcon/delta/demo.tos` sont stockés en minuscules ; `TITLES` les
  nomme en majuscules. Passe sur macOS (insensible à la casse), échouerait sur Linux : faire
  chercher le `prg` sans tenir compte de la casse.
- **CoreMark : configurations du wiki à lire dans les messages sources** · P3 ⭘ · [F → A] — les cas
  Falcon de `tools/run_coremark.py` reconstruisent moniteur et résolution ([F]) ; la ligne « TT,
  68030 running at 16 MHz » (7,80) n'est pas jouée. Lire forum.atari-home.de topic 15024
  (msg237339, msg253658) et topic 18603 (msg277265) pour la configuration exacte de chaque ligne.
- **Banc temporel Hatari** · P2 ⏸ IACK — 20 sondes, dont écriture DMA disquette, lecture STX et
  DIVU/DIVS ; le résidu blitter/IRQ Mega STE attend la capture IACK. → `docs/HATARI_MEGASTE_AUDIT.md`
- **Registre des documents cités mais non lus** · P3 ⭘ *(proposé)* — repris de `ledger.json` de
  the-st (122 identifiants stables) : un identifiant par document épinglé dans
  `setup_silicon_refs.sh`, et la liste des documents cités dans le code ou les docs mais jamais
  épinglés ni lus. Contrôle possible au palier fast, comme les ancres.
- **Recensement des grades du code au palier fast** · P2 ⭘ *(proposé)* — aucun outil ne compte
  les crochets de grade : relevé à la main le 2026-12-10 (`src/` et `extern/moira/Moira`) :
  [A] 26, [B] 1 325, [C] 171, [D] 1 064, [E] 40, [F] 410. Écrire `tools/grade_census.py` : compte par
  fichier et par puce, liste des [F] sans « Tranché par » et des citations [D] sans révision (règles
  de `CLAUDE.md`), tendance d'une version à l'autre ; échouer au palier fast si une citation [D]
  perd sa révision. Le tableau des cinq chantiers (en tête) et le kit de mesure s'en serviraient.

> **Les références se bâtissent** : `extern/hatari`, `extern/fx68k`, `extern/mistery`,
> `extern/mame` (les seuls fichiers cités) et `extern/datasheets` sont gitignorés, absents d'une machine fraîche. `tools/setup_hatari.sh` et
> `tools/setup_silicon_refs.sh` les rapatrient à leur épingle.
> → [`docs/HATARI_AUTOMATION.md`](docs/HATARI_AUTOMATION.md)

### 5.5 Tenue des grades — dette de preuve et méthode

- **A43 — dette de preuve** · P2 ⏸ — tout commentaire cite ses références (règle : `CLAUDE.md`) ;
  les 312 citations d'Hatari portent grade et révision. MFP, YM2149, WD1772, ACIA et SCC sont
  confrontés à leurs fiches : ce qu'elles tranchaient seules est corrigé (2026-11-10), les `⚠ [B]`
  restants attendent un relevé sur le fer, ou sont gardés parce qu'un jeu contredit la fiche.
  Restent les GLUE/MMU sans schéma, et le SCC en synchrone, SDLC et DMA.
- **Méthode** · P3 ⭘ *(proposé)* — un registre des questions ouvertes indexant les « Tranché
  par » aujourd'hui dispersés ; une section « ce que ce vert ne prouve pas » par palier ; des
  gardes lues dans l'OS invité (`_frclock` +N±1 par trame, `_gl_apid` non nul) ; deux règles :
  chercher si quelqu'un a déjà mesuré avant de poser un F, et « une source citée n'est pas une
  source lue ». Un accord entre MiSTery et `ST4081S.PDF` n'est pas deux témoins.

---

## 6. 🔌 Extensions — matériel réel, OFF par défaut

→ [`docs/EXTENSIONS.md`](docs/EXTENSIONS.md). Tout a existé sur ST ; rien n'agit sur les étalons.

### Réseau, stockage, ports

- **Imprimante FX-80 : ce qui reste** · P3 ◐ — `io/EscpPrinter` rend le texte et les images
  ESC/P 9 aiguilles (cf. `docs/IMPLEMENTED.md`). Restent : la police de la ROM de l'FX-80 à la
  place de la matrice 5 × 7 générique ([F] ; tranché par un dump de la ROM de caractères) ;
  les caractères accentués (jeux internationaux `ESC R`, table du ST contre table Epson) ;
  les taquets verticaux `ESC B` ; une vraie police de qualité courrier pour `ESC x` ;
  l'espacement proportionnel `ESC p` ; un débit réel optionnel (BUSY tenue le temps d'une
  ligne, à la vitesse `draftCps` du modèle) ; le comportement exact d'une commande absente
  d'un modèle ([F]) ; les manuels de la LX-800 et de la RX-80 pour trancher les trois
  contradictions du manuel de référence (`ESC H`, `ESC Z`, sens de `m` dans `ESC e`) ; l'ACK sur GPIP1 du Falcon ; la sortie PDF multipage ;
  l'imprimante dans le cœur libretro, le web et Android. À essayer sur de vrais logiciels :
  copie d'écran Alt+Help du TOS, 1st Word Plus, pilote `FX80.SYS` de GDOS.
- **Clés cartouche au reset à chaud** · P3 ⏸ source · [E] — gardées depuis le 2026-11-11 sur la foi
  de brochages publiés (START vol. 1 n° 3, ST-Log n° 27 : 40 broches, pas de /RESET). Passe au
  grade B avec un schéma Atari de la carte mère (C070112 pour le 520ST).
- **EWeb ST derrière AERA-Gateway** · P2 ⭘ — navigateur GEM libre (GPL v2) : `gateway/webgate.py`
  lancé seul sur l'hôte, sans Docker (Python standard, avec `aeragate.py` et `translateclient.py` ;
  essayé le 2026-11-11 en boucle locale, requête au format proxy), EWeb dans NeoST (STE 4 Mo,
  STinG + `ENEC.STX`) par le NAT, port 8280. Un site en HTTP simple se passe de passerelle.
  EWeb 1.0 (`EWEBST.PRG`) a affiché le 2026-11-11 une page HTTP d'un serveur local (titre, styles,
  liste, tableau), sur STE 4 Mo, EmuTOS 256 Ko, monochrome. Recette : image ACSI (`make_hd_image.py
  --no-driver`) portant EWeb, `AUTO`, `STING` et `EMUDESK.INF` avec `#Z` — le `--gemdos` occupe le
  port cartouche de l'EtherNEC, EmuTOS démarre sur C: dès qu'un disque est là, EWeb refuse la basse
  résolution. Restent : un lien cliqué, la passerelle et un site HTTPS, puis un test (EWeb non versionné).
  → <https://yaary.music/software/atari-st/eweb/>
- **NetUSBee : validation MiNT et matériel** · P3 ⭘ — USB4TOS vérifié (HID + disque) ;
  restent FreeMiNT, capture du latch des différentes cartes, timing électrique et ITL/isochrone.
  → [`docs/NETUSBEE.md`](docs/NETUSBEE.md)
- **RTL8019AS : restes sans preuve** · P3 ⏸ source · [F] — contenu de la 93C46 du NetUSBee
  (IRQ/E-S/média/duplex lus 0) et 93C46 non modélisée (EEDO=0 : le programmeur d'EEPROM d'Atari.org
  ne tourne pas), registres réservés lus 0, FIFO, durée de l'auto-load, HLTCLK mode 2, TSR bits 5/1
  et RSR bit 3 (fiche contradictoire p. 10/14). Tranché par : un dump de la page 3 et de la 9346
  d'un vrai NetUSBee. La fiche LS003.8 tranche le reste depuis le 2026-11-12.
- **NAT : correctifs à remonter dans POM2** · P3 ◐ — cache DNS positif à 60 s et vidé au reset de la carte :
  porté sur la branche POM2 `nat-dns-cache-from-neost` (`9e15c67d`, non poussée). Reste à la fusionner dans
  POM2, puis à reprendre la révision au `extern/nat/README`.
- **STinG, premier run en échec DNS** · P3 ⭘ · [F] — `err -17` au tout premier `--slirp` du 2026-11-04, puis 4 succès d'affilée, alors que le `--slirp-selftest` en ligne passait juste après. Le filtre de l'hôte reste la piste la plus simple, sans preuve. À regarder si l'échec revient, avec `NEOST_SLIRP_TRACE=1`, qui trace désormais le DNS (RCODE, délai) et les SYN/RST d'un vrai STinG. Essayé le 2026-11-12 sur quatre premiers runs : non reproduit (581 ms à froid). `err -17` = toute réponse DNS inutilisable, REFUSED compris.
- **Modem / STinG** · P3 ◐ — installation documentée (`docs/TEST_SOFTWARE.md` § 4 quater). Banc SLIP de bout
  en bout bloqué : `SERIAL.STX` absent (archive STinG 1.26), pas de pair SLIP côté hôte (piste : un numéro
  réservé du modem vers le NAT intégré), composeur de STinG.
- **Banc STinG → theoldnet.com** · P3 ⭘ — le site répond 403 à une requête sans User-Agent depuis 2026-11 :
  ajouter un User-Agent à STGTEST ou changer de cible ; les docs qui attendent « 200 » sont à revoir.
- **Passerelle intégrée au NAT** · P3 ⏸ décision — relais TLS côté hôte pour HTTP, IMAP, SMTP et
  FTP, aux ports des clients AERA ; les services lourds (images, scripts, PDF) restent à une
  AERA externe. Lire d'abord le protocole d'EWeb sur le fil, avec la vraie passerelle.

### Station MIDI
Cas visé : le ST mène la séance (Cubase, Notator), un Mac porte les AU/VST. La sortie est au
niveau (gigue σ 0,4-1,7 ms, `run_midi_sequencer.py`).
- **Interfaces multi-ports** · P3 ⏸ source — C-Lab Unitor, Steinberg Midex : la clé Unitor-N est émulée, pas
  les boîtiers. Aucun protocole publié (ni Hatari ni MAME ne les émulent). Débloqué par un schéma [B], un
  relevé de carte et de PAL [A], ou le pilote Unitor/M.ROS capturé en mémoire [C]. → `docs/EXTENSIONS.md`
- **Synchro SMPTE/MTC** · P3 ◐ — MTC tiré du transport du ST vers les sorties hôtes (`midi_mtc=`), éprouvé en
  selftest. Restent l'essai contre un logiciel hôte réel et le SMPTE de l'Unitor (même blocage que ci-dessus).
- **ALSA : identifiants réels** · P3 ⭘ — l'identifiant stable `alsa:<adresse USB>/<port>` est compilé (syntaxe
  vérifiée contre alsa-lib 1.1.3), jamais exécuté : `--midi-list` sur un Linux avec deux claviers identiques.
- **Port virtuel sous Windows** · P3 ⏸ décision — Windows MIDI Services évalué le 2026-11-12 : héberger un
  port exige le SDK C++/WinRT et un runtime séparé, hors MinGW ; ne pas implémenter. Les paires de bouclage
  de *MIDI Settings* (ou loopMIDI) suffisent, à confirmer sur un vrai Windows.
- **Anneau MIDI** · P3 ◐ — réception headless cadencée et saisie du pair dans le GUI (page MIDI, `midi_net=`)
  livrées ; reste un test à deux nœuds (un seul processus, bloqué par A33, § 9).

---

## 7. 📦 Livraison et interface

*Après la 0.6.5 : idées relevées le 2026-11-13 dans [BMAtariST v0.1.1](https://github.com/jhonnaker1/bmatarist/releases/tag/v0.1.1)
(Hatari non modifié, bare metal sur Raspberry Pi avec Circle, GPL-3.0 comme NeoST).*

- **Disquettes `.zip`, `.7z` et `.gz` sur le web et Android** · P3 ⭘ — le GUI de bureau et la
  borne les montent depuis le 2026-11-26 (`util/ArchiveDisks`) ; la page web et l'APK n'en
  montent pas encore. Le web extrairait dans son FS (ou IDBFS, item suivant) ; Android
  passerait `archiveCacheRoot` à `scanDiskImages` comme la borne.
- **Web : le travail des étudiants survit au rechargement** · P2 ⭘ *(proposé)* — C:/D: et
  les disquettes déposées vivent dans le FS de la page ; l'export `.zip` et la garde de
  départ protègent, mais un onglet fermé par erreur perd la séance. Garder `/hd` dans
  IndexedDB (IDBFS) entre deux visites, avec un bouton pour l'effacer (poste partagé).
- **Retour du cours d'assembleur (issue #45)** · P2 ⏸ retour — Devpac 3 et MonST sous
  EmuTOS en C:/D: dans la page publique : ni testés par nous (logiciels commerciaux), ni
  confirmés par l'enseignant. Ne pas en faire une réussite avant son retour. Le 2026-11-24 :
  réponse de l'issue corrigée (lien de cours, `neostReady`) et enseignant contacté
  directement avec une offre d'aide ; le paquet publié passe `--only hdui,statedisk,gemdos`.
- **Vérifier un état sauvegardé juste après l'écriture** · P3 ⭘ — le relire et contrôler son CRC
  (déjà vérifié au chargement) ; un état raté est supprimé et le menu le dit, comme BMAtariST 0.1.1.
- **Format `.scp` (SuperCard Pro, flux magnétique)** · P3 ⭘ — lu par BMAtariST via Hatari ; NeoST lit
  `.st/.msa/.dim/.stx/.ipf`. Confronter au modèle FDC des `.stx`.
- **Borne Pi : écran calé sur la fréquence du ST** · P3 ⭘ — passer l'écran à 50/60/71 Hz (KMS sous
  Linux) et rythmer l'émulation sur ses rafraîchissements, pour un défilement sans à-coup ;
  `AudioPacer` garde déjà le son en phase. BMAtariST le fait sur Pi 4/5.
- **Borne Pi : joysticks câblés sur le GPIO** · P3 ⭘ — vraies manettes d'arcade sur le connecteur du Pi
  (libgpiod), en plus des manettes USB.
- **Retour arrière : essais à la main** · P3 ⭘ — livré dans le GUI de bureau, le web et
  Android (2026-11-11), jugé par `--rewind-test` ; le GUI réel recule aussi (`--rewind-at N`).
  Le bouton *Back* du web a reculé deux fois dans Chrome sans écran, piloté par CDP (refus
  éteint, anneau vide, puis deux pas). Restent à presser Ctrl+Alt+R au clavier, et `REWIND`
  sur un téléphone : Android n'est que vérifié à la syntaxe, l'APK se construit en CI.
- **Android : clavier physique sur un appareil réel** · P3 ⭘ — clavier (US et FR) et page ROM
  (quatre EmuTOS, choix persistant) exécutés sur l'émulateur arm64 API 36 le 2026-11-12. Reste un
  vrai clavier physique (couche `.kl/.kcm`, disposition AZERTY choisie dans Android), jamais exercé.
- **Paquets Linux sans MIDI ALSA ?** · P2 ⭘ — ni l'image bionic (`Dockerfile.bionic`) ni bookworm
  (`build_in_bookworm_arm64.sh`) n'installent `libasound2-dev` : les AppImage partent sans doute sans MIDI
  hôte. La CI compile ALSA depuis le 2026-11-12 (job GUI) ; ajouter le paquet aux images et vérifier.
- **AppImage : métadonnées AppStream** · P2 ⭘ — livrer `usr/share/metainfo/*.metainfo.xml` dans
  l'AppImage : le catalogue [appimage.github.io/NeoST](https://appimage.github.io/NeoST/) y prend
  description, capture d'écran choisie (la sienne vient d'un test automatique) et lien de don éventuel.
- **AppImage : mise à jour par AppImageUpdate** · P3 ⭘ — inscrire l'information de mise à jour
  (`gh-releases-zsync|habib256|neost|latest|NeoST-*-x86_64.AppImage.zsync`) et publier le `.zsync`
  avec chaque release (`appimagetool -u`), conseil du même catalogue.
- **AppImage autonome, sans la glibc de l'hôte** · P3 ⭘ — aujourd'hui glibc ≥ 2.27 (image bionic).
  Le catalogue conseille d'embarquer la glibc et son chargeur, ou le runtime statique actuel ; ⚠ ce
  runtime static-pie est refusé par AppImageLauncher, d'où l'épingle de l'ancien
  (`packaging/linux/make_appimage.sh`) : trancher avant de changer.
- **Borne Raspberry Pi « bare metal » : NeoST sur Circle** · P3 ⏸ A12 + cœur — remplacer Hatari par
  `neost_core` dans le cadre de BMAtariST : sa frontière matérielle tient dans `src/host.h` (image RGB565,
  son 16 bits, touches USB, souris, manettes), Hatari s'y branche par `src/port/`. À lever : `EmuFiber`
  (mode sans fibre du web), `std::filesystem` absent de newlib, et d'abord la VITESSE de NeoST sur un
  Pi 4/5 (A12). Leur simulateur PC permet de mettre la couche au point sur Mac.
  Même frontière que le cœur libretro (ci-dessous) : son démarrage partagé et ses entrées neutres servent les deux.
- **A12 — validation des paquets sur machines hôtes** · P1 ⏸ matériel — macOS arm64 passé (sauf
  le pas visuel en session graphique). Restent les pas 3 à 5 pour **Raspberry Pi** (aucun
  budget temps réel mesuré), **Windows** (jamais lancé hors CI), **APK** (QEMU seul) et
  **Linux**. Ne dit rien de la fidélité. Le budget temps réel est à remesurer sur
  le cœur de la 0.7.0 (§ 9). → [`docs/HW_VALIDATION.md`](docs/HW_VALIDATION.md)
- **Passe d'usage interactif du GUI** · P2 ⏸ session humaine — le GUI n'est couvert que par une
  capture au boot et trois assertions d'arguments. Même famille qu'A12.
- **Carte de chaleur : gestes hors de portée du harnais** · P3 ⏸ session humaine — le harnais
  (`tools/run_heatmap_gestures.py`, 118 vérifications) pilote molette fractionnaire, rafale
  inertielle, défilement horizontal, AZERTY simulé, ancrage, taille et chaque bouton cliqué à sa
  place. Restent pour une main : la cadence de double-clic du système (ImGui garde 0,30 s, GLFW
  ne lit pas le réglage de l'OS) ; les phases et le pincement d'un vrai trackpad (GLFW ne livre
  que des deltas) ; une vraie disposition AZERTY de l'OS (le harnais remplace `glfwGetKeyName`) ;
  l'ancrage par glisser d'une barre de titre sur les cibles d'ImGui (le harnais ancre par
  `SetNextWindowDockID`).
- **Carte de chaleur : cellule à l'octet** · P3 ⭘ — la cellule est le mot (`HeatMap::kCellShift`) ;
  un accès octet allume le mot entier. Passer à l'octet double la mémoire des pages et le nombre
  de cellules des tests ; à décider sur un cas où le mot trompe.
- **Carte de chaleur : 68030** · P3 ⭘ — les lectures servies par le cache de données du 68030
  ne sont pas vues, et l'exécution est datée à l'adresse logique quand la PMMU traduit. Un mot
  d'extension réécrit alors qu'il est déjà dans le cache d'instructions est mesuré tel qu'en
  mémoire (longueur Exec, [F] dans `Cpu68k.cpp`).
- **Débogueur du 68030 et du DSP : restes** · P3 ⭘ — les vues *Chips* et `--inspect-at`
  sont faites ([DEV.md](DEV.md#débogage-headless-loutil-n1)), le désassembleur lit l'adresse
  logique à travers la PMMU et `--regs030` trace les registres du 68030 (2026-12-05). Restent :
  reprise d'un arrêt du DSP qui ne
  perturbe pas la datation 68030/DSP, et 68030 arrêté à la date de l'arrêt du DSP (il s'arrête
  aujourd'hui là où le DSP est rattrapé, jusqu'à une trame plus tard) ; vue mémoire de la palette du VIDEL et des FIFO du
  Crossbar ; le harnais `--heat-at` ne vise pas un `InputScalar` ni un `CollapsingHeader` par
  `item` (clic sur le libellé), ni un `BeginCombo` sous un onglet de *Chips* (ID pris sous la pile
  de l'onglet), recours à `win X Y`.
- **Carte de chaleur à travers le retour arrière** · P3 ⭘ — reset, reconfiguration et tout
  chargement d'état effacent la carte ; la garder par instantané de l'anneau coûterait une copie
  par pas.
- **Notarisation macOS** · P2 ⏸ décision (99 $/an) — `.app` scellé ad hoc ; manque Developer ID.
  Signature du `.zip` Windows écartée (token HSM, SmartScreen = un clic). Une future
  intégration JIT nécessitera de revoir le hardened runtime (`allow-jit`). → `docs/RELEASE.md`

### Cœur libretro

Le **cinquième frontend** existe depuis le 2026-11-25 : `src/libretro/neost_libretro.cpp`
(`-DNEOST_PIC=ON -DNEOST_BUILD_LIBRETRO=ON`), zoom adaptatif par la géométrie, options en
catégories (anglais, français), copies privées des disquettes, archives `.zip`/`.gz`,
chargement accéléré, machine automatique, autorun des disquettes non amorçables,
disquettes sœurs, ports clavier et souris du netplay, shaders slang, archives `.7z`, module
macOS universel ; depuis le 2026-12-03, clavier virtuel et aide, mappage des boutons et
profils par jeu, triches, options du joueur, shaders GLSL et sortie RF. Jugé par `tools/run_libretro.py` et `tools/check_slang.py`, en CI (job
« Cœur libretro ») ; un zip par hôte sort de `release.yml` (jobs `libretro*`). État et
règles → [`docs/LIBRETRO.md`](docs/LIBRETRO.md) ; guide → `packaging/libretro/README.md`.

- **Coût des états du Falcon dans RetroArch** · P2 ⭘ — le bureau Falcon 4 Mio
  a été mesuré avec le frontend de banc sur Mac. Mesurer l'anticipation et le
  retour arrière en jeu dans RetroArch. [Mesures](docs/LIBRETRO.md#mesure-sur-atari-st)
- **Écarts avec hatariB** · P2 ⭘ — comparer le séparateur et les protections à
  bits faibles sur un Atari avec lecteur réel. NeoST rejoue les variations
  enregistrées par le CTR et applique la convention CAPSImg aux courtes zones
  faibles stables dans les champs de données au CRC déjà faux.
  Le déclenchement local par rcheevos est validé. Un essai connecté attend un
  ensemble de succès Atari ST publié. Comparer les démos contre le matériel pour la fidélité.
  [Comparatif libretro](docs/LIBRETRO.md#comparaison-des-cœurs-libretro)
- **Bancs libretro Mega STE, TT et Falcon** · P3 ⭘ — le relevé au bureau couvre
  NeoST et hatariB. Sur le cœur Hatari historique, aligner la géométrie du
  Falcon et mesurer le moment de l'arrivée au bureau sur TT et Falcon.
  Ajouter des séquences jouées et des mesures des sorties audio par machine.
  [Mesures au bureau](docs/LIBRETRO.md#bureau-sur-mega-ste-tt-et-falcon)
- **Réglages fins de hatariB** · P3 ⭘ — le banc confirme 8 Mio contigus sous
  hatariB. Identifier une configuration réelle de 8 Mio de ST-RAM, ou modéliser
  séparément la mémoire des cartes d'extension ST/STE. Vérifier les choix de
  fréquence CPU par carte mère ou carte d'extension avant de les proposer.
  [Options de hatariB](https://docs.libretro.com/library/hatarib/#core-options)
- **RetroArch : options TT et Falcon avec médias réels** · P3 ⭘ — le frontend
  de test libretro monte deux disques SCSI et un CD sur TT, puis un disque IDE
  et un CD ATAPI sur Falcon. EmuTOS voit les partitions et reprend les états.
  Les commandes CD et l'audio passent dans le banc 68030. RetroArch 1.22.2 sur
  macOS monte les mêmes combinaisons. Reste la lecture et la persistance depuis
  le bureau GEM avec les pilotes et sorties audio choisis.
  [Guide libretro](docs/LIBRETRO.md)
- **Le module dans un vrai RetroArch : Pi, Android, Windows, Linux** · P1 ⭘ — passé le 2026-11-25
  sur **macOS** (RetroArch 1.22.2 Metal, M1, `tools/retroarch_try.sh`) : chargement natif,
  autorun de Bubble Ghost (STX), options en français, géométrie 320 × 200 à 1,6 annoncée
  d'emblée, préréglage `presets/NeoST/NeoST.slangp` chargé seul et ses 5 passes compilées
  sous Vulkan (MoltenVK) et Metal, captures F8 avec lignes de balayage et courbure. Restent
  les autres hôtes, le pilote GLES (Pi, Android ; les `.glslp` générés sont livrés depuis le
  2026-12-03, jamais essayés sur l'appareil), et l'anticipation et le retour arrière joués
  à la main. Sous macOS, `--max-frames-ss` ne capture rien (Vulkan
  comme Metal) : capturer par F8 en jeu. Le pilote **Metal** de RetroArch (1.22.2, macOS)
  ralentit tout, accélération du chargement coupée comprise, sauf bouton du touchpad tenu
  (Cocoa fait alors tourner sa boucle autrement) ; Vulkan charge seul. Défaut de RetroArch,
  pas du cœur : la notice conseille Vulkan. Le pilote **gl** (contexte 2.1 de macOS) a montré
  le 2026-12-05 que les `.glslp` ne compilaient pas (`#version 130`, corrigé : plus de ligne
  `#version`, validé par `check_glsl.py` seulement) ; effet à l'écran à revoir, et la fenêtre
  gl y est tombée à 0 % de CPU après ~3 min (Falcon sous EmuTOS, bureau jamais atteint avec ses
  icônes). Depuis le 2026-11-26, chaque run de
  `release.yml` laisse un zip prêt à copier par hôte (Linux x86_64 et arm64, macOS
  universel, Windows x86_64), joué par le banc sur son hôte. Depuis le 2026-12-07,
  le paquet Android ARM64 démarre et reprend un état avec un frontend de test dans
  l'émulateur Android 16. L'installation et le jeu dans RetroArch restent à valider.
- **Publier les paquets libretro** · P3 ⏸ décision — pas de sortie libretro pour l'instant
  (auteur, 2026-11-26) : les zips `NeoST-libretro-*` restent des artefacts du run, écartés de
  `publish` (qui compte 8 paquets). Rien de public sur le futur cœur 68000 dans leurs notes.
- **Machine automatique : au-delà du son DMA** · P3 ⭘ — la détection repose sur
  `mmioNeedsBetterMachine` (son DMA, joypads, blitter, SCU, SCC, cache). Un jeu STE qui
  teste le matériel par la valeur lue (sans faute) reste sur ST : « STE » dans le nom (mot
  isolé ou `(STE)`), ou l'option. Recenser les titres de la collection qui le font.
- **Campagne : un classement qui voit les écrans « insérez le disque B »** · P3 ⭘ *(proposé)* —
  `tools/libretro_corpus.py` classe « noir » un écran presque noir à texte sombre : Epic et
  Golden Axe (2026-11-26) y finissent, fidèles, faute de disque 2 (`docs/CASE_STUDIES.md`).
  Insérer la disquette suivante de la liste (R3) et taper Return quand l'image se fige,
  ou relire la planche (`--sheet`).
- **Shaders : le bureau rattrape le module** · P3 ⭘ — `CrtEffectStack` n'a ni la passe de
  câble ni le halo, que le slang a repris de POM2 ; et le choix automatique du moniteur
  (SC1224/SM124 selon la hauteur) n'existe qu'en slang. Une seule source pour les deux.
- **Clavier : une table de position neutre** · P3 ⭘ *(proposé)* — GLFW (`StKeys.cpp`) et
  Android ont chacun leur table touche → scancode ST ; libretro en ajouterait une troisième
  (`RETROK_*`). Une table indexée par position (usage HID USB), chaque frontend n'y branchant
  que sa traduction.
- **Android : bruits du lecteur** · P3 ⭘ *(proposé)* — `audio/DriveSoundMix` (cœur, PCM
  sans bibliothèque) les rend déjà pour le cœur libretro ; l'APK n'a qu'un flux SDL et ne
  les joue pas. Le brancher comme `neost_libretro.cpp` (événements des trames entendues,
  moteur suivi par trame).
- **Retour arrière : franchir les écritures STX** · P3 ⭘ *(proposé)* — depuis le 2026-11-25,
  une copie de média porte l'overlay d'écriture d'une STX/IPF (format `.wd1772`) et
  `restoreMedia` le rejoue : le retour arrière (`core/Rewind.cpp`) pourrait reculer au-delà
  d'une sauvegarde de jeu au lieu de vider son anneau (`stxWrites`). Changer la règle et
  le cas `--rewind-test` qui la garde, sur le GUI, le web et Android ensemble.
- **Campagne IPF** · P2 ⏸ médias — un seul titre IPF validé (*Hammerfist*). Passer un lot
  d'IPF fourni par l'auteur au boot et au premier écran de jeu, noter ce que l'absence de
  DPLL pendant l'émulation fait tomber. Préalable à toute annonce « IPF sans capsimg ».
- **Trame émulée : l'écart avec hatariB** · P2 ⭘ — le relevé du 2026-12-07
  (`docs/LIBRETRO.md`, « Nouveau relevé au bureau GEM ») donne l'avantage à NeoST
  PGO+LTO sur le bureau stabilisé du ST 1 Mio. En course dans *Vector Rally* sur STE,
  le raccourci de lecture RAM ramène NeoST PGO+LTO à 1,044 ms face à 0,746 ms
  pour hatariB (même disquette). Après optimisation du Shifter, `NeostMoira::sync`
  cumulait 12 % de temps propre dans *Vector Rally* et 9 % dans *Obsession*.
  La boucle d'arbitrage blitter sortie de `sync` fait gagner de 1 à 3 % sur
  les deux jeux. Reste à comparer l'anticipation au bureau stabilisé et à
  mesurer le cœur `hatari`.
  [Profils](docs/LIBRETRO.md#synchronisation-cpu-dans-vector-rally-et-obsession)
- **Module PGO+LTO : Linux et Windows** · P3 ⭘ — le paquet macOS sort de
  `tools/build_libretro_pgo.sh` depuis le 2026-12-03 (14 à 24 % par trame émulée, états
  identiques au module -O3 ; le job n'a pas encore tourné en CI). Linux (GCC :
  `-fprofile-generate`/`-use`, ou passer le job à clang) et Windows (MinGW) restent en -O3.
  Depuis le 2026-12-10, `packaging/pgo_build.sh` fait ce travail pour les paquets de bureau
  (GCC et clang, contrôle des profils) : le réutiliser pour le module.
- **Module libretro : entraînement PGO sans TT ni Falcon** · P2 ⭘ — `tools/build_libretro_pgo.sh`
  n'entraîne que `--machines st,ste` (`libretro_bench.py`) : le 68030, le VIDEL et le DSP y sont
  compilés comme du code froid, comme l'étaient les paquets Pi avant le 2026-12-10 (PGO de
  bureau : −7 % sur Sonolumineszenz avec l'ancien parcours, −26 % avec les charges Falcon,
  `docs/PERFORMANCE.md` § 8). Ajouter TT et Falcon (EmuTOS 512) et une démo DSP à l'entraînement.
- **PGO ou LTO pour la page web et l'APK** · P3 ⭘ — seuls les paquets de bureau et le Pi sont
  compilés avec profil. Web (Emscripten) et Android (NDK clang) restent en `-O3` : leur
  entraînement demanderait un navigateur ou un appareil. Le LTO seul se passe d'entraînement et
  vaut −6 % sur ce Mac (clang) : l'essayer d'abord, en mesurant la taille du `.wasm` et de l'APK.
- **Jagpad, palettes et adaptateur parallèle : témoins** · P2 ⭘ — les périphériques du lot
  d'entrées (2026-12-02) compilent et se règlent, mais aucun programme ne les exerce. La
  matrice du Jagpad (boutons, directions) et le câblage de l'adaptateur sont sourcés depuis
  le 2026-12-03 par une mesure tierce sur vrai STE (JOYTEST) ; le pavé numérique et les
  rangées en parallèle n'ont qu'un document tiers (FAQ des ports étendus, 1996) ; les
  palettes restent sans source. À faire : jouer `JOYTEST.TOS` (MIT,
  github.com/stephane-perez/joystick-tester) au banc et lire son écran, puis un titre réel
  par périphérique et des profils vérifiés sur les jeux (les deux livrés ne le sont pas).
- **Clavier virtuel : essai dans RetroArch et sur Android** · P2 ⭘ — L3 long, deux doigts,
  souris vue comme pointeur, lisibilité sur téléviseur, moyenne résolution (non capturée),
  son pendant la pause de l'aide. Avec le Jagpad au joueur 1, L3 n'ouvre plus le clavier :
  il faut lui lier un bouton ; la section « On-screen keyboard » de l'aide dit toujours
  « Select, L3 : Close » quand L3 est relié à autre chose.
- **Clavier virtuel : géométrie cotée et légendes** · P3 ⭘ — remplacer les largeurs de
  mémoire (grade E) par une photo cotée du clavier ST (aucun dessin coté trouvé en ligne
  le 2026-12-03) ; lire la langue du clavier dans la
  NVRAM pour les TOS multilingues au lieu de la première table de la ROM.
- **Shaders GLSL et `neost-rf` sur un vrai pilote** · P2 ⭘ — la branche GLES 2 des `.glsl`
  (la seule que RetroArch prend sous GLES, GLES 3 compris, depuis le retrait de `#version` le
  2026-12-05) n'est que compilée par glslang ; le job CI « Rendu slang contre GLSL » n'a jamais tourné ;
  `neost-rf` demande du `highp` en fragment (faux sur un Mali-400) et son coût sur un Pi
  n'est pas mesuré. Le manuel de service du 520ST/1040ST et le schéma C070231 (feuille 3)
  établissent le quartz couleur séparé (4,433618 MHz en PAL), sa boucle à phase asservie
  et les 283 périodes par ligne (2026-12-03) ; restent de grade F les filtres du
  téléviseur et l'avance de phase à 60 Hz.
- **Module sans coroutine : confirmer le choix** · P2 ⏸ décision — depuis le 2026-12-03 le
  module joue `runFrame` sans `EmuFiber` pour que `retro_serialize` ne soit jamais refusé ;
  un blit HOG de plusieurs trames tient alors un seul `retro_run` plus longtemps. Mesurer
  la pire trame sur les titres à longs blits et confirmer ou revenir à la coroutine.
- **Netplay d'un contenu GEMDOS** · P2 ⭘ — l'état d'un programme ou d'un dossier monté en
  C: porte des chemins et des dates de fichiers de l'hôte : l'invité le refuse.
- **Cadrage d'un invité qui rejoint** · P3 ⭘ — l'invité cadre l'image autrement pendant
  environ deux trames ; l'émulation est identique, mais le cadre sert aussi aux coordonnées
  du toucher : un toucher juste après la jonction pourrait désynchroniser.
- **État refusé pendant la lecture de l'INF** · P3 ⭘ — une sauvegarde est refusée durant la
  trame où le bureau lit l'INF du démarrage automatique (disquette comme lecteur monté) ;
  RetroArch coupe alors l'anticipation.
- **Profils d'entrée relus à chaud** · P3 ⭘ *(proposé)* — `system/neost/input_profiles.txt`
  n'est lu qu'au chargement du cœur.
- **Android : bits joystick nommés** · P3 ⭘ *(proposé)* — `readPad` (`main_android.cpp`) compose
  l'octet en littéraux ; `io/StJoyBits.hpp` les nomme désormais sans GLFW.

---

## 8. 🧱 Dette d'architecture et de documentation

Issue de l'audit du 2026-08-27 et des revues suivantes ; le soldé est au `CHANGELOG.md`.
Le suivi de `src/core/Cpu68k.cpp` figure au § 9.

- **A38 — tenue du registre** · P3 ⭘ — `tools/fast_guards.json` inscrit les étapes du palier
  `fast` ; consigner chaque vrai déclenchement dans le commit qui corrige le défaut.
- **A39 — modules jamais audités** · P3 ◐ — `src/net` relu le 2026-11-11 ; le bac à sable GEMDOS est jugé
  couche par couche depuis le 2026-11-12 (`--gemdos-selftest`, 30 cas : normalisation, parseur, garde
  terminale, liens pendants et intérieurs). Reste à désigner le prochain module jamais audité.
- **Idées d'architecture de the-st** · P3 ⭘ *(proposé)* — ses 19 décisions d'architecture
  (`docs/adr/` du dépôt the-st, chacune avec les alternatives écartées) méritent une relecture
  face à l'ordonnanceur de NeoST : un seul oscillateur et un seul domaine de temps en ticks
  entiers (ADR 0001), une ligne de temps par puce (0003), des « fils » entre puces en journaux de
  valeurs qu'on ne fait qu'allonger (0004), l'ordre d'arrivée pour deux événements au même
  instant (0007), « le cœur est le silicium » (0015). Principe affiché : une règle enseignable
  vaut mieux qu'une table de cas particuliers. À lire pour ce qui rendrait NeoST plus simple ou
  plus sûr (déterminisme, états), sans changer d'architecture sans gain mesuré.
- **Copie de NeoST embarquée par the-st** · P3 ⏸ utilisateur — the-st versionne un instantané
  de NeoST (`neost/`, `da4eb23d` du 2026-10-28) comme implémentation de référence, aux côtés
  d'Hatari et de Steem SSE. Cet instantané contient encore `disks/BRUCE LEE - ATARI ST.zip`,
  image de jeu commercial retirée de NeoST depuis (`d076ca04`). À l'auteur de décider s'il le
  signale (constat seulement, sans engagement).

### Garde-fous (à NE PAS faire)
- **Croire que la liste se vide** : auditer coûte une journée, réparer des semaines. Arbitrer
  explicitement entre « ouvrir » et « fermer » à chaque session.
- **Combiner A9 + A32 (ou tout chantier structurel) en un « grand refactor »** : un à la fois,
  filet de test posé AVANT.
- **Patcher `extern/moira` sans le consigner** : le cœur officiel est en place depuis la 0.7.0
  et se patche quand un correctif l'exige ; chaque patch ajoute sa ligne dans
  `docs/CPU_SWAP_GATE.md` et `extern/moira/NEOST_VENDOR.md`, et rejoue la porte (§ 2).
- **Supprimer une branche d'exécution sur une intuition** : précédent A34, tranché par la mesure.
- **Compenser pour égaler un oracle** : ni les délais du blitter pour absorber le résidu IACK,
  ni les bords STOP_MIDDLE, ni `closure` passé en `hatari` (A41), **ni Moira ajusté pour égaler
  fx68k** : un écart du banc se tranche à une source plus haute ou reste écrit.
- **Garder un contrôle par un autre contrôle** : A38 ne se traite pas avec un 18ᵉ outil.
- **Recopier un frontend dans le cœur libretro** *(proposé)* : il passe par les recettes de
  `Machine` (`switchTos`, `armAudioClocks`, `setJoysticks`…) et les états autonomes ; s'il lui
  manque une recette, elle va dans le cœur, pour tous. Et jamais de `libretro.h` dans `neost_core`.

---

## 9. 🔁 Validation du port et questions du 68000

La migration vers le Moira officiel est engagée depuis le 28 novembre 2026.
Le pin, le contrat et les contrôles sont dans le [plan](docs/MIGRATION_MOIRA_070.md).
Pour chaque import, comparer les adaptations à `extern/moira/NEOST_VENDOR.md` et
rejouer la porte (§ 2), le palier `full`, le banc Moira, les parcours et le déterminisme.
Remesurer le budget temps réel (`run_perfbench.py --budget`) et les points chauds.

- **Interpréteur du DSP56001 : coût par instruction** · P3 ⭘ — environ 57 cycles du Mac par
  instruction DSP (rapport instructions/cycles ~5, sans calage) : le coût est le nombre
  d'instructions de l'interpréteur (Hatari `dsp_cpu.c`), dont la moitié dans le cadre
  (`dsp56k_execute_instruction`, boucle de `runUntil`). Pistes : décodage préalable par adresse
  P (invalidé à l'écriture de P et des alias X/Y externes, et au remappage de la ROM de
  bootstrap), pointeurs de fonction simples au lieu de pointeurs de membre, double aiguillage des
  mouvements parallèles. Éliminées, mesures à l'appui : `docs/PERFORMANCE.md` § 8 (détection des
  boucles d'attente conservée, saut des `jclr`, prologue hors ligne).
- **Ordonnanceur et SCC : points chauds du Falcon** · P3 ⭘ — `Scheduler::runTo` fait ~24 % du
  temps inclusif sur Sonolumineszenz (profil `sample` du 2026-12-10), `Scc::onBrgEvent` et
  `updateRR0` ~3 %. Les rendre paresseux changeait les échéances sérialisées (écarté au § 7 de
  `PERFORMANCE.md` pour le TT) ; chercher un gain qui garde l'état identique, mesuré en cycles.

### Questions du 68000

Le port 0.7.0 donne au banc fx68k : 37 variantes sur 48 en accord cycle à cycle.
Les 11 écarts restants sont relevés sur fx68k @ `0602ee46`. Les
captures RTL localisent les accès et leur date. Les mesures sur matériel et les
documents primaires gouvernent la décision. Le microcode transcrit et fx68k
partagent leurs sources. La chaîne MFP→IPL de NeoST ajoute ses propres délais.
→ [Banc fx68k](docs/FX68K_BENCH.md)

- **Table BCD de flamewing** · P3 ⭘ · [— → A] — [A] hors ST : ABCD, SBCD et NBCD avec les drapeaux N et V
  que le manuel déclare indéfinis, validée sur deux Mega Drive. Comparer à Moira.
- **Bus error sur TAS : date d'entrée de trame** · P2 ⏸ matériel · [D] — le banc
  concorde sur la trame empilée. Du cycle fautif à la première écriture, fx68k
  compte 15 cycles et NeoST 14. À relever sur un 68000 réel.
- **Double faute sur pile impaire : date de HALT** · P2 ⏸ matériel · [D] — NeoST
  s'arrête désormais sans écrire de trame arrondie. Restent à mesurer les cycles
  amorcés, la notification de la première faute et la date de HALT.
- **Prise d'IPL sur ST et Mega STE** · P2 ⏸ source · [F] — le STE suit fx68k + GSTMCU pour la HBL et pour la VBL pendant un STOP, depuis le 2026-11-04 (`docs/STCPU_BENCH.md`). Hors STOP, sa VBL se prend au dispatch, car l'intro de Vroom `[cr Elite]` se fige sinon ; ST et Mega STE gardent le commit
  d'Hatari, faute de modèle du GLUE. Le 68000 est le même : à trancher par un modèle du GLUE ST, ou un relevé de tiers.
- **Latence IACK MFP** · P1 ⏸ matériel · [D] 12 cycles — capturer CLK CPU/MFP, IACK et les
  DTACK puce/CPU sur un vrai ST et un vrai Mega STE, aux trois régimes CPU/cache. Sonde prête
  (`tools/make_mfp_iack_probe.py`, contrôles verts). Le bloc IACK = 12 cycles bus (valeur
  d'Hatari, « not measured ») ; le 16 du 2026-08-06 compensait le défaut STOP+4 de Moira. Le
  banc Mega STE (`docs/HATARI_MEGASTE_AUDIT.md`) est à refaire avec 12 ; le résidu
  blitter/IRQ 16 MHz en dépend. → [protocole](docs/MFP_IACK_MEASUREMENT.md)
- **Erreur d'adresse : cycle amorcé** · P3 ⭘ · [D] — seul fx68k pose AS sans strobe à l'adresse fautive.
  Un seul témoin, sans effet connu sur un ST.
- **FPU MC68881 : silicium, et qui calcule** · P3 ⏸ cœur · [D] — bit à bit avec Hatari, transcendantes
  FPSP comprises, mais le 68881 réel calcule en CORDIC : dernier bit non garanti, « zéro »
  non normalisé après underflow à vérifier. `k` dynamique fixé à 17 (le dialogue
  périphérique ne transmet pas Dn). Moira officiel intègre une FPU de coprocesseur. Évaluer la délégation en conservant
  le dialogue du 68881 en périphérique du Mega STE (`src/io/Fpu.cpp`).

- **DMA disque : le CPU ne cède que le bus** · P3 ⏸ cœur · [D] — relevé sur fx68k le 2026-11-11
  (`Vfx68k_bench --br`) : BR → BG en 2 cycles, puis le 68000 ne bloque qu'à son prochain accès ; un
  prêt de 32 cycles pendant un MULU ne le retarde pas du tout. NeoST facture 32 cycles par rafale
  sans condition (`Fdc::billDmaCycles`). À éprouver dans l'arbitrage du bus de NeoST. → `docs/FX68K_BENCH.md` § *Bus prêté à un DMA*

- **MC68030 : cycles RMC et registres à la faute** · P3 ⭘ · [F] — fautes imbriquées, trames
  recopiées et CAS/CAS2/TAS à DF effacé sont corrigés (trame autoportante du 2026-11-30, intégrée
  par l'amont : PR #56, épingle `57a7035f`). Restent : RM n'est pas posé sur la lecture
  du pointeur d'une indirection mémoire ; un (An)+ ou -(An) d'un CAS fautif est vu par le gestionnaire
  avant modification. Tranché par : un CAS (An)+ fautif sur un vrai 68030. Sur 68020 (mode UAE, hors
  NeoST), `restart` retient une seule trame, comme l'ancien `dataCycle` : à signaler à l'amont.
  → `extern/moira/NEOST_VENDOR.md` § *MC68030 : trame de bus error autoportante et bit RM*

- **Crochets amont à la place de patches locaux** · P3 ⭘ · cœur — l'épingle `57a7035f`
  ajoute des délégués que NeoST ne surcharge pas encore (mise à jour sans refonte de
  l'adaptateur). Remplaçable : `illegalOpcodeHook` (patch `Moira.h` + `execIllegal`) par une
  surcharge de `handleIllegal(opcode, pc)`, appelé au même point, qui fait le même
  `prefetch<C, POLL>()` quand `pc` ne change pas (l'amont l'appelle aussi pour BKPT
  sur 68010 et suivants : $4848-$484F n'est pas un opcode GEMDOS, la surcharge y rendrait `false`).
  Observateur de TRAP (`willExecute(TRAP)`, délégué amont, pas un patch) : `handleTrap`
  rendant `false` le servirait 4 cycles plus tôt, sans gain. Non remplaçables :
  le verrou TAS (`setBusLock`, arbitrage du blitter) — `acceptsTasWrite` supprime l'écriture
  (Mega Drive), il ne tient pas le bus ; `MOIRA_NOTIFY_PC`/`didChangePC` ne recoupe aucun
  patch (ni `pcRelData`, ni la carte de chaleur). Nouveau, sans patch à retirer : `ciin`
  (entrée CIIN du 68030) pour les E/S du TT et du Falcon, aujourd'hui cachables sauf
  TT0/TT1 ou page PMMU à CI ; brochage à prendre dans les schémas TT/Falcon
  (`tools/setup_silicon_refs.sh`), [F] tant qu'il n'est pas lu. Chaque bascule passe par
  la porte (§ 2) et `tools/run_moira_runner.sh`. → `extern/moira/NEOST_VENDOR.md` § *Mise à
  jour amont du 2026-11-30 (2)*
- **Sérialisation amont du cœur** · P3 ⭘ · cœur — `Moira::serialize(A&)` (épingle
  `57a7035f`) transfère tout l'état du cœur ; NeoST garde son format par champ
  (`serializeState`/`serialize030`, v71) et le patch `Cache::serializeStorage`. Aujourd'hui
  témoin seulement : `Cpu68k::coreChecksum()` et le test « Moira amont — checksum témoin »
  (`neost-selftest`) vérifient qu'un rechargement rend le même checksum. Le témoin ne voit
  pas un champ resté à sa valeur de départ des deux côtés (`loopModeDelay`, `fpu.unimp`,
  PMMU 040 : inertes sur M68000/M68030). À décider : faire parler `StateArchive` le
  protocole `operator<<` de l'amont (retire `serializeStorage`, suit l'amont sans
  relecture champ par champ), en gardant les contrôles de domaine de NeoST (`ar.check`) et
  le refus d'une autre version (nouveau format, v72). L'amont rejette aussi un état d'une
  autre version de Moira (`SnapshotError`).

### Dette de l'adaptateur CPU

- **A33 — vrai parallélisme CPU** · P3 ⭘ — retirer les accès à `g_cur`
  dans `src/core/Cpu68k.cpp` pour l'anneau MIDI en un seul processus.
- **Points chauds du cœur** · P3 ⭘ — remesurer `NeostMoira::sync`, le dispatch
  de l'ordonnanceur et les lectures bus avec le cœur officiel. → `docs/PERFORMANCE.md` § 6

---

## 10. Suites du Falcon et travaux communs

Le [guide Falcon](docs/FALCON_BRINGUP.md) fixe les configurations et les contrôles
du profil utilisable. Les extensions ci-dessous viennent après la feuille de route TT.

- **Horloge vidéo externe : adaptateur 3-in-1 et BlowUP030** · P3 ⭘ — le VIDEL prend son horloge de pixels sur la broche 15 quand `$FF820A` bit 0 est levé ; NeoST n'y voit qu'une absence de signal. Du matériel d'époque y branche un oscillateur : BlowUP030 Hard I (50 MHz) et Hard II (réglable par pas de 0,3 MHz), puis l'adaptateur 3-in-1 de New Beat (40 ou 50 MHz, commutateur RGB/VGA). [E] Manuel anglais de BlowUP030 § 6.2.2 (nb.atari.org/downloads/blowup/BLOWUP_E.PDF) : à 50 MHz en 256 couleurs la mémoire du Falcon n'alimente plus le VIDEL (« frayed image »), et plus de 32 MHz environ est impossible en 256 couleurs et true color. [E] Fil exxosforum t=935 : 1024 × 768 obtenu sous TOS avec le 3-in-1 et BlowUP, refusé par XaAES (« invalid screen-type: 1023 »), accepté par MyAES. À faire : une extension « oscillateur externe » (fréquence au choix), puis la pénurie de bande passante du VIDEL, à trancher sur un vrai Falcon. Logiciel libre de copie pour l'essai : BLOWUP.ZIP (« released by its author and can be copied freely », SHA-256 `c98fc341…cdffe`).
- **Balayage VIDEL** · P3 ⏸ matériel — la puce, sa cadence, ses bordures peintes au pixel daté (haute et basse comprises), le moniteur mono, la banque, l'overlay, la synchro externe et la grille ligne à ligne (HHT, HDB, HBE, HBB, LWD, horloge et largeur de pixel pris au début de chaque ligne, registres verticaux comparés au compteur à chaque ligne) sont faits ([guide](docs/FALCON_BRINGUP.md#videl), `run_falcon_video.py`). Restent les [F] du modèle, à trancher sur un Falcon : retard du pipeline entre compteur et pixel (cas « raster » ; le Cook Book d'Atari place deux rafales de lecture avant le DE), date du HBL dans la ligne et écart entre l'origine d'une ligne NeoST et le début vrai de la ligne (le latch y tombe), ligne du doublé qui porte le DE du Timer B, avance du compteur pendant le DE, champs de l'entrelacé, registres verticaux comparés à la ligne et non à la demi-ligne (VBB de la VBL compris, VBL datée au début de la ligne NeoST : une trame déchirée sur 850 dans le titre de Sonolumineszenz, quand la routine Timer A de la musique retarde la VBL au-delà du repli, cf. `docs/CASE_STUDIES.md`), ligne devenue affichée hors de la fenêtre de la trame (comptée par le Timer B, pas dessinée), VSS et HSS sans effet (synchros non modélisées), effacement à l'intérieur de l'affichage par des VBB/VBE fixes (« 124 Beers Later » selon Falcon_MiSTer, non modélisé), diviseur après un `$FF8260` écrit avec des timings Falcon chargés, ce que la broche mono porte en 2, 4 et 8 plans, retard HDB → DE du mode deux couleurs en VGA (`$0010` : 3 pixels de trop avec le Cook Book), le Cook Book et la spécification A5 précédant le VIDEL livré, et l'arrêt du générateur de timings quand l'horloge externe (`$FF820A` bit 0) est choisie sans genlock (NeoST ne rend que l'image noire et garde HBL et VBL).
- **DSP56001 et Crossbar** · P2 ◐ — le DSP exécute le code chargé par TOS ; le chargeur `.LOD`, `Dsp_ExecProg`, `Dsp_SetVectors` sous charge, les flux, les blocs typés, les indicateurs HF0-HF3, `Dsp_TriggerHC` et le SSI relié au DAC par `devconnect` sont vérifiés sous TOS 4.04 (`run_falcon_dsp.py`, `run_falcon_sound.py`) ; le SCI, le BCR, l'ADC vers la matrice et le mode réseau à huit créneaux sont modélisés ([guide](docs/FALCON_BRINGUP.md#dsp56001-dans-la-machine)). Restent :
  - la tranche de 64 unités du rattrapage du DSP ([F]) : juste au banc, non mesurée contre un Falcon ;
  - les [F] du SCI (RXD au repos, aucune horloge sur SCLK, phase du générateur de bauds après une écriture de SCCR), de la sonde du PSG (passe-haut de 20 Hz, moyenne pour filtre du codec) et de l'échelle du gain de l'ADC : un relevé sur un Falcon les trancherait ;
  - ce que décode le port A du Falcon en Y:$FFC0-$FFFF (E/S externes, wio compté depuis le 2026-12-05 ; NeoST y garde le tableau de registres de Hatari).
  - SSI ([guide](docs/FALCON_BRINGUP.md#dsp56001-dans-la-machine)) : relever SC0/SRD/STD sur un Falcon pour trancher [F] la date de prise en compte de RE en handshake DMA → DSP (`dsp.ssi_re_cleared_mid_word`), RE posé en cours de mot (`dsp.ssi_re_set_mid_word`, nécessaire à Chaos A.D.), le mode à la demande sous la synchro de la matrice (`dsp.ssi_on_demand_no_data`) et les accès intercalés pendant l'effacement de ROE/TUE (`dsp.ssi_clear_sequence_interrupted`).
  - horloge interne du SSI : mesurer [F] la phase du premier mot, le comportement de SCKD = 1 sous la matrice branchée (`dsp.ssi_clock_contention`) et la réception asynchrone (`dsp.ssi_internal_rx_async`). Aucun titre du corpus ne pose SCKD et le connecteur DSP reste à éprouver avec un appareil.
  - confirmer sur Falcon réel le premier créneau gauche de Hmmm et Lockup ; rejouer Willie's Adventure, à l'origine de la rustine Hatari de 2009, quand le média sera disponible.
- **Falcon à 68040 générique : restes** · P3 ◐ — le profil démarre EmuTOS 512k et passe son banc ([guide](docs/FALCON_BRINGUP.md#falcon-à-68040-générique), `run_falcon040.py`). Restent :
  - caches du 68040 absents (cohérence parfaite, [F]) : un défaut de CPUSH avant DMA ou de CINV après du code modifié ne se voit pas ; tranché par un cache 040 émulé (Moira amont ou patch). Test de régression prêt : l'ataboot Debian NON corrigé (sans `cpusha bc`, `linux/src/ataboot/patch_ataboot.py`) devra alors échouer à démarrer Linux sur `falcon040`, le corrigé passer ;
  - durées de la « carte » ([F], sonde `cpu.card040.motherboard_cycle`) et 68040 non cycle-exact (table du 68020) ;
  - trame d'access error : bits CP/CU jamais posés (CT l'est depuis Moira `8668f3d8` pour une trace en attente), continuation MOVEM (bit CM) non modélisée (un 3ᵉ défaut d'écriture relance l'instruction), erreur de bus physique sur une écriture encore relancée, format `$4` de la F-line du 68LC040, vecteur 55 absent. Le PC d'une faute d'écriture (instruction suivante) et l'accès à cheval sur deux pages (bit MA) sont faits depuis le 2026-12-09 (`extern/moira/NEOST_VENDOR.md`) ;
  - FPSP040 : aucun programme AUTO fourni (pas d'assembleur 68k au dépôt) ; essayer le `040sp.prg` de FreeMiNT ;
  - ajouter les vues du 68040 au débogueur (registres MMU et ATC), les réglages CPU et fréquence à la page Machine du GUI, puis exposer le profil dans libretro et sur Android (la barre d'outils et la page web le proposent depuis le 2026-12-09, modèle « Falcon 040 ») ;
  - étendre le banc du cœur avec RandomUAE en mode 68040 et ajouter un programme flottant sous FPSP040 qui vérifie la reprise après une instruction émulée par le logiciel.
- **Falcon à 68060 : socle Moira puis CT60/CT63** · P3 ⏸ cœur — reprendre les étapes de l'étude r9 dans cet ordre.
  1. Implémenter et valider dans Moira le modèle 68060, ses trames, sa MMU et son FPU, avec les tests Motorola et les tests différentiels disponibles.
  2. Démarrer EmuTOS 512 Kio sur un Falcon générique avec `060sp.prg` et vérifier la reprise d'état.
  3. Modéliser la carte CT60/CT63 selon le guide de Czuba [B] : plan mémoire, flash, SPD et bascule 030/060 ; vérifier le démarrage du CT60 TOS, puis dater les accès à la carte mère sur une carte réelle [F].
- **Afterburner040** · P3 ⏸ source — obtenir un manuel, un schéma ou un relevé de carte pour établir le plan FastRAM, les registres et l'arbitrage du bus. Les pilotes `AB40_*.PRG` peuvent préciser le contrat logiciel [C].
- **Démos Falcon et TT : titres restants du corpus** · P2 ⭘ — corpus et verdicts dans
  [`docs/CASE_STUDIES.md`](docs/CASE_STUDIES.md) § *Démos Falcon et TT*. Restent : le plasma de
  Chaos A.D. ; Lost Blubb, X-tasie et Agony n'ont pas d'empreintes (recettes à la souris ou au
  clavier à écrire). `tools/run_falcon_demos.py --corpus` : les empreintes dépendent de
  la cadence du 68030 (relevées après la fusion du lot `bus030`, puis le 2026-12-05 après le
  compte des opérandes du 68030 et le lot `av`, puis le 2026-12-10 après MOVE au tableau du
  68030 : 34 titres sur 38 changés ; R U Experienced jugé à 3200 et « papa » à 4150, leurs
  anciennes trames tombant sur un noir de transition).
- **Cadence du handshake DMA → DSP** · P3 ⭘ — NeoST livre un mot par créneau de la trame
  continue (deux par trame en stéréo) ; le fer en livre un toutes les 18 périodes du bit
  ([B] Toolkit Hardware.29, horloge gatée), soit environ sept par trame. Lockup, qui décode
  sa musique à mesure (un mot par demande), ne les départage pas ; un relevé de XO_CLK
  pendant une lecture en handshake fixerait l'intervalle réel, et l'instant où la liaison
  reprend son retard de deux bits (premier mot absorbé, [F], `Crossbar::slotDmaPlay` ; depuis le
  2026-12-05, chaque lecture qui démarre sur la liaison établie recommence comme la première,
  `Crossbar::startPlay`, [F] : aucun logiciel connu n'enchaîne deux lectures en handshake à 32 MHz).
- **Cycles de bus du 68030 sur le Falcon et le TT** · P2 ◐ — chaque cycle physique paie sa durée depuis le 2026-12-04 (ST-RAM du Falcon 4 horloges [B], créneaux de 250 ns de la ST-RAM du TT [B]) et la boucle de calibrage d'Entracte tombe dans sa fenêtre ([guide](docs/FALCON_BRINGUP.md#cycles-de-bus-du-68030)). Restent [F], chacun tranché par une boucle chronométrée sur la machine ou par les équations des GAL : l'attente du port hôte du DSP (1, U44/U67/U68) et la date des octets dans l'instruction ; la ROM du Falcon (U56-3/4) et les E/S (U44/U63) ; la contention vidéo de la ST-RAM du Falcon (DTACK retenu par le VIDEL, non modélisée) ; sur TT, la TT-RAM et ses rafales (U111/U112), la ROM, les E/S et les tranches de ST-RAM hors affichage ; l'attente du MFP, du PSG et de l'ACIA (structure sourcée le 2026-12-05 : la puce acquitte elle-même, l'attente s'ajoute au cycle ; durée de 500 ns reprise du ST) ; le recouvrement d'une écriture par l'instruction suivante ; plus largement, Moira compte le 68030 avec la table du 68020 (sauf BRA et la remise du cache de données), sans recouvrement tête/queue. La remise du cache de données suit les queues des tableaux fea et fiea depuis le 2026-12-05 ([B] UM § 11.6.1-11.6.2 ; `(d16,PC)` sous fiea assimilé à `(d16,An)`, [F]). Banc : `tools/run_bus030_bench.py` (boucles forgées et Entracte).
  **Juges sur le fer depuis le 2026-12-10.** [A] CoreMark (`tools/run_coremark.py`, palier full, scores du wiki de C. Zietz @ `d9272da`) : ST et Mega STE à 8/16 MHz avec et sans cache à ±2 %. [A] NemBench 2.1 (`disks/etalons/nembench/`) contre le Falcon de série de Xerus (atari-forum p=212022, archivé dans `docs/archive/recherche-2026-12-10/chasse/`). **MOVE et MOVEA corrigés le 2026-12-10** : tableau du 68030 au lieu de la colonne 68020 (`Moira::moveCache030`, 225 cases, `extern/moira/NEOST_VENDOR.md`), une horloge de moins par accès mémoire ; `move.w (a0),d2` servi par le cache 5,03 → 4,02 horloges (fer ~3,9). Port hôte du DSP recalé à deux attentes par octet (`kDspHostBusCycle` = 5, [F]) : aucun écrasement sur Warum, Autowaschen Verboten, Sonolumineszenz et Lockup. CoreMark Falcon 16 MHz ST haute 5,995 → 6,178 (fer 6,49, −4,8 %). Les écarts restants ont chacun leur item ci-dessous.
- **Autres familles d'instructions du 68030 au tableau du manuel** · P2 ⭘ — même défaut probable que MOVE : la colonne 68020 de Moira compte une horloge de plus par accès mémoire. Relever, comme pour MOVE (script de comparaison colonne 68020 contre fea § 11.6.1 + tableau de l'opération), les familles fréquentes : arithmétique et logique `<ea>,Dn` et `Dn,<ea>` (ADD, SUB, AND, OR, EOR, CMP : § 11.6.7-11.6.9), TST, CLR, NEG, NOT, Scc, immédiats (§ 11.6.9, fiea), décalages en mémoire, LEA/PEA (§ 11.6.4), MOVEM. Juges : CoreMark Falcon 16 MHz ST haute (6,178 contre 6,49), NemBench « Integer multiply » (0,593 contre 0,616), Entracte (doit rester dans sa fenêtre). Garde au selftest par famille, comme `testFalconMoveCache`.
- **Contention vidéo de la ST-RAM du Falcon** · P2 ⭘ — absente : NeoST rend le même score en True Color qu'en ST haute. [A] NemBench, Falcon de série de Xerus : ×0,77 en True Color sur toutes les lignes qui passent par le bus (lecture ST-RAM 5,475 → 4,113 Mo/s, écriture 6,660 → 4,983, écritures en cache 6,211 → 4,672) ; [A] CoreMark : 6,49 en ST haute, 5,38 en True Color, 3,17 à 8 MHz en 16 couleurs (NeoST 3,333, +5,2 %). [E] CENTEK `RAM_DEBI.TXT` : rafale du VIDEL de 17 longs en 3-1-1, 4 horloges par banc. Modéliser les créneaux pris par le VIDEL sur la ST-RAM (DTACK retenu), puis juger le rapport 0,77 avant les valeurs absolues.
- **ST-RAM du TT trop rapide** · P2 ⭘ — [A] CoreMark « TT, ran from ST-RAM » 8,70, NeoST 9,932 (+14,2 %) ; [A] NemBench, TT de dexterslab, lp, Moulinaie et Cyprian : ST-RAM 7,867 Mo/s en lecture et en écriture. Jouer NemBench sur le TT de NeoST, comparer ligne à ligne, puis revoir les créneaux de 250 ns de la ST-RAM du TT et ses tranches hors affichage.
- **Recouvrement tête/queue du 68030** · P3 ⭘ — [B] UM § 11.3 : la queue d'une instruction recouvre la tête de la suivante ; Moira compte en séquence. Effet attendu faible (le Falcon de série fait ~3,9 horloges par `move.w (a0),Dn` en cache, NeoST 4,0) ; à reprendre après les familles d'instructions.
- **TT030 et Falcon030 hors du bureau : essais réels** · P3 ⭘ — proposés depuis le 2026-12-04 par l'APK, la page web, la borne et tous les paquets, avec l'EmuTOS 512 Kio ([guide](docs/FALCON_BRINGUP.md#interfaces)). Restent :
  - Web : mesurer l'empreinte mémoire à la sauvegarde et à la reprise au plafond actuel de 256 Mio dans `check_web_jspi.mjs`, puis vérifier le refus d'une allocation au-delà du budget. Toute hausse du plafond dépend de ces résultats.
  - la cadence sur un téléphone, un Pi et sous Windows : le 68030 coûte 4 à 9 fois un ST au headless (`run_perfbench.py --budget` : TT EmuTOS ×1,1 du temps réel, Falcon ×1,5 à ×1,8 sur un Mac chargé ; profil et points chauds restants dans [PERFORMANCE.md § 7](docs/PERFORMANCE.md#7-le-68030-du-tt-et-du-falcon-2026-12-04)) ; la page web tient à peu près le temps réel dans Chrome sur ce Mac. Jamais lancés sur un appareil Android réel, un Pi ou Windows ;
  - rares ralentissements de Sonolumineszenz 1.2 dans le GUI, vus par l'auteur le 2026-12-09 sur le MacBook Air M1 8 Gio de développement, sous une forte charge hôte (charge 8 à 11). Mesurés le 2026-12-10 sous un build parallèle (charge ~5) : ×1,84 du temps réel au pire passage au headless, aucun trou du son en 15 000 trames au GUI ; le rattrapage du DSP56001 fait près de la moitié de l'émulation, allégé de 7,5 % le même jour ; un build PGO + LTO entraîné sur les démos Falcon en retire 26 % de plus, en service dans les paquets de bureau depuis le même jour ([PERFORMANCE.md § 8](docs/PERFORMANCE.md#8-sonolumineszenz-dans-le-gui-dun-macbook-air-2026-12-10)). Restent la passe sur un Mac au repos et une passe sous une charge de 8 à 11 ;
  - le disque dur (SCSI 0 du TT, IDE maître du Falcon), le CD-ROM (SCSI ID 6) et la TT-RAM ont leur page DRIVES et leur réglage ROM sur Android, leurs contrôles sur la page web (2026-12-04 ; TT-RAM jusqu'à 1 024 Mio sur Android comme le GUI depuis le 2026-12-05, 256 Mio sur la page web tant qu'un état sauvegardé n'y a pas été mesuré au-delà, grammaire `parseTtRamMiB`) : l'APK n'a pas été reconstruit ni lancé avec ce code (vérifié par `-fsyntax-only` du NDK et le selftest ; le 2026-12-05, pas de JDK 17 sur ce Mac et son téléchargement refusé) ; la page web passe le scénario `drives` de `check_web_jspi.mjs` (MEMFS libéré des disques remplacés, refusés ou éjectés depuis le 2026-12-05), sans pilote réel ni image de disque dur formatée ;
- **SCSI du Falcon** · P2 ◐ — le 5380 répond par le DMA ST ([guide](docs/FALCON_BRINGUP.md#disque-scsi), `run_falcon_scsi.py`). Restent :
  - les valeurs [F] : débit de 2 Mo/s (plafond du Service Guide), rafales du SDMA, adresse de fin +16 reprise de Hatari, bits d'état de `$FF860E/F` (DISKCHNG, MDET1/2 ; le bit 3, état du DMA, est sourcé par le TOS d'Atari mais sa durée à 1 n'est pas modélisée) ;
- **Systèmes réels sur TT et Falcon : restes** · P2 ◐ — HDDRIVER démo, FreeMiNT et NetBSD 11.1 tournent ([guide TT](docs/TT_BRINGUP.md#systèmes-et-pilotes-réels), [guide Falcon](docs/FALCON_BRINGUP.md#systèmes-et-pilotes-réels), `tools/run_os_judges.py`). Restent : NetBSD sur Falcon charge son ramdisk à un secteur par tour de disquette, et le TT en perd un sur douze (le pilote relance READ SECTOR 1,29 ms après l'IRQ au Falcon, 0,54 ms au TT, contre 0,9 ms entre deux secteurs au format de TOS ; cause instruite le 2026-12-05, [guide Falcon](docs/FALCON_BRINGUP.md#systèmes-et-pilotes-réels) ; tranché par le temps de chargement sur un vrai Falcon avec une disquette formatée par TOS) et sonde 27 s l'esclave IDE absent ([F], Hatari 18,5 s) ; Le juge NetBSD du TT tape à dates fixes (marges d'au moins 300 trames depuis le 2026-12-05, 1 000 après la lecture du ramdisk) : il ne sait pas reconnaître une invite (texte dessiné en pixels, tampon des messages du noyau hors de la ST-RAM). Linux/m68k, AHDI, ICD et CBHD non essayés ; SysInfo, Gembench et les tests FPU/PMMU de la scène non essayés.
- **Lecteur B branché par défaut sur TT** · P3 ⏸ décision — un TT livré n'a qu'un lecteur interne ([B] Field Service Manual C302483-001 § 1.3 : prise externe pour un second). NeoST en branche deux ; NetBSD 11.1 panique alors dans `fddone()` (défaut de NetBSD, `--drive-b off` le contourne). Faut-il un seul lecteur par défaut sur TT ?
- **Câblage d'entrées Falcon restant** · P3 ◐ — GPIP1 vaut l'ACK de l'imprimante ([B] schéma rév. A feuille 2, IO1 sur PRTACK), au repos haut faute de modèle d'imprimante. Bit 3 de `$FF8007` (« Blitter Flag » d'après un commentaire de Hatari) : aucune source primaire. Blitter à 8 MHz (bit 2 à 0) et arbitrage du blitter à 16 MHz : valeurs du STE ([F]) ; partage non-hog compté en cycles physiques du 68030, 64 par tranche comme le 68000 ([F], 2026-12-09, `Cpu68k.cpp` `bus030Cycle`) ; une boucle chronométrée sur un Falcon les trancherait.
- **`$FF8006` du Falcon : bits 0-3** · P3 ⏸ matériel — [B] schéma rév. L f. 6 : ponts U46 1-4 lus par U42 (« RAM WAIT STATE », « 16/32 VIDEO BUS », « ROM WAIT STATE » ×2), pont fermé = 0. NeoST rend le `$x6` de Hatari ; lu avec le § 2.1.9 et « On » = pont fermé, il dirait « bus vidéo 16 bits, 1 attente ROM » (si le segment 3 est le bit 2), alors que l'en-tête de Hatari y lit « 32 bits, 2 attentes » (« Off » = pont fermé, la lecture qui rend cohérent le `$BF` de `$FF9200` avec les ponts U47 du schéma). Polarité, ordre des segments 3-4 et numérotation de U47 (bits 5-7 au schéma, 4-6 au texte) restent [F]. Tranché par `$FF8006` et `$FF9200` lus sur un Falcon de série, ou la position des ponts relevée sur une carte.
- **ACIA clavier du Falcon : horloge retenue (TOK, KHZ500W)** · P3 ⭘ — [B] schéma rév. L f. 3 et f. 4 : l'ACIA clavier U52 reçoit KHZ500W (broche 163 du COMBEL), distincte de KHZ500 de l'ACIA MIDI ; le COMBEL reçoit TOK (broche 150, net KROK du connecteur clavier) et TXD. [B] Service Guide § 2.1.5.10 : « Keyboard transmit OK holds a transmitted character to keyboard until TOK turns HI ». Non modélisé : NeoST cadence les deux ACIA à 500 kHz sans retenue. Sens exact de KTOK/KROK au connecteur J18 non établi.
- **SCC du Falcon : TRxCA sans appareil LAN** · P3 ⭘ — [B] schéma rév. L f. 10 : TRxCA tirée haut par R40 et menée au récepteur RS-422 du LAN ; NeoST garde le repli BCLK (2,4576 MHz) de Hatari ([F]). Lire la broche d'arrivée sur U16 et ce que voit un 85C30 sur TRxCA flottante tirée haut.
- **Stockage Falcon** · P2 ◐ — l'IDE est fait ([guide](docs/FALCON_BRINGUP.md#disque-ide), `run_falcon_ide.py`). Restent :
  - audio CD SCSI : vérifier sur un lecteur la durée de la phase de commande avec `Immed=0` ([F], `CdRom.cpp`), puis couvrir le résultat dans `run_cdrom.py`.
  - les valeurs [F] : délais de BSY hors du reset matériel d'un maître seul (450 ms, [B] ATA-1), rotation du disque et attente d'un esclave, bus flottant sans disque (Hatari lit 00h aux registres et $FF à l'octet pair, ce qui retarde de 3 s le démarrage d'EmuTOS : [guide](docs/FALCON_BRINGUP.md#emutos-512-kio)). Une capture DIOR-/INTRQ sur un Falcon les trancherait. Le SCSI a son propre item ;
  - lecteur de CD-ROM ([guide](docs/FALCON_BRINGUP.md#lecteur-de-cd-rom)) : temps d'accès et débit d'un vrai lecteur ([F], réponse immédiate), aucun pilote ATAPI libre essayé sur l'IDE (ExtenDOS est commercial). Audio CD ([guide](docs/FALCON_BRINGUP.md#audio-cd)) : niveaux [F] (pleine échelle du CD en sortie ligne et à la prise micro, formule VMAX du Toolkit illisible), intervalle entre sessions [F] (Livre Orange non archivé), EDC/ECC d'une image de 2 048 octets non recalculé pour READ CD, sous-canal brut P-W non servi, READ CD au LBA FFFF FFFFh (position de la lecture audio, MMC § 5.1.8) refusé ; l'entrée « Audio In » du Falcon, mêlée au PSG avant le codec ([B] Service Guide § 2.2.2.1), est modélisée sur option (`--cd-audio audioin`, `cd_audio=audioin` de `neost.cfg` et du GUI, `--falcon-audio-in` ; jugée par `run_cdrom.py` et `run_falcon_sound.py`) mais le schéma rév. A ne lui donne aucune broche (la broche 9 de la prise vidéo y est une sortie) : `line` reste le défaut, tranché par le schéma d'une carte de série ; une feuille `.cue` dont l'INDEX 00 est dans le fichier précédent (EAC, « gaps appended ») est refusée ; aucun logiciel Atari réel de lecture audio essayé.
- **Fiches Falcon** · P3 ⏸ source — compléter la carte des registres du VIDEL et les sources sur le Crossbar (ATA-1, ATA-2, ATA-3 et fiche DS12887 épinglés). Les documents déjà archivés sont listés dans `tools/setup_silicon_refs.sh`.
- **Interface vidéo commune** · P2 ⭘ — découpler les frontends de `Shifter&` lorsqu’un mode TT exige une information que l’interface actuelle ne fournit pas. [Hypothèses ST](docs/HYPOTHESES_ST.md)
- **Jeux Falcon de référence** · P2 ⏸ média — à jouer pour éprouver le profil, dans l'ordre où DSP,
  VIDEL et stockage avancent : Llamazap, Zero-5 (édition STE, annoncée compatible Falcon), Robinson's
  Requiem (édition CD-ROM Falcon), Gravon, Running, BadMooD (moteur Doom, DSP). Hors jeu : Cubase Audio
  Falcon (DSP, audio). Médias fournis par l'auteur, jamais téléchargés. Liste [E] :
  <https://www.spritefountain.com/atari-falcon-computer-arrived-too-late/>.
- **Suite AERA de yaary.music** · P2 ⏸ Falcon — <https://yaary.music/software/atari-st/>.
  Dix programmes GEM en C, sous GPL v2 : EWeb, EMail, ECal, EContact, EFTP, EPDF, EPlay,
  EHypView, EUpdate, ClaudeST. Sur Falcon, EWeb fait son TLS 1.2 et ses JPEG **sur le DSP**,
  et EPlay y décode le MP3 : de vrais juges du DSP56001. Sur ST, ils passent par AERA-Gateway.
