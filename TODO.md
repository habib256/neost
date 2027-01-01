# TODO — NeoST

(c) 2026 VERHILLE Arnaud. **Ce qui reste à faire — uniquement l'OUVERT.**

La seule liste de l'ouvert du projet : chaque entrée dit sa priorité et son statut ; une question matérielle dit aussi
son grade et ce qui la tranche. Quelques blocs reçus d'autres documents attendent encore leur priorité (« à classer »,
« non tranché »).
L'ouvrir pour choisir un chantier, ou avant d'instrumenter un défaut : il y est peut-être déjà, avec sa piste.
Trouver sa section par `grep -n '^#' TODO.md` ou par la carte ci-dessous, et n'y lire que les items utiles.
Les grades, de A à F, suivent [CLAUDE.md § Grades](CLAUDE.md#grades) ; un ⏸ attend la ressource externe nommée après lui.
Ce qui est fait vit ailleurs : [CLAUDE.md § Router](CLAUDE.md#router) et [§ Où écrire](CLAUDE.md#où-écrire).

## Mode d'emploi de ce fichier

### Carte des sections

| Domaine | Où reprendre |
| --- | --- |
| Ce qui presse | « Ordre de reprise » et « Axes retenus par l'auteur », en tête |
| Mesures du TT030 à relever sur le fer | § 1 |
| Suivi du cœur Moira et questions du 68000 | Filet de comparaison au § 2, mesures et budget temps réel au § 9 |
| Fidélité ST, STE et Mega STE | Puces au § 3, logithèque au § 4, bancs et étalons au § 5 |
| Extensions et livraison | Réseau et périphériques au § 6, paquets et validation libretro au § 7 |
| Dette d’architecture | § 8 |
| Falcon030, 68040/68060, CT60 et travaux communs avec le TT | § 10 |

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

## Ordre de reprise

### Livré sans essai complet — à finir ou à tester

Ordre établi le 28 décembre 2026. Ce qui a été livré sans essai complet, et ce qui attend. Rien ici n'est établi tant que la colonne « Ce qui manque » n'est
pas faite.

| Sujet | Prio | État | Ce qui manque |
| --- | --- | --- | --- |
| **Vrai processeur du clavier** (`--ikbd-rom`) | P1 | Trois parcours automatisés au palier `full` | Jouer à la main pour juger la sensation de la souris |
| **Vrai clavier ailleurs que sur le bureau** | P2 | GUI, headless, page web, libretro et Android (ROM de l'utilisateur, 2026-12-19) | Android : un appareil réel (joué sur l'émulateur seulement), manette et retour arrière en mode réel, l'accord Ctrl+O simultané ([F], `packaging/android/README.md`), Ctrl+lettre d'un seul événement décomposé (compilé, non essayé sur l'émulateur ni sur appareil) ; libretro : un essai dans RetroArch (netplay entre deux postes compris) |
| **Nouvelle interface** | P1 | 79 parcours pilotés (`run_gui_windows.py`), sur macOS seulement | Un passage à la main sous Windows et Linux, en 100 %, 150 % et 200 % ; voir « Interface : vers la 1.0 » (§ 7) |
| **Megademo Paradox « 20 ans du STE »** | P2 | Intro et menu ; au changement de disquette (`--disk-at`, disque B), crédits puis *Visual Unity* tournent (2026-12-16, sans référence) ; vidéo n° 258 toujours absente du serveur de DHS | Les autres étoiles du menu (*Elite*…) ; une vidéo de vrai STE pour juger. Média : DHS `files_demo/20ste_dd.zip` (SHA-256 `016c7912…8f5f`) |
| **Snork** (Futur Minds ; basse et moyenne résolution mêlées) | P3 ⏸ média | Menu en 3D (flèches pour se déplacer, Espace devant une flèche du décor pour changer d'univers) et dix écrans du disque 2 tournent. *T.S.K.* plante : son fichier est abîmé dans les copies connues ([C], [études de cas](docs/CASE_STUDIES.md)) | Le disque 2 TOSEC sans marque (CRC32 `9a1f6962`), à passer au même contrôle hors émulation ; ouvrir *DNT Crew I* (« DNT screen 1 » de Hatari). Média : Fujiology `ST/F/FUTURE_M/SNORK.ZIP` (SHA-256 `2f1c06d7…627e`, variantes TOSEC [a]) |
| **Overdrive / Dragon** | P3 ⏸ référence | Écran Dragon atteint (2026-12-17) ; les autres écrans du disque jugés bons à l'œil par l'auteur. Ses bords du damier et ses dernières lignes, lus dans la RAM, suivent ce que la démo dessine : 25 groupes de 16 px par ligne de 230 octets (x = 12 à 411), puis la bordure basse ouverte montre une mémoire qu'elle n'écrit pas (45 lignes, la géométrie OSSC [A] de `docs/HARDWARE_SOURCES.md`). Aucun défaut de NeoST établi | Comparer à Hatari au même écran et à une vidéo de vrai STF (bas compris ; lien de Pouët 11351 non visionné) ; relire la note de Steem (`glue.cpp:1740-1757`), absente du dépôt. `NEOST_SHIFTER_STATE=1` et `2` donnent la même image à l'octet (2026-12-17) : cette trame passe par la recopie de la Glue et non par le modèle du Shifter ; [F] la note de Steem (phase du Shifter gardée après une ligne sans stabilisateur, STF) ne s'y appliquerait donc pas, à vérifier sur son code. Média : no-fragments `MSA/P/PHALANX/OVERDRVE.MSA` (SHA-256 `756df4e6…f3a6`) |
| **`roms/tos106us.img`** | P3 | 192 Ko au lieu de 256 : image tronquée, signalée par la fenêtre ROMs | Un autre relevé |

### Mesures à recueillir dès que le matériel est disponible

| Priorité | Machine | Mesure qui permet de poursuivre |
| --- | --- | --- |
| P1 | Falcon030 de série à 16 MHz | Relever DSPBench en RX et TX sur 8, 16 et 24 bits, cache D actif puis coupé, avec CACR et réglages vidéo consignés. Dater l’accès ST-RAM, les deux octets d’un mot et l’acquittement du port pour départager remplissage du cache et recouvrement de l’écriture. NeoST émet 2,8 % trop lentement les mots de 16 bits (2,278 contre 2,343 Mo/s) ; accélérer la paire de mots fige Warum, l’écart est ailleurs. Si les attentes changent, comparer les cycles de copie DSP → RAM dans Hangar et rejouer les contrôles d’intégrité. [Protocole DSP](docs/FALCON_BRINGUP.md#port-hôte-vu-du-68030) · [relevés](docs/archive/PERFORMANCE_PORT_DSP_2026-12.md#flux-séquentiel-de-mots-vers-le-dsp) |
| P2 | STE PAL | Départager 48 et 51 px à gauche et enregistrer le bas du champ entier avec les disquettes OSSC. Voir « Bordures OSSC : mesures à obtenir » au § 5.3. |
| P2 | Falcon030 avec DFB1 rév. 5 à 50 MHz | Avec la GAL U68 d’origine, les mêmes réglages vidéo et la même version de DSPBench, relever les débits et XAS, XDTACK, XCPUCLK, STERM sur un parcours ST-RAM, Alt-RAM et DSP. En déduire la bascule des horloges, la latence du premier battement et l’attente du rafraîchissement SDRAM. [Profil](docs/FALCON_BRINGUP.md#falcon030-avec-dfb1-à-50-mhz) · [Banc BadMooD](tools/bench_badmood_dfb1.py) |

## Axes retenus par l'auteur *(2026-12-12)*

Dans cet ordre. Les critères et dépendances de chaque chantier figurent dans sa section.

| # | Axe | Pourquoi | Premier chantier | Items |
| --- | --- | --- | --- | --- |
| 1 | **Preuve croisée à plusieurs émulateurs** | Steem SSE apporte un témoin indépendant de Hatari. | Valider le premier passage Windows, puis étendre les mires. | § 5.1 « Steem SSE, second témoin » |
| 2 | **Station de travail : TT, Mega STE, FreeMiNT** | GEM en 1024 × 768 × 32 via fVDI et en 16 ou 256 couleurs sur Nova. | Qualifier le redessin et le changement de mode sous XaAES. | § 6 « Cartes graphiques VME » |
| 3 | **Accès sans installation : web et libretro** | Essayer NeoST sans rien installer, médias de l'utilisateur gardés d'une visite à l'autre. | Essais à la main hors Chrome ; puis RetroArch sur des appareils. | § 7 « Web : médias gardés, essais à la main » · « Le module dans un vrai RetroArch » |

Propositions encore ouvertes, hors de ces axes : démos du Falcon comme juges (§ 10, attend une capture), kit de
mesure pour les possesseurs (§ 5.3), horloge vidéo externe du Falcon (§ 10).

## 1. Feuille de route du TT030 — mesures sur le fer

| Priorité et état | Chantier | Critère de clôture |
| --- | --- | --- |
| **P3 ⏸ matériel** | **Octets vides des E/S du TT** | `$FF8716-871F`, `$FF8C16-8C1F`, `$FF8C88-8C8F`, `$FF820B/0C/8261/8266-827F`. Relevé le 2026-12-04 au 68030 : aucune erreur de bus ; NeoST rend `$FF`, sauf `$FF8261` (`$00`). Hatari a03cd7c3 rend `$00` partout, mais son commit `f3e908da` dit des registres vidéo « for TT, use the same behaviour as Falcon for now (not verified) », et les plages SCSI/SCC (`b7dd0579`, `ac44c49f`) ne citent aucune mesure : pas de source pour changer. Même cas pour `$FF820E/0F` et `$FF8264/65` (pas de défilement fin sur TT) : l'en-tête de `ioMemTabTT.c` @ 36a8acf0 cite une lecture sur TT (`$FF`, `$01`, `$82`, `$65`, « data last seen on the bus ») ; NeoST rend `$FF`. Tranche : une lecture sur un TT. |
| **P2 ⏸ matériel** | **Diviseur du son DMA du TT** | Horloge CLK16F [B], diviseurs /640 [D] Hatari `dmaSnd.c:219-222` @ 36a8acf0 (table 6292 à 50 337 Hz ; le rapport 32 215 905 / 640 en est déduit) : mesurer 50 337 Hz contre 50 066 Hz à la sortie audio d’un TT. |
| **P1 ⏸ pilote** | **Compatibilité LocalTalk** | Rejouer une session avec un pilote LocalTalk tiers. Les cartouches du banc échangent RTS, CTS et données LLAP après sélection du LAN. La réception d’une trame interrompue et les collisions restent à comparer au réseau physique. |
| **P1 ⏸ matériel** | **Décodage de la ST-RAM** | Relever les alias à 4 Kio et à 8 Mio avant et après écriture de $FF8001 sur une carte 2 + 2 Mio. Le manuel ne précise pas le décodage de la dernière fenêtre sur cette variante ([B] *TT030 Field Service Manual* rév. B, § 2.2.4, p. PDF 7-8, sha256 242d8889… : trois tableaux, `$800000-$9FFFFF` = 2 Mio de la carte mère, rien sur `$FF8001`). |
| **P1 ⏸ matériel** | **Balayage couleur et ECL** | Dater DE, HBL, VBL, les lectures du FIFO et une écriture de mode en cours de ligne. Relever la couleur initiale du sample-and-hold après le retour horizontal. |
| **P2 ⏸ matériel** | **Arbitrage des DMA SCSI et SCC** | Mesurer le service des requêtes, les deux tampons du DMAC et l’arrivée des IRQ sous contention CPU/vidéo. Conserver ensemble trace du bus, paramètres du pilote et révision de la carte. Les reprises ECO 1322/1323 (CA400961 rév. K) rééchantillonnent l’octroi vers les DMAC sur CLK16 et CLK2 ([F] non modélisé, `TtScsi::runDma`) : dater BG → BGACK sur une carte reprise. |
| **P3 ⏸ matériel** | **GPIP3 du MFP-ST du TT (CLKDIR)** | [B] f. 3 et 7 : IO3 = CLKDIR, sortie du PAL16L8 U702 (équations absentes), rappel 10 k. NeoST lit 1 ([F], `Mfp.cpp`, lecture de GPIP). Tranche : GPIP lu sur un TT, avec et sans horloge sur SYNCLKI. |
| **P2 ⏸ matériel** | **ROM du TT : durée du cycle** | 14 horloges calées sur 16 MHz [F], ajustées sur l'essai ROM de GEMBench 6 ([modèle](docs/TT_BRINGUP.md#cycles-de-bus-du-68030)) ; [B] Atari, « Design Specification for TT MCU » (techpubs `PGSTREAM/TEXT/MCU.TXT`, l. 568-573, sha256 40d321e2…) : ROM de 200 ns, soit 8 horloges, 6 sans attente (déduit). Tranche : une boucle de lectures en ROM chronométrée sur un TT, cache coupé, bit 7 de `$FF8001` à 0 puis à 1. |
| **P3 ⏸ matériel** | **Bit 5 de `$FF8715` et `$FF8C15`** | Overrun ([B] TTDMA.TXT), 0 ([B] Hardware Reference Manual, juin 1990, p. PDF 25) ou underrun ([B] spécification Falcon du 3 décembre 1991, p. 85). NeoST rend 0. Lire les deux registres après un transfert SCSI puis SCC. |
| **P2 ⏸ matériel** | **Acquittement des interruptions** | Dater les fronts des deux MFP et du SCC jusqu’au cycle IACK. Vérifier le bus ouvert du port d’index RTC et les valeurs des registres généraux du SCU à la mise sous tension. |

Les [cartouches de mesure](docs/TT_BRINGUP.md#relever-les-alias-sur-une-carte-2--2-mio)
couvrent la mémoire, le balayage, les DMA et les interruptions. Les conditions
de reproduction figurent dans le [guide TT](docs/TT_BRINGUP.md). Le manuel matériel, les fiches du NCR5380 et
du RTC sont épinglés dans `tools/setup_silicon_refs.sh`.
Les comparaisons avec Hatari indiquent la révision et les options
`--cpu-exact` et `--compatible`. [Échelle des preuves](docs/REFERENCE_LADDER.md)

---

## 2. 🥅 Le filet de l'échange

Aucun item ouvert ici. Procédure, contrat et référence de la porte → [`docs/CPU_SWAP_GATE.md`](docs/CPU_SWAP_GATE.md) ;
scénarios identiques et écarts attribués → [bilan du port](docs/MIGRATION_MOIRA_070.md). Les questions de mesure sur
matériel restent au § 9.

---

## 3. 🔬 Fidélité au silicium, hors cœur — par puce

Sources citées à leurs épingles : `tools/setup_silicon_refs.sh`. Le matériel tranche là où
il est mesuré. Les documents primaires et le RTL épinglé aident à expliquer les écarts
selon leur provenance ([`docs/REFERENCE_LADDER.md`](docs/REFERENCE_LADDER.md)). Les écarts de sévérité basse déjà
consignés face à Hatari restent dans [`docs/HATARI_DIVERGENCES.md`](docs/HATARI_DIVERGENCES.md) ;
ici ne figure que ce qui demande une décision ou une source. Le 68000 lui-même → § 9.

### 3.1 GLUE, MMU, Shifter — vidéo et bus

- **Synchro externe, bit 0 de `$FF820A`** · P3 ⏸ matériel · [F] — écran noir sur STE quand le bit tient toute la trame ([A] rapporté,
  Atari-Forum p291746). Restent une bascule en cours de trame, le moniteur monochrome et le ST. Tranche : le même essai sur eux.
- **Haute résolution sur moniteur couleur : l'image réelle** · P3 ⏸ source · [F] — depuis le 2026-11-18,
  NeoST présente noire une trame démarrée en résolution 2 sur moniteur couleur (synchros 71 Hz hors
  plage), Hatari la rend en basse résolution. Tranche : le schéma des sorties RGB du Shifter, ou une
  capture sur un moniteur couleur. → `docs/HATARI_DIVERGENCES.md` § 2.
- **STE, ligne finie à 60 Hz (158 octets) : les 16 derniers pixels** · P3 ⭘ · [D] — quand une impulsion à 60 Hz ne couvre que la
  fin de DE, le RTL peint la couleur 0 sur les colonnes 352 à 367, NeoST y peint l'image. Mêmes octets lus, lignes suivantes
  identiques. Reproduire : `tools/run_stcpu_raster.py --kind f60 --width 344 --step 16`, dates 0 et 416. Une ligne
  entièrement à 60 Hz dans un écran à 50 Hz (dates 64 à 368) est, elle, identique au pixel. Tranche : une capture d'un vrai STE.
- **Plan mémoire : bus ouvert** · P3 ⏸ source · [F] — trois valeurs selon la zone (`$00` fenêtre
  ROM, dernier mot sur banque RAM vide, relevé sur STF ([A] rapporté, Hatari `cpu/memory.c:904-908` @ 36a8acf0), `$FF` cartouche et octets pairs du MFP) ; MAME rend `$FF`
  partout. L'attente MFP d'un accès du blitter n'est pas facturée au CPU. Tranche : une lecture
  sur un vrai STE. La carte des bus errors en lecture donne 0 écart contre les relevés de vraies
  machines sur les quatre modèles.

- **Restes vidéo au cycle** · P3 ⭘ — la VBL est datée à la fin de trame + 64/68 (`Machine.cpp`), la
  fin de DE a son événement Timer B distinct du HBL, et la lecture du compteur concorde au RTL sur STE
  (47 999 sur 48 000, `docs/STCPU_BENCH.md`). Restent ST et Mega ST, sans netlist, et la tolérance du quartz
  MFP (→ « Tolérance du quartz MFP »). L'ancienne liste de `docs/CYCLE_ACCURACY.md` § 4 portait en plus, à garder s'ils
  sont encore ouverts : la phase exacte du tic Timer C (au cycle de programmation) et la lecture du compteur à cheval sur
  deux lignes (`Video_CalculateAddress`) ; elle citait aussi `VIDEO_ENDLINE` distinct du HBL et la VBL au cycle exact
  (offset 64/68), que cet item dit faits. → `docs/CYCLE_ACCURACY.md` § 4
- **Bord de fin STOP_MIDDLE et signaux HSYNC/VDE** · P3 ⭘ · [F] — la fin de DE à 164 et les 54 octets concordent avec le modèle au pixel (`run_stcpu_raster`, cas `hi_96_460`), contre les trois pixels de plus d'Hatari. Le HSYNC parasite vers le cycle 28 vient d'un comparateur du compteur horizontal ([D] `gstmcu.v:803-819` @ 4a6db7cc) et arme aussi la requête HBL dans le modèle ([D] `gstmcu.v:320` @ 4a6db7cc) : un programme pourrait le voir. Rien n'est porté. → `docs/GLUE_SWEEP.md`
- **STE, impulsions restantes face au modèle** · P3 ⭘ · [D] — DE précoce à 44, 14 impulsions sur 2560 en écart à 50 Hz, 42 sur 2560 à 60 Hz, toutes en haute résolution, et les
  largeurs au-delà de 32 qui enjambent HSYNC. Hors logiciel connu. Cause lue dans le modèle : la décision de DE
  passe par 4 étages en basse résolution, 1 en haute (`gstmcu.v:860-893` @ 4a6db7cc) ; non portée. → `docs/GLUE_SWEEP.md`
- **`$FF8207` en plein DE sur STE** · P3 ⭘ · [D] — le modèle lit le reste de la ligne à la nouvelle adresse ;
  NeoST et Hatari attendent la ligne suivante. `$FF8265` est fait (2026-11-12). Il faut changer de source au
  milieu de la capture d'une ligne. Aucun logiciel connu n'en dépend.
- **HSYNC manqué, restes** · P3 ⭘ · 2026-12-30 — réglés : une bascule droite ouverte (204 + 256 octets), et la bascule répétée droite fermée.
  Droite ouverte et répétée, la troisième ligne fait 212 octets chez ljbk [A], 160 dans le modèle et dans NeoST. Restent aussi les 254 octets
  d'un 60 Hz posé au début de la ligne noire, le Timer B de ces lignes, et un retour après 480 sur STF. Sur STE, de 468 à 484, le modèle GSTMCU
  arrête DE à 544 (244 octets) ; NeoST garde 226 + 186, faute de relevé. Enchanted Land n'emploie que la bascule simple.
  [Relevé](docs/ATARI_FORUM_MESURES.md#hsync-manqué).
- **Hardscroll LO/MED/LO : persistance d'une trame à l'autre** · P3 ⏸ source · [F] — le Shifter garde sa phase
  au-delà de la VBL ([D] ijor, d'après son relevé de la puce décapsulée, atari-forum p294554, copie `extern/datasheets/atari-forum/11-Shifter/t29658.txt`). Depuis le 2026-12-13, NeoST la garde aussi sur les trames truquées du ST
  (`src/core/ShifterMixed.cpp`), jugé par Omega Demo filmée sur un vrai ST. Reste à comparer beescrn4.prg, état de réveil
  par état de réveil.
- **Ligne de 14 octets, restes** · P3 ⏸ matériel · [F] · 2026-12-30 — réglée sur ST ([relevé](docs/ATARI_FORUM_MESURES.md#la-ligne-de-14-octets-et-le-classeur-de-2013)).
  Restent le STE, qui n'a que le modèle GSTMCU, et la haute résolution tenue au-delà de 56 (dates du classeur, soit 54 en cycles NeoST), où ce modèle redessine la ligne.
  Tranche : le compteur vidéo relu sur un STE après la même bascule.
- **ST à MMU IMP** · P3 ⏸ source · [A] rapporté — cette MMU ignore la configuration de la banque 1 et lui applique celle de la banque 0
  (C. Zietz, cité à Atari-Forum p299780). `Bus::mmuTranslate` le fait pour STE et Mega STE ; tout ST y reçoit la règle « non IMP ».
  Tranche : quels ST portaient une IMP, puis une option si un logiciel les distingue.
- **STE et Mega STE : banque 1 et bits 0-1 de `$FF8001`** · P3 ⏸ matériel — banque 1 calquée sur la banque 0 comme Hatari
  (TOS 2.06 → phystop $400000, config non reconnue — cohérent avec FAQ comp.sys.atari.st §3.1.1 / SIMMFIX ; MAME
  `stmmu.cpp` contredit) ; $FF8001 bits 0-1 et banque 1 de 128 Ko à confirmer sur vrai STE. Voisin de « ST à MMU IMP ».
  Code : `Bus::mmuTranslate`, `memConfigForBytes` (`MachineType.hpp`). → `docs/HATARI_MAPPING.md` § 1 (RAM_SetBankSize)
- **Résolution du GST Shifter au RESET (STE, Mega STE)** · P3 ⏸ matériel · [F] — réglé pour le ST : son Shifter a un reset
  interne, LOAD et CS actifs ensemble (ijor, Atari-Forum p333240). Celui du STE, sans broche RESET lui non plus, n'a pas été relevé.
  NeoST remet les deux copies à 0. Tranche : le même relevé sur un GST Shifter.
- **Offsets de datation dérivés d'Hatari** · P2 ⏸ source — `kVideoCounterReadOffsetCyc`, `kSyncWriteOffsetCyc`,
  `kSpec512AlignCyc` : fidèles à `Video_CalculateAddress`, donc [D] ; la lecture du compteur est confirmée sur STE
  (`docs/STCPU_BENCH.md`). Pour `$FF820A` et la palette, le modèle GSTMCU prend les écritures plus tôt que NeoST et Hatari,
  et de vraies démos STE comme de vraies images Spectrum 512 lui donnent tort
  ([mesure](docs/STCPU_BENCH.md#le-pixel--une-écriture-du-cpu-la-trame-qui-sort),
  [règle](docs/REFERENCE_LADDER.md#règle--date-décriture-du-rtl-contre-logiciel-réel)). ⚠ read et write bougent par paire. Même famille,
  « à réduire » selon [`docs/RUSTINES.md`](docs/RUSTINES.md) (« constantes réglées sur des images et non déduites du
  matériel ») : `kMedCal` (`src/core/Shifter.cpp`, −4 px en moyenne résolution, `NEOST_MED_CAL` pour l'essai A/B), que le
  commentaire du code dit calé à 0 px sur l'oracle Hatari de l'écran greetings de No Cooper (2026-07-08), et les décalages
  de `Shifter.cpp` (13/9/5/1 ; voir « Scroll matériel droite 13/9/5/1 px : décalage de 4 px non appliqué »). Tranche : la date
  d'une écriture `$FF820A`/`$FF8240` mesurée sur le fer, ou une netlist du ST pour la lecture.
- **Basse résolution PAL issue du reset** · P2 ⏸ source · [F] — le modèle GSTMCU garde une phase de
  plans décalée jusqu'à un passage par 60 Hz. Artefact du modèle ou effet réel ? Relevé de tiers.
- **Wakestate WS3 par défaut** · P2 ⏸ source · aligné Hatari — le modèle des quatre états est confirmé par le détecteur de
  Troed ([`run_wsdetect.py`](docs/REFERENCE_LADDER.md#les-verdicts-hors-étalons-pixel)). Le choix de WS3 comme défaut n'a
  que deux sources, faibles et contraires : le STFM de Troed démarre à froid en WS3 (atari-forum p=254222, 2014 ; une
  machine, de mémoire, sans comptage), le 1040 STF rév. C de ljbk en WS2 plus de neuf fois sur dix (p235023, 2013), WS3 y
  étant rare (p235571) — [citations](docs/ATARI_FORUM_MESURES.md#lignes-de-0-et-162-octets-stop-et-états-de-réveil).
  Tranche : une statistique de relevés de tiers, ou un tirage au reset en option (le cœur libretro en propose déjà un par
  chargement, [option](docs/LIBRETRO.md#état-de-réveil-vidéo-st)).
- **Closure : ligne stabilisée en haute résolution, restes** · P3 ⏸ matériel · [F] · 2026-12-12 — le STE est tranché par la
  capture d'un vrai STE (VideoDB de DHS n° 799, [dossier](docs/CLOSURE_CHANTIER.md)). En WS2, le STF a deux images selon
  l'état du Shifter au démarrage, comme le dit l'auteur (2026-12-13, item suivant). Reste le défaut rapporté sur un vrai
  1040 STe (Buckethead, pouet 2017-02-18 : lignes noires de ~32 px, écran non nommé).
- **STF : date exacte des écritures du Shifter** · P3 ⏸ matériel · [F] · 2026-12-13 — deux constantes déduites de vrais ST
  (Closure, Omega Demo) : écriture de résolution 62 ns plus tard que sur STE, deux phases possibles du diviseur du
  Shifter (`NEOST_SHIFTER_STATE`). Restent la fin de ligne, une colonne avant celle que l'OSSC relève en WS1 et WS3 (le rendu suit le relevé), et les
  plans de la première ligne de `shforstv`. CS du Shifter est relevé depuis le 2026-12-30 ([ijor](docs/ATARI_FORUM_MESURES.md#cs-et-load-du-shifter-sur-un-vrai-st)) :
  même date que sur le STE. Les 62 ns seraient donc internes, et dix portes n'en expliquent que le quart. Tranché par : les pixels d'un STF
  après une bascule datée.
- **STE, plein écran avec scroll fin : colonne absolue** · P3 ⏸ matériel · [F] — les mots, les colonnes entre elles et le
  bord gauche masqué (une à deux dizaines de colonnes) suivent le modèle du Shifter. Sur un vrai STE, la même logique
  donne le bon bord pour le retrait court (VibeCoding) ; pour la ligne de 230 octets elle n'est pas vérifiée. Tranché
  par : une capture de Tekila ou d'E605 où l'on voit la bordure gauche.
- **Branche STE de la Glue : overscan des démos STE à rejouer** · P3 ⭘ — `Preload_Start_*` (table `VideoGlue.hpp`, utilisée
  par `VideoGlue.cpp`) et `LEFT_OFF_2_STE`/`_MED` sont désormais gérés ; l'overscan des démos STE (E605, DHS) reste à
  rejouer contre l'oracle. → `docs/CYCLE_ACCURACY.md` (branche STE, V1)
- **Trame moyenne qui ouvre ses bordures : la première les perd** · P3 ⭘ · [F] — une trame en moyenne résolution
  prend le chemin bas (bordé) quand la trame PRÉCÉDENTE a ouvert une bordure (`glue_.bordersTrick`, `vOverscan`,
  `src/core/Shifter.cpp`, choix de `frameMode_`). La 1ʳᵉ trame qui ouvre ses bordures en moyenne les perd donc
  encore : le pronostic porte sur la trame d'avant. Source : CHANGELOG 2026-11-13, « Closure : bordures des trames
  moyennes ; zoom adaptatif d'Enchanted Land » ([archive](docs/archive/CHANGELOG_0.6.md)).
- **Scroll matériel droite 13/9/5/1 px : décalage de 4 px non appliqué** · P3 ⭘ · [F] — l'algèbre qui a corrigé le
  retrait gauche MED (2026-08-30) puis le retrait gauche standard (2026-11-18, 4 px) dit aussi les cas de scroll
  « hardware » 13/9/5/1 décalés de 4 px. Ils gardent leurs valeurs (`LINE_SCROLL_13_CYCLE` … `LINE_SCROLL_1_CYCLE`,
  `displayPixelShift` = 13, 9, 5, 1, `src/core/VideoGlue.cpp`, port de [D] video.c:1704 @ f0736b24), faute
  d'exhibiteur : aucun étalon ne les exerce (balayage des masques sur les 10 500 trames de Closure : `sh` ne vaut
  que 0 ou −4). Même [F] : le repère du 2026-11-18 suppose le même retard de pipeline après DE sur une ligne
  normale et sur une ligne à retrait gauche. Tranché par : un programme qui pose ces quatre scrolls, comparé à un
  relevé ou à Hatari (voir aussi « Hardscroll 4 px de Paulo Simoes », § 5.3). Sources : CHANGELOG 2026-11-18, « Plein
  écran : le retrait gauche standard sortait 4 px à gauche » ([archive](docs/archive/CHANGELOG_0.7.md)) ; 2026-08-30,
  « A40 est FERMÉ : les 4 px de Closure étaient à nous, les 144 px d'`overscan_top` sont à Hatari »
  ([archive](docs/archive/CHANGELOG_0.6.md)).
- **Longueurs de ligne de DrCoolZic par état au démarrage** · P3 ⭘ · [F] — six longueurs de ligne (230, 186, 204, 80, 54
  et 0 octet) à prendre comme cas de test ([E] [Overscan Techniques v1.0](docs/ATARI_FORUM_MESURES.md#longueurs-de-ligne-de-drcoolzic-et-test-haute-résolution-de-troed)).
  [F] Comparer adresses lues et pixels affichés pour chaque état au démarrage. Utiliser aussi
  `02-Hardscroll/p236184/beeshft3.zip`.
- **Test haute résolution avancé de quatre cycles** · P3 ⏸ matériel · [F] — Pour l’avance de quatre cycles du test haute
  résolution proposée par [Troed](https://www.atari-forum.com/viewtopic.php?p=239022#p239022), balayer les écritures par
  pas de deux cycles sur ST et STE, en observant le départ des lectures et le premier pixel.
  [Section](docs/ATARI_FORUM_MESURES.md#longueurs-de-ligne-de-drcoolzic-et-test-haute-résolution-de-troed).
- **Delirious Demos IV : Fulltrax quitte aussitôt** · P3 ⏸ matériel · [F] — Vodka est clos (image abîmée, [CHANGELOG 0.7.8](docs/archive/CHANGELOG_0.7.md)).
  À un lecteur (`--drive-b off`, disque B inséré à la demande), Fulltrax démarre puis repart, sauf si une touche autre
  qu'Espace a été frappée pendant le chargement : sa boucle lit `$FFFC02` sans tester RDRF et quitte sur le `$B9` (Espace
  relâchée) que le RDR garde depuis le menu ([études de cas](docs/CASE_STUDIES.md), ligne Delirious Demos IV). [F] Contenu
  du RDR à l'entrée de Fulltrax sur le silicium. Tranché par : un vrai STE à un lecteur, Fulltrax choisi par Espace sans
  autre touche.
- **STE : juger NeoST sur les vidéos de vrais Atari de la VideoDB de DHS** · P2 ⭘ · [A] rapporté — 252 captures
  ([`data/dhs_videodb_atari.tsv`](data/dhs_videodb_atari.tsv) : 148 ST, STE et Mega STE, 104 Falcon). Titres déjà
  concordants et limites de la vidéo composite :
  [VideoDB de DHS](docs/HARDWARE_SOURCES.md#vidéos-de-vrais-atari--videodb-de-dhs). À faire : *Atari STe 20 year
  megademo* (fiche n° 258), suivie dans « Ordre de reprise ».
- **STE : régimes stables du Shifter** · P3 ⏸ matériel · [F] · 2026-12-12 — le modèle du Shifter
  (`src/core/ShifterMixed.cpp`) rend les trames truquées du STE ; 32 formes de lignes identiques au modèle matériel
  (`tools/run_stcpu_lines.py`), VibeCoding et {Closure} jugées sur vrai STE. Reste une forme, la moyenne résolution posée
  dès le début d'une ligne ordinaire : le Shifter y a plusieurs régimes stables et le résultat dépend de tout ce qui
  précède. Tranché par : une capture de cette ligne sur un STE, après un démarrage à froid.
- **GLUE : haute résolution tenue plus de 24 cycles** · P2 ⭘ · [D-RTL] contre [D] — 460 → 508 et 0 → 48 : NeoST (règles
  d'Hatari) masque une ligne et compte d'autres octets que le GSTMCU. Ces trames gardent l'ancienne recopie, faute de
  longueur de ligne sûre. Comparer les bords du DE au banc, puis chercher un logiciel réel qui tranche.
- **Coût du modèle du Shifter sur les petites machines** · P2 ⭘ — 1,8 ms par trame truquée sur un Mac M1 ; à mesurer sur
  Raspberry Pi 4 et 5 avant d'annoncer la borne. Piste : sauter les lignes sans DE et traiter un groupe de seize pixels
  d'un coup quand rien ne change.
- **Retraits de bordure : phase de rechargement du Shifter** · P2 ⭘ · [F] — balayer la bascule MED et le retrait court STE avec scroll 336 dans le banc au pixel. Comparer les décalages au modèle `shifter_video.v` @ `4a6db7cc` [D-RTL], puis les vérifier sur le fer. Gardes : No Cooper, Punish Your Machine et les démos DHS. [Banc CPU + GSTMCU](docs/STCPU_BENCH.md)
- **Démos de bordures encore à reproduire** · P3 ⏸ média · [F] — obtenir les démos libres Death of the Left Border (TNT), Gen4 Demo et HighResMode (Paradox). Relever respectivement le retrait sans stabilisateur, le réveil de STOP avant le retrait haut et la phase MED sur une ligne STE de 508 cycles. Hatari @ `36a8acf0` fournit des points de comparaison. [Écarts Hatari](docs/HATARI_DIVERGENCES.md)
- **Vidéo — mesures sur Atari** · P2 ⏸ matériel · [F] — comportement électrique de
  NO_SYNC/SYNC_HIGH et confirmation au fer de tout ce § 3.1.
- **Bits 3, 7 et 11 de la palette relue sur ST** · P3 ⏸ matériel · [F] — NeoST les rend à 0. Hatari les tire au hasard (`video.c:5507 @ f0736b24`, « not defined », selon la dernière activité du bus), sauf si le PC est hors RAM. Pirates [cr Delight] relit ainsi sa palette, sans effet à l'image. Tranche : relire ces bits sur le fer, ou modéliser le dernier mot du bus.
- **Octet `$FF8261` relu** · P3 ⏸ source · [F] — `gstshifter.v:121 @ 4a6db7cc` rend $00 en octet bas ; NeoST garde l'alias de
  `$FF8260`, comme Hatari. Bloc « moyen » : le RTL ne l'emporte pas. Tranche : relevé sur STE.
- **Shifter arrêté (res 3 / `$FF8261`)** · P3 ⏸ matériel · [F] — exercé par what.if.game (étalon `whatifgame`, identique à
  Hatari) et par le banc au pixel ([résultats](docs/STCPU_BENCH.md#le-pixel--une-écriture-du-cpu-la-trame-qui-sort), ligne
  `res3`) : le modèle garde la phase d'une trame à l'autre, NeoST la remet à 0 à la VBL, comme Hatari. Restent : noir franc
  ou couleur 0, comportement sur STE. Le vrai modèle passe par la logique de recharge (item suivant).
- **Logique de recharge du Shifter ST (relevé d'ijor)** · P2 ⭘ · [D] schéma — registre des 4 LOAD,
  compteur de pixels chargé à 4 dans les bordures, recharge quand il déborde, horloge pixel coupée en
  résolution 3 : schémas d'ijor (atari-forum t=29658, `extern/mistery/doc/ShifterSchemWip.zip`), RTL de
  slingshot qui les suit (`shifter_video.v @ 4a6db7cc`). C'est lui qui décide quand une phase persiste et
  quand un stabilisateur la réaligne ; il expliquerait aussi le défaut « un bloc de 16 pixels sur deux »
  et le hardscroll LO/MED/LO. NeoST rend ligne par ligne comme Hatari : il faudrait suivre ces deux
  compteurs à chaque LOAD et à chaque bascule de résolution, puis vérifier au banc (`res3`, `med2`) et sur
  les démos plein écran (étalons `hatari`) sans en déplacer aucune. Notes du forum :
  `~/Downloads/atarist-silicon/atari_forum_decap_notes.md`.
- **Décodage Mega STE** · P3 ⏸ schéma · [D] — la carte porte un GSTMCU ([B] schéma rév. 2 f. 5, U501), comme le STE, mais aussi
  un SCU et des PAL. Reste au modèle Hatari ce qui dépend d'eux. Tranche : les équations de ces PAL.
- **Aspect du SC1224 : restes** · P3 ◐ — l'image couleur des ST, STE et Mega s'affiche à 1,40 depuis le 2026-12-27
  (`neost::lineStretch`). La hauteur des lignes à 50 Hz est établie par le schéma du moniteur (2026-12-30). Reste le
  Falcon réglé sur « RGB (SC1224 type) », gardé à 1,60 en 320 × 200.

### 3.2 MFP 68901

- **Fiche contre code, restes de l'audit** · P2 ⏸ source · [B] contre [D] — marqués `⚠` dans `src/io/Mfp.cpp` et `Mfp.hpp`. TxDR : la fiche fixe la règle (« captured on the last low-to-high transition of the DS pin », MC68901 § 5.2.1 p. 5-5, relu le 2026-11-11) mais pas la date de ce front face à l'horloge où NeoST lit (`liveNow`), qui dépend du placement des états d'attente du MFP dans le cycle : 2 à 6 cycles, de sens non établi, et `mfp_poll` concorde aujourd'hui à l'octet avec Hatari. Prescaler changé en marche : NeoST tient dans la borne du concepteur (Mostek 1982, p. 9), la valeur exacte reste [F]. Tranche : la datation des états S d'un accès MFP sur le fer, le premier délai après un tel changement, ou un relevé de tiers. UE corrigé (`0ce2471`).
- **Attente du MFP hors du cas relevé** · P3 ⏸ matériel · [F] — trois cycles sur STFM ([A] Dio p=255994), pour une écriture et
  une lecture parties d'un cycle aligné. Quatre pour un départ impair, déduits de la fiche ([B]) ; même règle sur STE et Mega STE. Tranche : la même capture après
  un accès désaligné (code en ROM), puis sur un STE. → `Cpu68k::addMfpWaitCycles`.
- **Jitter des périodes Timer B** · P2 ⏸ cœur · [F] — sonde Super Hang-On : NeoST {512, 516, 508,
  520}, Hatari {512, 520, 504}. Dépend de la prise d'IPL (§ 9) : à rejouer sur le cœur actuel.
- **Tolérance du quartz MFP** · P3 ⭘ · [F] — la phase au reset est posée en option (`--mfp-phase-seed`, pas
  d'1/64 de cycle MFP) et ne change rien à la course de TOS 2.06 UK (3/256 sous 7 phases) : elle décale un
  timer d'au plus 3,26 cycles CPU. Ce qui fige le réseau de trajectoires, c'est le rapport exact CPU/MFP ; un
  autre quartz (`--quartz 32042|32216`) donne 0/256. Sur le fer, les deux quartz s'écartent de quelques
  dizaines de ppm (HWTST : STE PAL 8 020 7xx-8 021 2xx Hz), soit ~50 cycles par ppm sur ce trajet. À poser :
  une graine de tolérance du quartz MFP (±ppm), en option (`docs/CASE_STUDIES.md`). Tranché par : la
  dispersion des quartz MFP relevée sur plusieurs machines.
- **USART** · P3 ⭘ — recherche SCR bit à bit, parité physique, réacquisition et CIP au milieu d'un caractère (récepteur
  bit à bit, § 6.1.1), phase du premier front TC. BREAK reçu en bouclage fait le 2026-11-12 ; [B] MK68901 p. 16 pour
  les canaux de début et de fin. [F] Dater la détection par SO et IPRA sur un 68901. Émission (USART TX cadencée) :
  restent premier front TC, synchro et forme d’onde BREAK ; la durée du stop de reprise après BREAK est une déduction du
  manuel MC68HC901 p. 7-8, avec ancrage MMIO ; la phase du premier front TC et l’onde restent abstraites. Réception :
  réacquisition en milieu de caractère encore approximative ; en mode synchrone, la recherche décalée au bit près et les
  erreurs de parité du fil restent ouvertes.
- **USART synchrone du 68901 : relevé sur carte** · P3 ⏸ matériel · [B] — aucune mesure sur carte pour le moment. Les deux
  règles suivies par NeoST (SS=1 élimine les répétitions du mot de synchronisation ; une donnée différente ne remet pas le
  récepteur en recherche) reposent sur [B] Mostek MK68901, décembre 1982, p. 12-13 (`Mostek_MK68901_1982-12.pdf`, SHA-256
  `3598c321d8530bcbbac26843dadeb308711463ce63e5130d576b226439b9ab15`). Tranche, pour passer de [B] à [A] : sur un ST ou un STE,
  lancer `MFPSYNC.PRG` (`python3 tools/make_mfp_sync_probe.py`) et relever RSR, IPRA et UDR après chaque mot, pour SS=0 et SS=1.
  L'expérience ne mesure ni le décalage initial en bits ni la réception avec erreur de parité (item **USART** ci-dessus).
  [Protocole et valeurs attendues](docs/MFP_SYNC_MEASUREMENT.md)
- **Datation d'AER à deux cycles** · P3 ⏸ source — « Datation AER à deux cycles différée faute de qualification
  primaire suffisante » : rien d'autre n'est écrit, ni au TODO, ni dans `docs/HATARI_DIVERGENCES.md`, ni dans
  `src/io/Mfp.cpp`. À instruire (quelle source donne ce retard ?) ou à écarter. Source : CHANGELOG 2026-10-19,
  « Fidélité matérielle, suite : bornes ACSI et IRQ RX/GPIP » ([archive](docs/archive/CHANGELOG_0.6.md)).
- **Gigue du MFP avec le joystick** · P3 ⏸ matériel · [F] — [A] chrhe observe sur STE une gigue avec le joystick et une
  séparation par Timer B à la ligne 184 ([relevé et séquence de contrôle](docs/ATARI_FORUM_MESURES.md#gigue-du-mfp-avec-le-joystick)).
  [F] Tracer simultanément ACIA, GPIP4, DE, IPL et IACK, avec et sans mouvement. Séparer le réveil HBL du service MFP.
- **Obnoxious : TxDR écrit pendant que le compteur vaut 01** · P3 ⏸ matériel *(priorité proposée ; source : « à mesurer
  sur le fer »)* — la fiche MK68901 dit qu'écrire TxDR pendant que le compteur vaut 01 charge une valeur **indéterminée**
  (MK68901, SGS-Thomson, déc. 1988, p. 10/33) ; Obnoxious (Inter, 1995, Falcon030) le fait dans la moitié des phases quand
  elle installe son mixeur sous Timer D. Un vrai Falcon qui ne se fige jamais désignerait ce point, ou la latence du
  prescaler au départ en /200, que rien ne date pour un départ après un arrêt à 01. Tranché sur le fer par : la démo
  relancée une vingtaine de fois à froid sur un Falcon (une sur dix environ doit se figer au même endroit, en noir juste
  après l'écran 800 × 240 du début), ou la durée d'un `andi.b` sur le MFP mesurée à l'analyseur logique. Voisin de « Fiche
  contre code, restes de l'audit ».
  [Étude](docs/CASE_STUDIES.md#obnoxious--tddr-du-timer-d-écrit-avant-larrêt-course-de-la-démo-2026-12-05).

### 3.3 Blitter

- **Blitter vers le MFP : attente de /DTACK** · P3 ⭘ · [D-RTL] · 2026-12-30 — le blitter d'ijor attend /DTACK, NeoST compte 4 cycles pour un
  accès au 68901 (`src/core/Bus.cpp`, `rdMfp`). À porter avec les autres puces lentes. Aucun titre connu. Durée à mesurer : blit vers
  $FFFA01 sur un STE.
- **Tranche du blitter après une fin de tranche du processeur** · P3 ⏸ matériel · [F] — 63 ou 64 accès de données selon que le
  processeur a posé un accès sans cycle interne : [A] rapporté, Cyprian (STE et Mega STE, Atari-Forum p402053 et p402257) et ijor (p402066).
  Reste la fenêtre exacte, 2 cycles dans NeoST (`Blitter.cpp`, `kResumeCountWindow`). Tranche : compter les accès avec EXG, NOP et
  MULU avant la reprise, sur un STE (test de vérité repris du banc : un STE qui compte les accès d'une tranche sous une
  boucle d'EXG). [B] M68000UM Rev 8 § 5.2.2 p. 5-15 donne le mécanisme sans le chiffrer : BG est retardé seulement si le
  processeur a déjà décidé son prochain cycle. Hatari (`blitter.c:69-79 @ f0736b24`) annonce 4 cycles et précise « my
  guess ». Mega STE à 16 MHz : NeoST y garde la fenêtre de 4 cycles d'Hatari, seul témoin (`Blitter.cpp`,
  `kPreStartCycles`). → [tableau des tranches](docs/STBLITTER_BENCH.md#verdicts-du-banc-et-règles-retenues).
  [F] [ijor](https://www.atari-forum.com/viewtopic.php?p=402066#p402066) propose qu’un accès CPU soit parfois compté dès
  la mise à 1 de BUSY. Varier les périodes internes sans accès bus de l’instruction de départ. Relever séparément le
  nombre de mots, les cycles d’arbitrage et le premier accès CPU. Les résultats de
  [BLITTST](https://www.atari-forum.com/viewtopic.php?p=412763#p412763) doivent rester associés à la référence de puce.
  [Comptes de Cyprian](docs/ATARI_FORUM_MESURES.md#blitter-du-ste-et-du-mega-ste-63-accès-sur-65-cycles).
- **Blit HOG long : Windows et Android non vérifiés** · P3 ⭘ — coroutine compilée seulement en croisé
  pour Windows (fibres) et Android (fil dédié). Web : vérifié sous Chrome 157 et Firefox 160
  (`tools/check_web_jspi.mjs --browser`, WebDriver BiDi), et le 2026-12-19 sous Safari 27.2 par une page
  sonde (245 trames livrées pendant le blit, rAF à 60 tours/s ; DEV.md § Builds spécialisés) ; cadence de
  Firefox sans écran non établie (sous 60 tours rAF/s avant le blit, contrôles sautés).
- **DMA externe et blitter : instant de la cession** · P3 ⏸ matériel · [F] — le blitter cède aux autres DMA dans les deux
  modes ([B] manuel du BLiTTER § 4.6, p. PDF 16), et NeoST sert le DMA disque entre deux accès. [B] TA-4021 f. 1 : la
  demande n'est prise qu'en fin d'`/AS`, l'accès en cours s'achève donc. Reste le nombre de cycles perdus à la cession.
  Tranche : une trace de BGACK et DMARQ. Le banc du blitter (`tools/run_stblitter_bench.py`) ne couvre pas ces disputes
  de bus : son DMA, disquette, et l'attente du blitter pendant ces accès.
  → [banc du blitter](docs/STBLITTER_BENCH.md#ce-que-le-banc-du-blitter-ne-couvre-pas)
- **Banc du blitter : le blitter qui s'écrit lui-même, et les zones fautives** · P3 ⭘ *(priorité proposée)* — le banc
  `tools/run_stblitter_bench.py` (NeoST contre fx68k et `stBlitter.sv`) n'a aucun programme où le blitter s'écrit
  lui-même ou lit ses registres, ni où il vise une zone fautive (bus error). Sur Mega STE, la porte d'échange rejoue le
  blit sur ses propres registres, NeoST contre NeoST (`docs/CPU_SWAP_GATE.md`) : aucun verdict extérieur.
  → [banc du blitter](docs/STBLITTER_BENCH.md#ce-que-le-banc-du-blitter-ne-couvre-pas)
- **BLITTIME : blits partagés absents du banc** · P3 ⭘ — accord sur les 390 mesures de DarkLord ([A] Mega STE,
  [relevé](docs/ATARI_FORUM_MESURES.md#blittime-sur-mega-ste)). Le banc est entièrement en HOG : il reste les blits
  partagés avec le CPU, absents du banc.
- **Front GPIP3 du blitter** · P3 ⏸ matériel · [A] [polarités des deux cartes](docs/ATARI_FORUM_MESURES.md#polarité-de-gpip3)
  reproduites par BLITBUG sur STE et Mega STE. [F] Dater le front par rapport à la dernière écriture
  sur une carte à blitter externe et une C302183-001. Vérifier l’IRQ avec les deux polarités d’AER.
- **Blitter du Falcon : départ et 8 MHz** · P3 ⏸ matériel · [F → A] — accès de 5 horloges, prise et restitution du bus suivent les
  [captures de redpixel](docs/BUS_FALCON_MESURES.md#prise-et-restitution-du-bus) depuis le 2026-12-28. Restent : le délai entre l'écriture
  de BUSY et BGACK (une seule occurrence) et le blitter à 8 MHz (bit 2 de `$FF8007` à 0), qui garde les valeurs du ST.
  Reste aussi le temps réel des portes du COMBEL, qui séparerait 4 et 5 horloges pour le blitter : la simulation de la
  netlist donne 4 horloges par accès, redpixel en mesure 5 ([netlist du COMBEL](docs/COMBEL_NETLIST.md#grade)).
- **Première passe de BLITTST à 64 ou 63 accès** · P3 ⭘ — [A] tiers,
  ijor, t=40138 p=412763 (test qui compte les mots d'une passe non-HOG, une vingtaine de machines) :
  $003F sur les blitters SGS-Thomson C101643-011 (1040 STfm datecode 9018, 1040 STE datecode 8942,
  Mega STE, Mega ST 1), $0040 sur National MM9092V, IST et la plupart des STE. Hatari rend $003F,
  MiST et MiSTer $0040. [Le test lit le compteur X](docs/SILICIUM_MESURES.md#dma-et-blitter-du-st--relevés-exxos).
  Sur un même STE, exxos obtient les deux résultats après échange du CPU. Vérifier la
  phase BR après l’écriture de BUSY avant de lier le comportement à une référence de puce.
- **Débit HOG/BLIT relevé par Cyprian** · P3 ⭘ — [A] tiers, t=26988 p=259999 (2014) : durées HOG et BLIT pour 52 Mo sur
  Falcon 030 à 16 MHz et 1040 STE ([relevé](docs/HARDWARE_SOURCES.md#autres-tests-du-blitter-relevés-sur-le-fer)). Rejouer
  avec son programme (à rapatrier) et comparer.
- **Résidu blitter/IRQ Mega STE 16 MHz** · P2 ⏸ IACK — voir « Latence IACK MFP » (§ 9). → `docs/HATARI_MEGASTE_AUDIT.md`

### 3.4 Son — YM2149, DMA STE, Microwire

- **Niveau du son DMA face au YM : valeur exacte** · P3 ⏸ matériel · [F] — `kDmaGain` = −0,087 depuis le 2026-12-27, milieu de la
  fourchette −0,073 à −0,101 que donnent les schémas ([B] déduit). La tranche : enregistrement d'un STE, YM (trois voies) et DMA à
  pleine échelle, qui dirait aussi si U507 écrête.
- **Filtre de sortie du son DMA** · P3 ⏸ voulu · [B] — l'addendum STE d'Atari (25 mai 1989,
  § « Overview » du son DMA) décrit un passe-bas à quatre pôles, à capacités commutées, coupant à
  40 % de la fréquence d'échantillonnage, puis un deux-pôles fixe à 16 kHz, avant le LMC1992 ; le
  schéma STE C300780-001 f. 5 porte le MF4 (cf. `DmaSound.hpp`). NeoST, comme Hatari, n'a que le FIR
  (1,2,1)/4 d'anti-repliement : à 6 258 Hz, le vrai STE coupe vers 2,5 kHz. Changement audible de
  tout son DMA. Gardé comme possibilité, sans intérêt pour l'instant : décision de l'auteur
  (2026-11-27), le filtre dégrade la qualité du son. Si on y revient, le type de filtre se tranche
  par la fiche du MF4 ([B] National TL/H/5064, 1994, p. 1 : Butterworth d'ordre 4, horloge/coupure 100:1 pour le -100). Le TT a le même ([B] TT030 Field Service Manual C302483-001
  rév. B § 2.3.2.2 : quatre pôles à 40 % de la fréquence d'échantillonnage, puis deux pôles à
  15 kHz ; [B] schéma C301762-001 f. 8 : MF4-100 U802/U809 cadencés par FCLK, br. 25 du
  SNDSHIFTR, puis deux étages LF347), non modélisé non plus. FCLK du TT : [B] déduit, 40 × la fréquence
  d'échantillonnage ; non mesurée.
- **Filtres analogiques du STE** · P3 ⭘ · [B] schéma C300780-001 f. 5 — le YM passe un pôle à 15,9 kHz et les liaisons coupent
  sous 2 Hz ; NeoST a le filtre PWM de Hatari et un passe-haut à 15 Hz. À juger à l'oreille et sur un enregistrement de STE.
- **TAI du STE sur la grille de SCLK** · P3 ⭘ · [B] schéma STE f. 2-3 — le 74LS164 U900 est cadencé par SCLK ; NeoST compte
  sur l'horloge du bus. Phase seule, 0,13 % sur la durée.
- **Bit 3 de `$FF8937` tenu à 1** · P3 ⏸ matériel · [B] SDMA.TXT l. 721-723, « Not self clearing » — NeoST n'agit qu'au front.
  Un programme qui laisse le bit à 1 resterait peut-être muet sur un Falcon.
- **Gain du PSG vers l'ADC du Falcon** · P3 ⏸ matériel · [B] Service Guide p. PDF 163, division par 10 — NeoST n'applique que la table
  de Hatari. [B] déduit (YM3439 p. 9, CS4216 p. 4-78) : 0,058 à 0,101 de la pleine échelle pour trois voies ; NeoST rend 0,10, la borne haute. À chiffrer par un enregistrement.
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
- **Port A du YM2149 avec R7 = 0** · P3 ⏸ matériel · [B] contre logiciel réel — la fiche (§ (3) p. 6) met le port en entrée ;
  `what.if.game` y choisit pourtant ses lecteurs. Tranche : la tension d'IOA1 sur un vrai ST, R7 = 0 et R14 = $FD. Même mesure pour
  R14 au reset (0 selon la fiche, $FF chez NeoST).
- **Attente du YM2149 sur TT** · P3 ⏸ source · [F] — quatre cycles par instruction, héritage du ST ; un cycle par
  accès sur 68000 ([B] ST-4081 f. 8). Tranche : une suite de `move.b` vers `$FF8800` chronométrée sur un TT.
- **Phase de R13 entre le bus et la grille du YM2149** · P3 ⏸ matériel — `testYmEnvelopeRestartEdge` (`neost-selftest`)
  réécrit la même valeur de R13 un cycle bus avant ou après un front de la grille interne à 250 kHz et vérifie le
  redémarrage du motif et du diviseur dans le PCM ; la phase absolue entre le bus et la puce reste à mesurer sur matériel.
- **YM : comparer les formes d'onde** · P3 ⏸ matériel — accord sur les 4 096 triplets ST Replay ([A] 1040 STF de Paulo
  Simoes, [tables](docs/ATARI_FORUM_MESURES.md#niveaux-fixes-du-ym2149-tables-de-paulo-simoes)). Il reste à comparer les
  formes d’onde : Quartet en fonctionnement, l'enveloppe et le filtrage analogique ne sont pas jugés.

### 3.5 Disquette et disques — WD1772, DMA, ACSI

- **Préchargement DMA en écriture** · P3 ⏸ matériel · [A/F] — [STE et Gigafile](docs/SILICIUM_MESURES.md#dma-et-acsi),
  32 octets lus avant la commande ACSI, modélisés sur STE depuis le 2026-12-28. Reste à dater BGACK par rapport à
  SCREG, à tester l’adresse reprogrammée après le compteur et la relève des deux banques sur disquette.
  Sonder FCS, BGACK et DRQ sur STE puis sur ST avant d’étendre le modèle. [F] L’instant précis de BGACK, l’extension au
  WD1772 et l’abandon du préchargement si l’adresse est réécrite avant la première consommation restent à vérifier.
- **WRITE TRACK / READ TRACK sur ST et STX** · P3 ⭘ · [F] Mesurer la position de la
  marque après WRITE SECTOR sur une piste aux écarts atypiques et le comportement
  lorsque les données recouvrent l’ID suivant ou franchissent l’index. Comparer les
  captures de la même piste avant et après écriture sur un vrai WD1772.
- **Relecture de `$FF860E` sur Mega STE** · P3 ⏸ matériel · [B] contre [B] — « WRITE ONLY » dans le source du TOS
  (`bios/sparrow/flop.s`, Pratt 1990) ; les équations de la PAL U407 (`CLKCTL16.DOC`) pilotent D0 et D1 en lecture. NeoST rend
  `$FF`. Tranche : une lecture sur le fer, ou les équations de la PAL UA02.
- **ACSI : essai Idris OS** · P3 ⏸ média — délai de fin de DMA repris d'Hatari pour lui ; jamais tenté. Aucune
  image libre : le dépôt de préservation 9nut/IDRIS-OS-for-Atari-ST n'a pas de licence (vérifié le 2026-11-12).
  Relever sur un disque ACSI la fin du transfert, la phase de statut et le front d'IRQ, puis
  confronter le délai fixe à ces trois dates ([B] *Atari ACSI Application Notes*, 1985, p. PDF 5 et 7 ; délai de la cible [F]).
- **Compteur DMA en écriture** · P3 ⏸ source · [F] — décrémenté au 33ᵉ rechargement de 16 octets
  (Hatari, NeoST) contre le 32ᵉ (MiSTery `dma.v` ; écart MA-20 de `docs/MAME_DIVERGENCES.md`) ; ni l'archive des ASIC Atari ni le manuel TT ne
  décrivent la puce C025913. L'ID sans données relancé jusqu'au 5ᵉ index n'a pas encore été
  observé sur un titre (seul cas : Lethal Xcess disque 1, piste 79 face 1, jamais lu par la
  recette). Les [traces ACSI de Zietz et le pilote AHDI](docs/SILICIUM_MESURES.md#dma-et-acsi)
  permettent d’étudier le préchargement. Pour trancher le décompte, relever $FF8606 bit 1
  pendant une écriture de deux secteurs sur ST ou retrouver le schéma du C025913. [F] Fenêtre de lecture : $FF8606
  bit 1 autour des 32ᵉ et 33ᵉ blocs de 16 octets ; la fiche interne du C025913 reste à retrouver.
- **WD1772, restes de l'audit** · P3 ⭘ · [B] contre [D] — marqués `⚠ [B]` dans `src/io/Fdc.cpp` : $Dx annulé si une commande suit à moins de 16 µs. Deux écarts voulus protègent de vrais programmes : TR/SR écrits pendant BUSY (Delirious Demo IV) et commande remplacée pendant BUSY (Overdrive Demos). La fiche WD1772-02 (1986, p. 1-29, 1-31, 1-42) confirme ces trois écarts. Même document, p. 1-28 : WPRT est échantillonné à la réception de la commande, NeoST le relit à chaque octet.
- **WRITE SECTOR : première rafale DMA face à Hatari** · P3 ⭘ — sonde `fdc_write` du banc temporel
  (`tools/run_timing_oracle.py`) : intervalles et fin identiques à Hatari à la résolution du banc (un tour de
  scrutation, 22 cycles), mais « écart relevé, non tranché : la première rafale arrive ~9 500 cycles plus tard chez
  NeoST (angle de rotation à l'armement) ». `docs/HATARI_DIVERGENCES.md` ne consigne pour `fdc_write` que l'écart
  accepté de 184 cycles en fin de commande. Non remesuré depuis (l'angle du disque à la mise sous tension a changé
  le 2026-12-31 sur Falcon) : rejouer la sonde, puis trancher ou consigner l'écart comme voulu. Source : CHANGELOG
  2026-10-20, « DIVU/DIVS rétabli, écriture DMA disquette comparée, outils AppImage épinglés »
  ([archive](docs/archive/CHANGELOG_0.6.md)).
- **Banc temporel : erreurs FDC non couvertes** · P3 ⭘ — `tools/run_timing_oracle.py` compare à Hatari la lecture
  (`fdc_read`), la lecture STX (`fdc_read_stx`) et l'écriture (`fdc_write`) ; aucune des vingt sondes de
  `tests/reference/timing_hatari.json` ne date une commande FDC qui se termine en erreur (RNF, CRC, lost data).
  [Banc](docs/HATARI_AUTOMATION.md#comparaison-temporelle-des-irq).
- **ACSI : image aux octets inversés non détectée** · P3 ⭘ — `HDC_PartitionCount` d'Hatari (hdc.c:742) détecte une image
  byte-swap ; `Acsi` (compte des partitions) ne le fait pas. Cosmétique. → `docs/HATARI_MAPPING.md` § 4 (PartitionCount)
- **DMA du ST, restes** · P3 ⏸ matériel · [B] contre [C] — bit 2 de `$FF8606` : _Data Request Inactive_ (HW Spec 1986, p. PDF 30), 0 chez NeoST parce que le diagnostic Field Service l'attend et qu'un STF ne le montre à 1 que quelques cycles ([A] rapporté, Hatari `fdc.c:5046-5050` @ 36a8acf0) ; deux FIFO de 16 octets (Guide ACSI 1991 p. 11), préchargement initial limité au STE ; code d'erreur ACSI `$01` = « No Index » (p. 38), rendu pour un secteur introuvable.
- **DMA du Falcon : broches et retenue** · P3 ⏸ matériel · [B] SDMA.TXT l. 599-645 — `$FF860F` rend le latch écrit à la place des
  broches DISKCHNG, MDET1 et MDET2, et son bit 3 (DMA occupé) reste à 0 (bits 7, 6 et 2 selon la disquette,
  [B] SDMA.TXT l. 599-627 ; le bit 3, état du DMA, est sourcé par le TOS d'Atari mais sa durée à 1 n'est pas modélisée). Tranche : lire `$FF860E` sur un Falcon, disquette DD puis
  HD, et pendant un transfert. [F] Vidage d'un nombre impair d'octets par le bit 5 de `$FF8606`.
- **Délais du WD1772 en haute densité** · P3 ⏸ matériel · [F] — pas de tête, stabilisation et préparation restent comptés à 8 MHz (`fdcClockHz`). Tranche : la durée d'un SEEK avec `$FF860E` = 3 sur un Falcon ou un TT.
- **Face absente d’un fichier ST** · P3 ⭘ · [F] — aucun contenu de la face omise : vierge ou formatée à l’origine ? Les cinq index avant RNF sont vérifiés sur une piste réellement sans ID (WRITE TRACK de $4E). La synthèse d’ID sur une face absente reste une convention héritée d’Hatari, à trancher par un dump ou une convention de format. → `docs/HATARI_DIVERGENCES.md`
- **DMA disque dans la ligne affichée** · P3 ⭘ · [F] — les écritures du CPU et du blitter après la lecture du mot sont suivies
  (`Shifter::noteRamWrite`), pas celles du DMA (`Bus::ramCycleWrite8`). Tranche : charger un secteur dans l'écran sur un vrai ST.

### 3.6 Clavier — IKBD HD6301, ACIA 6850, MIDI

- **Liaison série physique** · P3 ⭘ — formats du 6850 émis bit à bit au /64, erreur de trame et BREAK vus par
  la ROM depuis le 2026-11-12. Restent : diviseurs /16 et /1 côté CPU→IKBD (échantillonnage du SCI, 8 × 7812,5
  bauds, HD6301 p. 1247) ; PE/FE de l'ACIA clavier pour les formats non 8N1 ; phase SCI sortante (réponses IKBD,
  2026-10-18 : phase sous-octet encore approximative). [F] erreur
  de trame pendant la fenêtre de reset.
- **Vrai processeur du clavier, suites** · P3 ⭘ · 2026-12-13 — NeoST exécute la ROM du HD6301 quand l'image est là
  (`--ikbd-rom`, « Real keyboard processor », `src/io/IkbdMcu.cpp`). *Froggies Over the Fence*, *Transbeauce 2* et
  *Dragonnels* y tournent sans leur empreinte. Restent : *Chaos A.D.* et *Audio Sculpture*, dont aucune copie libre n'est
  connue (Utopos et Double Bubble : item suivant).
  [F] Sur carte, vérifier les bits inutilisés de $14, la lecture sans RAM, la durée du verrou
  d’écriture du compteur, et les erreurs de réception à débits différents avec la phase initiale : protocoles dans
  [Limites à mesurer sur le clavier](docs/HD6301_REGISTRES.md#limites-à-mesurer-sur-le-clavier).
  Retirer les empreintes du modèle par défaut demanderait une ROM libre du clavier : sans elle, il les garde.
- **Firmware IKBD, restes face à la ROM** · P3 ⭘ — `$19` suit la ROM depuis le 2026-11-12. Restent, pour le modèle
  par défaut : code 6301 custom (`Execute`), exécuté avec la ROM seulement ; délais de `$18` comptés sur la ROM, pas mesurés sur un IKBD ; anti-rebond des
  boutons de la souris ([C] HD6301V1, `$F186–$F1AD`), que les joysticks ont depuis le 2026-12-28 ; rejouer Utopos et
  Double Bubble, qui attendent le paquet de `$14` (aucune copie ici).
- **IKBD : Just Bugging (ACF)** · P3 ⏸ média — rejouer la démo : elle écrit au clavier pendant son reset. Le débordement est
  vérifié contre la ROM du 6301 (`tests/ikbd_reset_window_logic.cpp`).
- **ACIA MIDI** · P3 ◐ — [format TX immédiat et parité RX](docs/MC6850_MIDI.md).
  Restent FE sur deux mots contigus, BREAK externe et les [F] de phase au changement de CR.
  Mesurer sur ST le prochain départ lors du passage de deux stops à un entre les deux fronts.
  La source RX hôte est toujours à 31250 bauds 8N1 ; les erreurs physiques et la forme d’onde BREAK ne sont pas simulées.
- **ACIA : octets impairs sur ST** · P3 ⏸ source · [F] — vides comme Hatari ; STE et Mega STE suivent le GST MCU (cycle de la
  puce, écriture sur le registre pair, attente E-clock). Tranche : la netlist du GLUE du ST.
- **Paddles du STE, port vide** · P3 · [F] — `StePads::readAnalog` rend `$24` au repos, valeur d'Hatari. La carte
  (schéma STE rév. A f. 5) charge le condensateur par 1 MΩ quand rien n'est branché ; l'impulsion déborde alors sur le
  tour suivant du compteur de 8 bits (ST-4081 f. 31-32). La valeur lue dépend de C526, C532, C539 et C548, illisibles
  sur le scan (680 ou 880 pF). Tranché par : `$FF9211-17` relus sur un STE sans manette, ou la valeur de ces condensateurs.

### 3.7 Mega STE — SCC Z85C30, RTC RP5C15, cache

- **SCC, restes** · P3 ⭘ — délai de détection de BREAK et garde WR3 Rx Enable (le test « I SCC » du diagnostic s'en sert),
  autres fonctions de WR7', série hôte, X21, alignement de l'émetteur sur le récepteur et formats discordants. En SDLC,
  relever sur TT la position du front `/SYNC` dans le flux et les derniers bits remis en FIFO lors de cette coupure,
  la phase de la DPLL et la position
  exacte de l'abandon. La FIFO de statut et le débit nominal de la DPLL ne sont émulés que sur la voie A du TT
  ([trames SDLC](docs/TT_BRINGUP.md#trames-sdlc-sur-le-port-lan)) ; de la DPLL et de la série hôte réelle restent
  l'asservissement au signal, la détection physique d'abandon et l'auto-clear X21 (`docs/HATARI_DIVERGENCES.md` § 9).
  RR2B en scrutation : le statut d'une condition spéciale, réception non armée en interruption (WR1 D4-D3 à zéro),
  est rendu depuis le 2026-12-28 ; sa priorité face à une interruption réelle concurrente reste [F] dans
  `Scc::getVectorStatus` (`src/io/Scc.cpp` : « [F] Priorité à une interruption réelle en cas de concurrence, à
  vérifier sur TT »), le manuel ne la disant pas ([B] Zilog, *SCC/ESCC User Manual* UM010902-0609, « Receive Interrupts
  Disabled » p. 46 et WR1 D4-D3 p. 145, sha256 2a13683e… : « a special condition can still provide a unique vector
  status in RR2 », sans ordre de priorité). Source : CHANGELOG 2026-11-10, « A43, SCC : All Sent en
  synchrone et SDLC » (« Le vecteur RR2 d'une condition spéciale sous réception désarmée reste ouvert : le manuel
  ne dit pas sa priorité face aux autres sources », [archive](docs/archive/CHANGELOG_0.6.md)).
- **SCC : routage LAN / Serial 2 par PA7 du PSG** · P3 ⭘ — le cœur ne route pas la voie A selon le bit 7 du port A du
  PSG (Hatari : `psg.c:423-426` → `scc.c:402-416`, cartographie du 2026-07-08 ; Hatari appelle
  `SCC_Check_Lan_IsEnabled` à l'écriture du port A) ; le port A n'y pilote que la sélection FDC et les lignes RS-232 du
  MFP. Seul le headless en tient compte, sur TT (`--scc-a-dump`, `src/headless/TtLan.cpp`, `lanSelected`). À vérifier
  d'abord dans le code : aucun usage de PA7 trouvé dans `Scc` ni `Machine` le 2027-01-01, hors commentaires (`Scc.hpp` :
  « A = LAN ou RS-232 selon PA7 du PSG »). Écart classé « ouvert · basse » face à Hatari.
  → `docs/HATARI_DIVERGENCES.md` § 9, `docs/HATARI_MAPPING.md` § 5 (Set_DataRegister)
- **Prises de bouclage du SCC : TT, Mega STE et LAN** · P3 ⏸ source *(priorité proposée)* · [F] — les délais électriques,
  les broches non testées du LAN et le câblage des prises TT et Mega STE demandent encore un schéma ou une mesure.
  Ce que teste le diagnostic Falcon 1.21 : [prises de bouclage du SCC du Falcon](docs/SILICIUM_MESURES.md#prises-de-bouclage-du-scc-du-falcon).
- **RTC, restes** · P3 ⏸ matériel · [F] — registre TEST (« LSI inspection », fiche EK-086-9908) et minuit en 12 heures (00 ici ; le RP5C62, puce voisine, compte 12). Tranche : un relevé sur RP5C15.
- **SCC du Mega STE, attentes à 16 MHz** · P3 ⏸ matériel · [B] déduit — les équations de la PAL UA03 donnent trois attentes de
  8 MHz par accès, comptées depuis le 2026-12-26 ; la phase de CLK8 à 16 MHz ne l'est pas. Tranche : une boucle de
  `move.b $FF8C81` chronométrée.
- **Matrice DD/HD × cache** · P3 ⭘ — balayage systématique si un titre l'exige.
- **Mega STE à 16 MHz : hits du cache vus par le compteur du blitter** · P3 ⏸ matériel — *MegaSTE 16 MHz — hits du cache
  comptés comme accès CPU* : Hatari compte LUI AUSSI les hits du cache dans la fenêtre des 64 accès (m68000.c:1444-1676 :
  mem_access_before/after appelés inconditionnellement, hit ou miss). Cette concordance ne suffit pas à valider le
  matériel : la visibilité des hits pour le compteur du blitter MegaSTE reste à qualifier par documentation ou mesure
  matérielle. Le commentaire de `Blitter.hpp` signale cette approximation, pas une validation.
  → `docs/HATARI_MAPPING.md` § 8

- **SCU : reset à chaud et états inversés** · P3 ⏸ matériel · [B] contre [B] — la spécification du SCU (techpubs) n'a que XPOR et
  dit `$FF8E03`/`$FF8E0F` « Inverse of the actual state » ; le manuel matériel du TT dit les masques effacés au reset et ne parle
  pas d'inversion. Tranche : une lecture au repos, à froid puis après un reset.
- **`$FF8E21` bits 2-7** · P3 ⏸ matériel · [B] schéma Mega STE f. 1 — seuls DATA0 et DATA1 arrivent au PAL ; valeur relue inconnue.

### 3.8 TOS, GEMDOS, cartouche

- **Noms accentués sur C: : casse et Windows** · P3 ⭘ — depuis la 0.7.9, `GemdosHd` crée en UTF-8 un nom Atari
  à octet ≥ $80 et présente un nom hôte UTF-8 sous sa forme Atari (`hostpath::atariToUtf8`/`utf8ToAtari`,
  [CHANGELOG 0.7.9](docs/archive/CHANGELOG_0.7.md), « Noms accentués sur C: »). Restent : un essai réel sous Windows (seule la CI `libretro-windows`
  passe `gemdos_high_byte_names` et `gemdos_accented_host_name`) ; deux noms Atari qui ne diffèrent que par
  la casse d'une lettre accentuée (ä $84, Ä $8E) désignent un seul fichier sur NTFS et APFS (insensibles à
  la casse), alors que le TOS les distingue. Un nom hôte dont un caractère manque au jeu de l'Atari (kanji)
  reste en octets UTF-8 bruts, comme avant.

- **GEMDOS : conventions du montage** · P3 ⏸ décision — 79 écarts au banc
  (`tools/run_gemdos_ab.py`, TOS 1.04, 2.06, EmuTOS), tous de convention : ordre de listage (FAT
  contre hôte trié), lecteur de boot, carte des lecteurs, Dfree, étiquette de volume, octets
  après le NUL d'un nom. Les E/S sur un fichier détruit encore ouvert rendent EINTRN [F].
- **GEMDOS : option de conversion du jeu de caractères des noms** · P3 ⭘ — conversion désactivée par défaut dans les deux
  émulateurs (gemdos.c:350/1183 `Str_Filename_Atari2Host/Host2Atari`, configuration.c:654) ; l'option activable d'Hatari
  reste absente de `GemdosHd`, encore à proposer comme option (défaut actuel conforme à Hatari). Recomposition NFD/NFC
  hôte déjà portée séparément. → `docs/HATARI_MAPPING.md` § 10

---

## 4. 🕹️ Logithèque — ce qui doit tourner comme sur la machine

TOS 1.02fr sauf mention ; chemins sous `disks/st/` ou `disks/stx/`. Avant de déclarer un bug :
**vérifier la RAM, puis la ROM** ; les cas tranchés (Captain Blood, Enchanted Land, Cuddly, Rick
Dangerous II, Stardust, Spectrum 512 STE, Blood Money, Arkanoid, Wings of Death…) sont dans
[`docs/CASE_STUDIES.md`](docs/CASE_STUDIES.md) — ne pas les rouvrir.

### Bugs ouverts

| Titre | Prio | Symptôme | Piste |
|-------|------|----------|-------|
| **Vroom** `[cr Elite]`, intro sous TOS 2.06 | P2 ⏸ matériel | Trame rayée transitoire, 20/1 000 trames, reproduite aussi par Hatari ; la sonde GSTMCU retrouve 230/184 octets. | Mesurer latence VBL et fréquence de la séquence sur STE réel avant tout recalage CPU/GLUE (`tools/probe_vroom_intro_glue.py`). Détail : la trame d'intro 8500 rayée se rétablit dès 8501, sans nouvelle entrée ; chez Hatari, 20 occurrences sur 1 000 trames sans entrée hôte, dont 8054 (capture à VBL 8055) ; la datation sur matériel reste à mesurer. Le Game Over à zéro point affiche deux bombes dans les deux émulateurs : les données de scores de ce média sont invalides (le premier témoin Hatari marquait 60 points, ce qui masquait le défaut). Les quatre diagnostics de `tests/replays/vroom_elite_tos206_diagnostics.json` se sélectionnent par `--manifest` et `--only` : ils reproduisent ces états, sans valider la compatibilité. Mécanisme des bordures et recettes dans `docs/CASE_STUDIES.md`. |
| **Vroom** (Lankhor), image sans suffixe retirée le 2026-11-05 : relocation courte d'`AUTO\VROOM.PRG` et arrêt audio | P3 ⏸ matériel | Trois causes distinctes, isolées dans NeoST et documentées sans correctif : relocation tronquée au démarrage, désélection du lecteur pendant une lecture, relance du Timer A après son arrêt (`docs/CASE_STUDIES.md` § Vroom ; dossier `docs/archive/VROOM_IMAGE_RETIREE_2026-11.md`). Le reproducteur audio (`vroom_tos206_audio_stop`, manifeste archivé) finit toujours en double faute : sortie du titre à 6040, relance du timer audio, bombes puis halt NeoST ; la réussite d'un autre moment d'appui ne ferme pas ce défaut, et les parcours longs réussis ne closent donc pas l'objectif de compatibilité. Sous TOS 2.06, `vroom_tos206_ste_race` conduisait cette image mais reste un diagnostic rouge (écart final de 12,35 %). La variante VBL préarmée qui bloque Elite et l'effacement du pending MFP à l'arrêt du timer (contraire à [B] MC68901, janvier 1984, § 3.3.1-3.3.2) restent exclus. | Mesurer les images exactes sur un STE au TOS identifié, puis une chronologie matérielle pour départager les phases des témoins. Sonde publique sans le jeu : `RELOCPRB.ST`, régénérée par `tools/make_reloc_probe.py` (la trousse locale, avec empreintes des deux images et des ROM et protocole `README.txt`, a été supprimée le 2026-12-09). Elle ne mesure que le chargement de la table de relocation courte et ne tranche pas les collisions audio ou FDC. Relevé à faire d'abord sur un STE 1 Mo sous TOS 1.62, ligne `INTACT` ou `CHANGED +$…` à chaque essai. Aucun résultat matériel ne se déduit de la sonde dans un émulateur. L'image a été retirée à la demande du mainteneur ; ses six scénarios sont archivés dans `tests/replays/archive/vroom_retired.json` et se rejouent seulement avec `--manifest tests/replays/archive/vroom_retired.json` et `--only`, après restauration explicite du média privé correspondant. |
| **Collision de pile au démarrage de TOS 2.06** | P3 ⭘ | Double faute avant toute instruction de jeu, STE 1 Mo, TOS 2.06 UK, SPACE précoce, graine FDC 4 (halt reproduit sur `diskA.st`) : la VBL arrive entre `$E0FB7A` et le changement de pile et écrase le contexte sur la pile temporaire. Les traces NeoST et Hatari concordent sur 1 190 instructions depuis `$E01240`, puis divergent à la VBL ; Hatari `f0736b24` ne halte sur aucune graine de 1 à 256. Indépendante de Vroom. Écart classé « ouvert · basse » face à Hatari. | Expliquer le décalage de chronologie déjà présent à `$E01240` (55 194 832 contre 55 796 504). Recette et contre-épreuves : [étude de cas](docs/CASE_STUDIES.md#tos-206--la-vbl-écrase-le-contexte-sur-la-pile-temporaire-2026-11-04) ; écart : `docs/HATARI_DIVERGENCES.md` § 14 ; voir aussi « Sonde d'entrée VBL : trois PC en désaccord avec le témoin, et collision VBL du TOS 2.06 » (§ 9). |
| **Switchblade** `[cr Replicants][t +2]` | P3 ⏸ relevé | Graine 8 débloquée par la cadence FDC/DMA ; seule la datation émulée change. | Relever la probabilité de collision sur un vrai ST. |
| **Obsession** (démo v1.1, STE) | P3 ⏸ matériel | La trajectoire et le score divergent après le tir face à Hatari. | Même phase de départ au relâchement nominal. La trace `obsession_ste_launch` isole la fenêtre de divergence. Rejouer le tir sur un vrai STE pour départager. |

Récit, traces et recettes de chacun : [`docs/CASE_STUDIES.md`](docs/CASE_STUDIES.md).

Cas non tranchés, repris des études de cas (priorité à fixer par l'auteur) :

- **Magic Pockets STE : retour à gauche à 9000, écart de 29,63 % avec Hatari** · non tranché — STE, TOS 1.62 UK, 1 Mo,
  `Magic Pockets.STX` (SHA-256 `87c8807f1499c164d1e72be32a59a3fa200edfafd2ae0bf1e178a0014108fd77`), Hatari épinglé, graine 1.
  Le parcours `magic_pockets_ste` concorde à 8550, 8650 et 8800 (0 pixel d'écart). À 9000, après le retour à gauche, la
  meilleure capture dans ±60 trames est à 8952 : 29,63 % d'écart ; le diagnostic `magic_pockets_ste_return_diagnostic`
  conserve cet échec et reste exclu de la suite normale (ne pas élargir son seuil). Une pause de deux trames côté Hatari
  seulement, insérée juste avant les commandes de jeu à 8500, ramène les quatre étapes 8550/8650/8800/9000 à 0 %, la
  dernière à 8979 : contrôle de sensibilité des entrées, pas la preuve que cette pause représente la datation matérielle
  correcte. Le désaccord de scénario est plausible ; aucun défaut matériel n'est établi. Ce qui le lèverait (proposition, à valider) :
  dater, dans les deux émulateurs, la trame où le chargement finit et où le jeu lit sa première commande, ou le même
  parcours rejoué sur un STE réel. Recette et contrôle :
  [Magic Pockets STX sur STE](docs/CASE_STUDIES.md#magic-pockets-stx-sur-ste--retour-à-gauche-sensible-à-lalignement-2026-11-10).
- **Monkey Island Automation 483A : double faute de bus sur STE sous TOS 1.62** · cause non isolée — `A_483_A.ST`
  (SHA-256 `b3d238cb0b9f613c3677e1efca765ea4bcee9d5c65820a6db462e63c16106ee4`), STE, TOS 1.62 UK : double faute de bus
  après Espace dans `M_LOADER.TOS`, dans NeoST `43c5f3dd` comme dans Hatari `36a8acf0` (démarrage direct de
  `M_LOADER.TOS` depuis une copie de la disquette, menu `AUTO` désactivé). La dernière écriture faute à `$FEFFFE` sur le
  bus 24 bits ; NeoST indique le PC de début d'instruction `$E09608`, Hatari `$E0960C`. Sur ST, TOS 1.04 UK, 1 Mo,
  l'intro passe et Entrée conduit à l'écran de protection. Les essais comparent les deux profils complets : la cause n'a
  pas été isolée entre le modèle STE et la version du TOS, et le comportement sur le fer reste à vérifier. Ce qui la
  trancherait : un essai qui sépare le modèle STE de la version du TOS, puis le même lancement sur un STE réel.
  [Étude](docs/CASE_STUDIES.md#monkey-island-automation-483a--double-faute-de-bus-sur-ste-comme-hatari).

### Campagnes à mener

- **NetBSD sur TT : lecture de disquette ralentie** · P3 ⭘ · 2026-12-30 — voir « Systèmes réels sur TT et Falcon : restes »
  (§ 10).
- **VDI sous FreeMiNT : qualifier fVDI et NVDI** · P2 ⭘ — Sur TT puis Falcon, relever le rendu des
  polices, le redessin des fenêtres et les modes utilisables sous XaAES, avec le VDI d'EmuTOS
  comme point de départ. Essayer fVDI, puis NVDI fourni localement par l'utilisateur.
  → [Logiciels étalons](docs/TEST_SOFTWARE.md#tt-et-falcon--systèmes-et-pilotes-réels)

- **VirtualCD et BetaDOS sur STE** · P2 ⭘ — Sous EmuTOS, monter un ISO puis un CUE mixte depuis l’accessoire GEM et vérifier la lecture d’un fichier depuis le bureau.
  Essayer aussi une piste audio et un WAV. BlankVector rapporte un essai réussi sur STE réel sans préciser les médias ni les fonctions exercées.
  [Distribution et configuration](https://www.yaronet.com/topics/199891-teasing-virtualcd#post-6) · [Retour sur STE réel](https://www.yaronet.com/topics/199891-teasing-virtualcd#post-12).

- **Logithèque jouée** · P2 ◐ — `tools/run_game_replay.py` garde 29 parcours de compatibilité contre Hatari (médias
  originaux, changements de disquette, souris et glisser-déposer) ; le diagnostic Magic Pockets est exclu par défaut. À
  étendre : parties plus longues (Lemmings au-delà du niveau 2, si un rejeu raisonnable suffit), disques STE. Un script
  joystick tient chaque commande plus que la période d'interrogation du jeu. Chaque parcours ajouté entre aussi dans la
  porte d'échange (§ 2). Son : première passe faite le 2026-11-11 (`tools/compare_sound.py` ; [archive du CHANGELOG 0.6](docs/archive/CHANGELOG_0.6.md), « Le son des titres comparé à Hatari »).
  → `docs/CASE_STUDIES.md`, `docs/SERVER.md`
- **Passe de la collection** · P3 ⭘ — 96 images (`cpu_swap_gate.py --suite collection` : ST, STE et Mega STE) ; A/B du 2026-11-10 identique à
  l'octet sur 185 cas sur 188 ; passe d'angle du 2026-11-04 (5 graines), seul Vroom change de
  sort. À refaire après tout changement de timing. Super Off Road attend son disque de données
  et Chessmaster plante sous TOS 1.62, chez les deux émulateurs.
- **Shadow Warriors (2Hot2Handle)** · P3 ⏸ média — version Ocean jouée sans écart (`shadow_warrior_st`) ; le disque
  2Hot2Handle manque. S'il revient, essayer la touche 1.
- **Démos du 15 novembre : rendu et couverture à compléter** · P2 ⭘ — restes de la
  [campagne](docs/TEST_SOFTWARE.md#démos-stste-en-étalon--portée-de-chaque-verdict). Ika I Compofylla : confirmer la phase absolue des
  LOAD sur un ST réel et les effets où un autre maître pilote le bus. LoSTE : divergences Hatari non tranchées (Hatari
  montre un autre contenu), ne pas aligner sans preuve matérielle. Punish Your Machine : atteindre Best Part Of The
  Creation. Overscan : ajouter les écrans Spectrum 512. Les snapshots conservent le comportement observé, pas un verdict de
  fidélité.
- **Traces de référence `trace_diff` : deux premières divergences à enquêter** · P3 ⭘ — premières références
  (2026-11-12, Hatari `f0736b24`) de `tools/make_ref_traces.py`
  ([recette](docs/HATARI_AUTOMATION.md#traces-de-référence-pour-trace_diff-2026-11-12)) :

  | Entrée | Fenêtres | Ancre | Première divergence |
  |--------|----------|-------|---------------------|
  | `lemmings_menu_entry` (parcours `lemmings`) | NeoST 2614-2617, Hatari 3158-3163 | `$4370` | instruction 10 : NeoST entre dans le gestionnaire ACIA `$21A4` (paquet IKBD), Hatari continue `$24C4` : datation d'une IRQ clavier asynchrone. |
  | `arkanoid2_round1` (Arkanoid II, `--auto`, TOS 1.04 UK) | NeoST 5400-5402, Hatari 5399-5403 | `$6776A`, entrée de la VBL | la VBL elle-même concorde (100 instructions) ; au `rte`, NeoST revient dans l'attente `$67630` (compteur `$61398` < 2), Hatari dans celle de `$65080` : la boucle principale n'est pas à la même phase de la trame. |

  Ce sont des points de départ d'enquête, pas des défauts établis ; la règle de `CLAUDE.md`
  s'applique (comparer les sources avant de désassembler). L'Arkanoid de 1987, cas tranché de
  `docs/CASE_STUDIES.md`, n'a plus de disque : sa recette (entrée de `tests/traces/ref_traces.json`)
  s'ajoutera quand l'image reviendra.

---

## 5. 🪜 Harnais et preuve — monter chaque verdict sur l'échelle

Pour choisir un juge, consulter [l’échelle des références](docs/REFERENCE_LADDER.md)
et [les cinq catalogues locaux et leur provenance](docs/HARDWARE_SOURCES.md#retrouver-une-preuve).
Un programme ou un relevé publié librement sans licence se versionne tel quel, avec auteur, source et empreinte :
[règle du projet](docs/HARDWARE_SOURCES.md#inventaire-initial).

Ordre de ce § : ce qu'on peut brancher tout de suite (5.1), les verdicts à faire monter (5.2), ce
qu'il faut obtenir (5.3), l'outillage (5.4), la tenue des grades (5.5). Les questions sur le
silicium que ces sources tranchent vivent sous leur puce, au § 3.

### 5.1 Juges du fer à brancher — sources A ou B en main, sans permission

- **Documents ASIC complémentaires** · P2 ◐ · [D → B] — l'archive `ASICs-new.zip` est extraite en entier. Restent à analyser les dessins DWG, les notes de `4081GATE.DOC` et les feuilles 2 à 15 du TA-4021 de 1986 (la 1, machine d'état, est lue). Largeur de SINT en répétition : 437,5 ns d'après la feuille 20 du ST-4081, 480 ns dans le mémo d'avril 1988 ; sans effet sur NeoST, le MFP voit les deux.
- **Steem SSE, second témoin** · P2 ◐ · [— → D] — code de la 4.2.1 lu le 2026-12-12, onze corrections faites (sept
  d'origine et quatre lignes réglées depuis : phase du Shifter d'une trame à l'autre, lecture de `$FF8265`, ACIA : RDR lu
  seul, `WRITE TRACK` : `$F7` dans le CRC), huit points à instruire, plus le reliquat « Shifter arrêté » (item « Shifter
  arrêté (res 3 / `$FF8261`) », § 3.1) : [`docs/STEEM_DIVERGENCES.md`](docs/STEEM_DIVERGENCES.md). Deux mires : barres de couleur
  et timing (Timer B, HBL ; `tools/steem_timing.py`, NeoST = Hatari @ 36a8acf0 le 2026-12-15). Le workflow
  `.github/workflows/steem.yml` juge les barres (écart RGB 0 en ST et STE). La mire de timing en est retirée :
  sous Steem, aucune bascule et pas de RAM exposée (§ Mire de timing du document). Ensuite : une mire par point à instruire qui se lit dans l'image (VBL en monochrome, base vidéo
  écrite en ligne 0 ; la lecture de `$FF8265` n'en est plus : elle change NOSCROLL dans NeoST depuis le 2026-12-30,
  [B] ST-4081 f. 3 et 10, `src/core/Shifter.cpp`).
- **Faire disparaître les rustines** · P2 ⭘ — [`docs/RUSTINES.md`](docs/RUSTINES.md) recense celles d'Hatari et de Steem par
  titre. Une seule famille héritée reste dans `src/io/Ikbd.cpp` : les programmes 6301 reconnus par empreinte (cinq), et
  seulement sans `--ikbd-rom`. Elle disparaît quand NeoST exécute la ROM du clavier. Le paquet joystick immédiat après
  `$14` a été remplacé le 2026-12-28 (`case 0x14` : « [C] ROM $FA47-$FA55 : états acceptés et rapportés remis au repos »,
  paquet après l'anti-rebond, 5 ms pour une direction, 10 ms pour le feu).
  Lignes de `docs/RUSTINES.md` au statut « ouverte » (sources de grade D : Hatari @ `36a8acf0`, Steem SSE 4.2.1 @ SVN r1514) :
  - **Gen4 Demo** (Ziggy / OVR) — Hatari `video.c:3090-3105` cherche « iggy » en `$C000` et annule un retrait « gauche + 2 » ; phénomène : bordure haute ouverte 4 cycles trop tard après un double `STOP`. Non reprise ; média absent.
  - **Light.prg**, **E605** intro — Steem `mmu.cpp:369-378` lit d'avance les derniers échantillons du son DMA ; phénomène : fin de trame du son DMA et position dans la ligne. Modélisée à part dans NeoST ; à comparer.
  - **Infestation** — Steem `fdc.cpp:2373` ignore la commande `$FF` du contrôleur de disquette ; phénomène : décodage de `$FF`, ou cause en amont. Non reprise ; à observer sur une copie du disque.
  - **NOBORDER** (mono) — Steem `glue.cpp:1668-1674`, seuil de 120 cycles « ad hoc » ; phénomène : bordure basse en haute résolution. À comparer.
  - **Attentes du YM2149** — Hatari `psg.c:100-148`, `469-506` : règle « 4 cycles, puis 4 tous les 4 accès de MOVEM » tirée de mesures, « certainly not the way it's working ». NeoST suit la même règle depuis le 2026-12-12 ; mécanisme réel du DTACK à modéliser.
  - **Préparation d'une commande FDC de type IV** — Hatari `fdc.c:432` : 100 µs, « this was not measured ». Reprise ; à mesurer.
  - **Retrait gauche en moyenne résolution à 60 Hz (STE)** — Hatari `video.c:3946-3955` : décalage de 3 pixels posé à la main. À comparer au banc RTL.
- **Oracles de grade D/E, priorité basse** · P3 ⭘ · [— → D/E] — `div68kCycleAccurate.c` d'ijor (GPL-2.0+,
  cycles exacts de DIVU 76-136 et DIVS 120-156, méthode non dite : [E]) comme oracle dans
  `neost-selftest` ; cible Atari de cputest de WinUAE (`cputest/atari.S`, `makefile.st`, GPL-2.0,
  attendus du cœur UAE : [D]) pour les trames d'exception dans le vrai plan mémoire. Effort estimé en headless :
  cputest, cible Atari ([D], GPL-2.0, ST à Falcon) — moyen : générer les données, lire l'écran ;
  `div68kCycleAccurate.c` ([E], GPL-2.0+, 68000) — faible : oracle dans le selftest. Aucune permission à demander pour
  l'un ni pour l'autre.

### 5.2 Verdicts à monter d'échelon — étalons `snapshot`, `hatari`, `rtl`

- **`screen/flixfull.prg`** · P3 ⭘ · [F] — constat d'avant la correction du retrait gauche du 2026-11-18 : NeoST 4 px à
  gauche d'Hatari sur toute la ligne, ST comme STE, écritures et décisions du GLUE identiques (LEFT_OFF + RIGHT_OFF, DE 5 à
  463, 230 octets), l'écart étant dans la recopie de la ligne (le Shifter du modèle RTL n'est pas fiable à ce grain). Un
  témoin réel existe depuis, le relevé OSSC de DHS sur STfm et STE : ligne de 230 octets « shifted four pixels left compared
  to ST-LOW », que le rendu suit ([captures OSSC](docs/HARDWARE_SOURCES.md#les-captures-ossc-des-bordures-doverscan),
  `tools/run_ossc_overscan.py`). Reste à rejouer `flixfull.prg` contre Hatari et à lire l'écart restant à l'aune de ce
  relevé, puis à clore l'item ou à brancher `screen` (« Suite de tests d'Hatari : restes »).
- **shforstv — géométrie matérielle à confirmer** · P2 ⭘ · [F → A] — défilement STF, flash après Espace, désynchronisation
  STE et décalage de 4 px face à Hatari sont corrigés ([études de cas](docs/CASE_STUDIES.md), « Plein écran : toute l'image
  4 px à gauche » et sections shforstv). Reste [F] : le repère suppose le même retard pipeline après DE sur les lignes
  normales et left-off ; une capture réelle d'un écran mêlant les deux sous un même motif vertical le trancherait.
- **Étendre les étalons `rtl`** · P2 ⏸ source · → `rtl` — `rtl_low_pal`, `rtl_low_ntsc` et `rtl_med_pal` posés, ce dernier à 0 pixel. Reste ce qui bouge en cours de ligne (palette, fréquence), là où NeoST et le
  modèle peuvent vraiment diverger. Confronter aussi `ST4081S.PDF`. En attente : le modèle date les écritures trop tôt face à de vraies images ([Quand le RTL se trompe](docs/REFERENCE_LADDER.md#règle--date-décriture-du-rtl-contre-logiciel-réel)) ; un étalon en cours de ligne contre lui ne trancherait rien sans relevé.
- **`union_demo` à monter en `hatari`** · P3 ⭘ · `snapshot` → `hatari` — référence `snapshot`. `compare_titles` en 1 Mo sans
  `--fastfdc` concorde, 0,04 % au plus à 3000, 3900 et 6000. L'oracle de l'étalon ne trouve aucune trame exacte : ni en
  512 Ko dans ±90, ni en 1 Mo (2026-11-11) dans ±90, avec ou sans `--fastfdc` (la plus proche diffère de 5 213 px avec et de
  9 077 px sans, toutes au bord de la fenêtre), ni dans ±300 avec `--fastfdc` : l'écart n'est pas un décalage de
  numérotation. Résidu connu : 46 pixels sur le scroller du bas, où quelques pixels de certaines lignes prennent la couleur
  d'un cran voisin (43 à la trame 3900). Prochain essai : chercher la cause de ces pixels, jamais cherchée.
- **Monter les snapshots** · P3 ⭘ · `snapshot` → `rtl`/`hatari` — `blankline_stop_ste` et `blankline_node_late_ste` sont montés en `rtl`
  (2026-11-12). `freq_switch` et `blankline_*_st` n'ont pas de modèle ST ; `closure` et `overscan_top`
  s'expliquent déjà face à Hatari (A41, définitif pour les 27 px de la ligne 0 ; arithmétique dans
  [`docs/HATARI_DIVERGENCES.md`](docs/HATARI_DIVERGENCES.md), « Écarts voulus »).
- **A10 — étalons adossés à une ROM Atari** · P3 ◐ — **59 étalons pixel sur 86** tournent
  sans TOS Atari. Les trois `spectrum512_diapo*` restent des SKIP recensés (migration EmuTOS
  réfutée, ne pas retenter) ; leur motif est rendu par `spec512_view`. `union_demo` → ci-dessus.
- **Suite de tests d'Hatari : restes** · P2 ⏸ source — `run_hatari_suite.py` rejoue cycles, blitter, bus errors, `cpu`,
  `gemdos` et `serial` ([banc](docs/HATARI_AUTOMATION.md#suite-de-tests-dhatari-rejouée-sous-neost)). Reste `screen`
  (référence PNG au format Hatari), qui attend l'item « `screen/flixfull.prg` » (§ 5.2) ; `xbios`/`mem_end` hors périmètre.
- **Écarts MAME [F] à trancher** · P3 ⭘ — MA-1 (remappage RAS/CAS du ST : 4 cas sur 6 diffèrent de MAME, NeoST
  suit Hatari) et MA-20 (FIFO DMA en écriture : voir « Compteur DMA en écriture », § 3.5) ; le blitter, la vidéo et le Mega STE de
  MAME ne sont pas dans le clone. Ce sont les deux écarts [F] les plus utiles à trancher : MA-1 sert aux tests de RAM,
  et MAME comme MiSTery modélisent MA-20 autrement qu'Hatari et NeoST. → [`docs/MAME_DIVERGENCES.md`](docs/MAME_DIVERGENCES.md)
- **Dérive NeoST↔Hatari de Super Sprint à re-mesurer contre l'épingle** · P3 ⏸ média — les décalages mesurés le
  2026-09-04 (graine 1 : −7 trames à la trame 600, −11 à 1000, −110 à 1500, −200 à 2000) l'ont été contre un clone
  **non épinglé et plus vieux** (`981f291`, 2026-07-01, en retard de 26 commits sur l'épingle d'alors `f0736b24`), sur un
  `fdc.c` différent (+176 lignes), là où la dérive saute. À re-mesurer contre l'épingle quand les ROM propriétaires
  seront de retour sur cette machine. Tableau et réserve sur le point −200 :
  [Oracle différentiel](docs/SERVER.md#9-oracle-différentiel--toolsdrive_oraclepy).
- **Oracle différentiel : réancrer après un chargement** · P3 ⭘ — `tools/drive_oracle.py` ne sait aligner que sur une
  trame sans entrée, et le décalage NeoST↔Hatari saute à chaque chargement disque : une comparaison n'est fiable que si
  l'ancre et la cible ne sont pas séparées par un chargement. Pour aller au-delà, il faudrait **réancrer après le
  chargement** (feu au titre, puis réalignement sur l'écran d'attente, puis conduite). Au passage, re-mesurer avec la
  version actuelle de l'outil le point −200 de la trame 2000 de Super Sprint, qui vaut exactement la demi-fenêtre (±200)
  et date d'avant la détection des ancres statiques. Limite et mesures :
  [Oracle différentiel](docs/SERVER.md#9-oracle-différentiel--toolsdrive_oraclepy),
  [détail des deux points sans trame identique](docs/archive/ORACLE_SUPER_SPRINT_2026-09.md).
- **Étalon spec512 en overscan** · P3 ⏸ média — aucune démo libre à bordures ouvertes et palette Spectrum 512
  trouvée (2026-11-12) ; à défaut, un étalon généré à bordures ouvertes, sur le modèle de `make_spec512_test.py`.

### 5.3 Sources à obtenir — matériel, pièces jointes, documents, auteurs

- **Bordures OSSC : mesures à obtenir** · P2 ⏸ matériel · [F → A] — Avec `OSSC224.ST`, mesurer dans la même prise la gauche de la ligne à 224 octets et celle du fond juste au-dessus de ST-LOW. Avec `OSSCVERT.ST`, capturer le champ entier jusqu’au retour au noir. Les lignes 308 et 309 y sont noires chez NeoST depuis le 2026-12-26 ([B] ST-4081 f. 30), de la couleur du fond selon la supposition de DHS : c’est le point à lire en premier. Pour attribuer les délais internes ou étendre le modèle à d’autres stabilisateurs, dater RGB, DE et XBLANK sur la même ligne et noter la révision de carte. [Protocole et disquettes](docs/HARDWARE_SOURCES.md#refaire-les-deux-acquisitions-sur-ste)

- **Kit de mesure pour les possesseurs de TT, Falcon et Mega STE** · P2 ⭘ *(proposé)* · [F → A] — réunir les cartouches de mesure du TT ([guide](docs/TT_BRINGUP.md#relever-les-alias-sur-une-carte-2--2-mio)) et le [protocole de l'IACK](docs/MFP_IACK_MEASUREMENT.md) en une image disque à lancer sur la machine, qui écrit un rapport (machine, révision, relevés) à renvoyer. Chaque relevé reçu monte des items du § 1 et du § 3 au grade A. Communication publique : constats et mode d'emploi, sans promesse.
- **Sources Atari-Forum encore manquantes** · P2 ⏸ source — retrouver [HWTST002 avant le
  correctif 02A](docs/ATARI_FORUM_MESURES.md#mega-ste-et-hwtst), la [netlist du VIDEL](docs/ATARI_FORUM_MESURES.md#videl-et-jeux-de-registres)
  et les [sorties brutes de f030probe](docs/ATARI_FORUM_MESURES.md#retours-de-f030probe) d’Anima.
  Pour la [gigue du Timer B](docs/ATARI_FORUM_MESURES.md#timer-b-et-diagnostic-atari), déterminer
  si ijor a conservé des traces brutes. Son message de 2016 évoque un futur fil explicatif.
- **HWTST sur douze VBL** · P2 ⭘ · [F → A] — contrôler le placement de la boucle, la phase
  d’entrée IRQ4 et le cache sur le même Mega STE PAL. L’indice diffère de −12 à 8 MHz
  et de +28 à 16 MHz si le cache du relevé était actif. [Conditions](docs/ATARI_FORUM_MESURES.md#mega-ste-et-hwtst)
- **Hardscroll 4 px de Paulo Simoes** · P3 ⭘ · `rtl` → `hardware` — comparer les cas stables
  de `02-Hardscroll/p236184/beeshft3.zip` aux relevés des deux STF par wakestate, en distinguant
  plans décalés et bandes. Hardscroll de ljbk, STF WS1-4, [A] texte, lot de ljbk disponible localement : effort headless
  moyen, qualifier les cas stables par wakestate ; aucune permission annoncée.
  [Protocole](docs/HARDWARE_SOURCES.md#le-hardscroll-de-4-px-de-paulo-simoes-relevé-sur-deux-stf)
- **Documents primaires manquants** · P2 ⏸ source · [F → B] — HD6301 rapatrié le 2026-11-10 (Hitachi, *HD6301/HD6303 Series Handbook*, 1989) ; restent les schémas GLUE/MMU ST et Mega STE,
  schéma du Shifter ST (⚠ le schéma 4118 est celui de la Panther). chzsoft.de consulté le 2026-11-10 : seul le GSTMCU du STE y est.
  Liste complète des pièces **non trouvées** (reprise de [`docs/REFERENCE_LADDER.md`](docs/REFERENCE_LADDER.md), § Les
  documents primaires, qui garde la mise en garde sur `4118_GAME_SHIFTER`) : logique interne du GLUE et de la MMU du ST,
  équations des PAL du TT (celles de `4080_UXE_MCU/` sont d'un prototype Unix de 1988) et de quatre PAL du Mega STE (UA02,
  U3, U6, U903), schéma du Shifter ST, fiche du contrôleur DMA C025913, lecture de puce du YM2149, du 6850 et du 68901,
  fiche Logic L5380 de 1988 (l'édition de septembre 1988 citée par Atari ; les éditions de 1987 et de 1997 sont en main).
- **Auteurs à solliciter** · P2 ⏸ utilisateur · → [A] — constats et demandes, sans engagement public : Paulo Simoes
  (HWTST002 et source de la v004 → « Sources Atari-Forum encore manquantes ») ; Cyprian (configuration précise de son TT
  → « Kit de mesure pour les possesseurs de TT, Falcon et Mega STE ») ; Christian Zietz (configuration de ses machines,
  `blitemu` relevé ou non sur un STE) ; auteur de la page OSSC (révision des cartes et éventuelles acquisitions brutes
  → « Bordures OSSC : mesures à obtenir ») ; Rodolphe Czuba (accord écrit exigé pour l'archive CENTEK) ; ijor (mesures de
  gigue du Timer B) et Miro Kropáček (netlist du VIDEL, https://mikrosk.github.io/decap) → « Sources Atari-Forum encore
  manquantes » ; qq1975b et Xerus (configuration exacte de leurs Falcon). Chaque relevé `hardware` nomme la machine exacte :
  les relevés connus viennent souvent de [machines modifiées](docs/HARDWARE_SOURCES.md#machines-modifiées--réserve-à-garder-sur-un-verdict-hardware).
  Rodolphe Czuba et Miro Kropáček (MiKRO), aussi : sources ABEL originales d’**ABE-60** et de **SDR-60** de la CT60/CT63.
  Au 27 décembre 2026, aucun des deux projets de conception n’est public ; seuls les fichiers JEDEC et les 15 fichiers
  ABEL du pont CTPCI le sont. MiKRO dit avoir reçu de Czuba le source SDR au format ABL (version non précisée, décrit
  comme hors du domaine public) ; la question de foft sur ABE est restée sans réponse.
  [État de la recherche et liens](docs/CT60_SOURCES.md#où-en-sont-les-sources-abe-60-et-sdr-60)
- **Recherches restées sans réponse** · P3 ⏸ source — sources et licences de HWTST ; identité de `FRACTAL.PRG` v2 (CENTEK) ; relevés d’analyseur logique associés à la page
  `ST_STE_Scanlines` de Troed ; documentation des tests
  matériels de Steem SSE et notes de `SSEShifter.cpp` (piste la plus prometteuse) ; données brutes
  des [captures Exxos et de Zietz](docs/SILICIUM_MESURES.md), fil EAB où Toni Wilen décrit la vérification de cputest sur le fer ; résultat du
  test de Cyprian sur la lecture du compteur DMA du STE (t=24853) ; relevés de `blitemu`. Aucune
  mesure trouvée pour le VIDEL et la vidéo TT sur moniteur réel, le SCSI, l’IACK des MFP et du SCC,
  [le port hôte du Falcon avec adresse, R/W, HIGHZ et DSACK0 simultanés](docs/SILICIUM_MESURES.md#port-hôte-du-falcon), les vecteurs de test du DSP56001, la palette vidéo à l’oscilloscope, la contention
  DMA/vidéo du ST, LMC1992, RP5C15, disquette libre relue sur un vrai WD1772. Pour le port hôte du Falcon, les captures ne
  montrent ni HIGHZ, ni les adresses, ni R/W, ni DSACK0. [F] Il faut les relever ensemble pour attribuer un coût à chaque
  sens de transfert dans `NeostMoira::dspHostCycles` et isoler le délai de la DFB1. Sa révision et son firmware ne sont
  pas établis pour cette capture.
- **Accès simultanés SCSI, BLiTTER, son DMA et IDE sur Falcon** · P3 ⏸ matériel *(priorité proposée)* · [F] — source : les
  textes et sources du test `CHNLTST` du Sparrow. Pour NeoST, commencer par enregistrer l’ordre du démarrage SCSI, de BUSY,
  des relances et de l’IRQ. Le code confirme que le test lance le BLiTTER avant de consulter l’interruption. Le moment où
  celle-ci arrive et l’arbitrage effectif demandent une mesure. Le Sparrow était un prototype. Il faut relever cette
  séquence sur un Falcon de série avant de traiter ses délais comme un étalon. Source et mise en garde (le test SCSI
  d’origine détruit les 254 derniers secteurs du disque) :
  [accès simultanés sur Sparrow](docs/SILICIUM_MESURES.md#accès-simultanés-sur-sparrow).

### 5.4 Instruments du harnais

- **FreeMiNT : régression disque et réseau en parallèle** · P2 ⭘ — Étendre `run_os_judges.py`
  sur le Falcon 040 avec NetUSBee. Faire coïncider une copie sur disque et un transfert TCP
  vers l'hôte, puis vérifier les empreintes des deux fichiers et la fin des deux tâches.
  → [Banc FreeMiNT et NetUSBee](docs/NETUSBEE.md#freemint-sur-falcon-040)

- **Banc temporel Hatari** · P2 ⏸ IACK — 20 sondes, dont écriture DMA disquette, lecture STX et
  DIVU/DIVS ; le résidu blitter/IRQ Mega STE : voir « Latence IACK MFP » (§ 9). → `docs/HATARI_MEGASTE_AUDIT.md`
- **Registre des documents cités mais non lus** · P3 ⭘ *(proposé)* — repris de `ledger.json` de
  the-st (122 identifiants stables) : un identifiant par document épinglé dans
  `setup_silicon_refs.sh`, et la liste des documents cités dans le code ou les docs mais jamais
  épinglés ni lus. Contrôle possible au palier fast, comme les ancres.
- **Sources manquantes** · P2 ◐ — reprendre le [recensement courant](docs/REFERENCE_LADDER.md#recensement-des-grades).
  L’[audit de la 0.7.7](docs/AUDIT_E_078.md) conserve les essais proposés à l’époque (dossier clos, retitré « Audit des
  annotations E au 2026-12-15 (0.7.7 → 0.7.8) » ; son déplacement vers `docs/archive/AUDIT_E_078.md` reste à faire :
  `git mv` et correction simultanée des liens entrants de `TODO.md`, `docs/REFERENCE_LADDER.md` et `docs/archive/CHANGELOG_0.7.md`).
  Pour le DAC Pro Sound Designer de [`setPortBDac`](src/core/YM2149.hpp) — noté [E] par l'audit, le commentaire actuel du
  code porte [F] (« Échelle non signée, 0 à 255 : déduite de sorties TTL, sans schéma du boîtier (tranché par lui) ») —
  chercher un schéma du réseau de résistances et mesurer la sortie au repos puis pour les codes 0, 128 et 255, en
  distinguant polarité et réseau de résistances.
  Pour le coût des rafales du VIDEL [F], partir des [captures du bus](docs/BUS_FALCON_MESURES.md#position-des-coupures).
  Essais de l’audit du 2026-12-15 encore ouverts, chacun pour un [F] présent dans le code (relu le 2027-01-01,
  `grade_census.py` : E = 0 ; les autres lignes de l’audit — CartridgeKey, MidiAcia, CdImage, polarité mono du VIDEL,
  cadence de sonnerie Hayes — sont désormais sourcées dans le code) :
  - Crossbar, état au reset — [F] de `Crossbar::reset` ([`Crossbar.cpp`](src/core/Crossbar.cpp)) : lire $8921 à la mise
    sous tension d’un Falcon, avant que le TOS ne programme le son. [F] du reset par le bit 3 de $8937 : relire
    $8920, $8921 et $8930-$893B sur un Falcon, bit 3 posé.
  - TOS 4.01 — [F] de `atariRank` ([`MachinePresets.cpp`](src/core/MachinePresets.cpp)) : place déduite de son numéro,
    ROM non lue ; lire l’en-tête d’une ROM 4.01.
  - Clavier virtuel — [F] de l’en-tête d’[`Osk.cpp`](src/libretro/Osk.cpp) : largeurs arrondies au quart de touche ;
    tranché par une photo cotée du clavier du 520/1040 ST.
  - Rapport d’aspect — [F] d’[`Aspect.cpp`](src/libretro/Aspect.cpp) : capturer un ST branché en Péritel sur un
    téléviseur 4:3 et mesurer le rapport largeur/hauteur de la zone active 320 × 200 (attendu ≈ 1,47 à 50 Hz et
    ≈ 1,23 à 60 Hz).
  - Imprimante ESC/P — [F] de `EscpPrinter::printChar` ([`EscpPrinter.cpp`](src/io/EscpPrinter.cpp)) : forme exacte de
    l’exposant et de l’indice (ESC S) non relevée, le manuel FX-80 p. PDF 88 (71) dit « about half » ; imprimer une
    planche de contrôle.
  - Modem Hayes — deux [F] de [`HayesModem.cpp`](src/net/HayesModem.cpp) : code de résultat d’un débit sans numéro
    dans le manuel (rendu : 1) ; H pendant un appel qui sonne, rejeté comme par D. À vérifier sur des traces série
    d’un modem du modèle de référence (Hayes 44-012).
- **Octets et RAM absente sur ST** · P3 ⏸ matériel · [B] contre [B] — les manuels de service (STe § 2.5, 520/1040 p. PDF 12) donnent une bus error au-delà de la RAM et pour un octet dans un registre mot ; la Spec 1986 p. PDF 7 décrit un test de banque sans faute. NeoST ne faute pas. Tranche : une sonde sur un ST de 512 Kio.
- **Délai de BERR sur ST et Mega ST : sonder BERR et CLK** · P3 ⏸ matériel — `kBerrTimeoutWait` vaut 64 horloges d’attente
  ([A] tables de Dio sur STE ; [B] Atari, « MegaST Bus », 9 mai 1991, section BERR). La seule capture d’un Mega ST4 vient
  d’une machine en panne et ne donne ni CLK, ni R/W, ni BERR ([A] asapreta, Exxos p121075). Il reste à sonder BERR et CLK
  sur une carte saine avec un accès connu. Ne pas généraliser au Mega STE ni au Falcon.
  [Capture](docs/SILICIUM_MESURES.md#accès-sans-acquittement-sur-mega-st4) (section en cours de transfert depuis
  `docs/BUS_FALCON_MESURES.md`).
- **Bancs poll sans référence Hatari fraîche** · P3 ⭘ — `tools/make_poll_test.py` (et sa variante `lsr#3`) et
  `tools/make_poll_entry_test.py` n'ont plus de référence : leur ancien « 180/180 byte-identique » du 2026-07-02 était
  co-calibré avec l'entrée d'IRQ d'avant (broche levée au dispatch de bloc) ; depuis la broche exacte et l'HBL à 508,
  ils ne concordent plus avec aucune phase (les valeurs bougent par ligne, pas d'un offset constant), et les fenêtres
  des anciens AVI Hatari ne sont plus reconstructibles. À refermer contre un oracle Hatari frais. Pièges de la
  comparaison : la phase E-clock précesse de −4 cycles par trame (160256 ≡ 16 mod 20, période de 5 trames), donc
  comparer une capture NeoST à 5 trames consécutives de l'AVI Hatari, jamais une seule ; les trames de l'AVI sont
  dupliquées environ 2×.
  → [Bancs poll et pièges de banc](docs/MOIRA_WINUAE_CONVERGENCE.md#bancs-poll-et-pièges-de-banc)
- **Outils Python lus sans `encoding="utf-8"`** · P3 ⭘ — 200 des 237 `tools/*.py` n'ont aucun `encoding=` (rg du
  2027-01-01) ; sous Windows, le cp1252 échoue sur `etalons.json`, d'où `PYTHONUTF8=1` devant `run_all.py` (la CI le
  pose : `.github/workflows/release.yml`, `libretro-linux.yml`). Source : CHANGELOG 2026-08-31, « Le MIDI Windows
  rejoint macOS et Linux — backend winmm », § « Quatre bugs d'outillage que Windows a mis au jour » (« Reste connu,
  non corrigé », [archive](docs/archive/CHANGELOG_0.6.md)).
- **Disques durs sans mode lecture seule** · P3 ⏸ décision — `--disk-ro` protège les disquettes et `--gemdos-ro` le
  lecteur GEMDOS (`src/headless/main_headless.cpp`), mais les images `--acsi`, `--sd1/2`, `--ide` et `--scsi`
  s'écrivent toujours sur l'hôte : un banc doit monter une copie (CLAUDE.md, règle 6). Jugé hors périmètre le
  2026-08-28 : « Les protéger demanderait un overlay copie-sur-écriture, pas un interrupteur. » À inscrire ou à écarter.
  Source : CHANGELOG 2026-08-28, « A14 — `--disk-ro` : une campagne de test ne modifie plus les images du dépôt »
  ([archive](docs/archive/CHANGELOG_0.6.md)).
- **Citations à vérifier** · P2 ◐ — relire les [D] et [F] que signale le
  [recensement des grades](docs/REFERENCE_LADDER.md#recensement-des-grades) (`--details`). La recherche textuelle peut
  manquer une référence qui précède le marqueur ou une mesure formulée autrement.

### 5.5 Tenue des grades — dette de preuve et méthode

- **A43 — dette de preuve** · P2 ⏸ — restent les GLUE/MMU sans schéma, et le SCC en synchrone, SDLC et DMA. Les `⚠ [B]`
  restants attendent un relevé sur le fer, ou sont gardés parce qu'un jeu contredit la fiche
  ([recensement](docs/REFERENCE_LADDER.md#recensement-des-grades)).
- **Méthode** · P3 ⭘ *(proposé)* — un registre des questions ouvertes indexant les « Tranché
  par » aujourd'hui dispersés ; une section « ce que ce vert ne prouve pas » par palier ; des
  gardes lues dans l'OS invité (`_frclock` +N±1 par trame, `_gl_apid` non nul) ; deux règles :
  chercher si quelqu'un a déjà mesuré avant de poser un F, et « une source citée n'est pas une
  source lue ». Un accord entre MiSTery et `ST4081S.PDF` n'est pas deux témoins.

---

## 6. 🔌 Extensions — matériel réel, OFF par défaut

→ [`docs/EXTENSIONS.md`](docs/EXTENSIONS.md). Tout a existé sur ST ; rien n'agit sur les étalons.

### Réseau, stockage, ports

- **Pilote FAT32 : étendre le banc** · P3 ◐ — `tools/run_fat32.py` passe sur ACSI (ST, TT),
  SCSI (TT, Falcon) et IDE (Falcon), table MBR, volume de 40 Mo (cf.
  `docs/TEST_SOFTWARE.md` § Pilote FAT32). Restent : la table Atari avec une partition
  `F32`, et une partition au-delà du secteur 2^21, pour les commandes ACSI étendues
  `READ(10)` et `WRITE(10)` ; ce dernier cas demande une image creuse si `Acsi` ne charge
  pas l'image entière en mémoire.

- **Nova : KEY devant 3CD** · P3 ⭘ · [B] Tseng ET4000 p. 144, exigé après chaque reset. Coder, puis juger par `run_nova.py` et
  `run_nova_xaaes.py` avec les pilotes Joebar (absents de cette machine le 2026-12-26).
- **Imprimante FX-80 : ce qui reste** · P3 ◐ — `io/EscpPrinter` rend le texte et les images
  ESC/P 9 aiguilles (cf. `docs/IMPLEMENTED.md`). Restent : la police de la ROM de l'FX-80 à la
  place de la matrice 5 × 7 générique (les formes sont publiées, [B] FX-80 User's Manual 1983, p. 243-247 ; police d'Epson, à lire d'un fichier local plutôt qu'à versionner) ;
  les glyphes internationaux, imprimés en blanc sous `ESC 6` ; les caractères accentués (jeux internationaux `ESC R`, table du ST contre table Epson) ;
  les taquets verticaux `ESC B` ; une vraie police de qualité courrier pour `ESC x` ;
  l'espacement proportionnel `ESC p` ; un débit réel optionnel (BUSY tenue le temps d'une
  ligne, à la vitesse `draftCps` du modèle) ; le comportement exact d'une commande absente
  d'un modèle ([F]) ; les manuels des LX-810 et ActionPrinter 2000 pour `ESC H` et `ESC Z` ; l'ACK sur GPIP1 du Falcon ; la sortie PDF multipage ;
  l'imprimante dans le cœur libretro, le web et Android. À essayer sur de vrais logiciels :
  copie d'écran Alt+Help du TOS, 1st Word Plus, pilote `FX80.SYS` de GDOS.
- **EWeb ST derrière AERA-Gateway** · P2 ⭘ — navigateur GEM libre (GPL v2) ; EWeb 1.0 a affiché une page HTTP d'un serveur
  local le 2026-11-11 ([recette sur image ACSI](docs/TEST_SOFTWARE.md#par-lethernec-et-le-nat-chemin-livré)). Restent : un
  lien cliqué, la passerelle (`gateway/webgate.py` sur l'hôte, port 8280) et un site HTTPS, puis un test (EWeb non
  versionné). → <https://yaary.music/software/atari-st/eweb/>
- **NetUSBee : validation sur le matériel** · P3 ⏸ matériel — USB4TOS et FreeMiNT vérifiés (Ethernet,
  disque, clavier). Restent la souris sous MiNT, la capture du latch des différentes cartes, le
  timing électrique et l'ITL/isochrone.
  → [`docs/NETUSBEE.md`](docs/NETUSBEE.md)
- **RTL8019AS : restes sans preuve** · P3 ⏸ source · [F] — contenu de la 93C46 du NetUSBee
  (IRQ/E-S/média/duplex lus 0) et 93C46 non modélisée (EEDO=0 : le programmeur d'EEPROM d'Atari.org
  ne tourne pas), registres réservés lus 0, durée de l’auto-load et HLTCLK mode 2.
  Relever la [page 3 à froid](docs/NETUSBEE.md#relevé-ethernet-avant-chargement-du-pilote)
  et la 9346 d’un vrai NetUSBee, mesurer le retour de EEM à zéro
  et vérifier CRDA à PSTOP après écriture distante ([protocole](docs/EXTENSIONS.md#diagnostics-de-la-rtl8019as--bouclage-fifo-crc-interruptions)).
- **NAT : correctifs à remonter dans POM2** · P3 ◐ — cache DNS positif à 60 s et vidé au reset de la carte :
  porté sur la branche POM2 `nat-dns-cache-from-neost` (`9e15c67d`, non poussée). Reste à la fusionner dans
  POM2, puis à reprendre la révision au `extern/nat/README`.
- **Modem / STinG** · P3 ◐ — installation documentée (`docs/TEST_SOFTWARE.md` § Réseau — installer STinG (EtherNEC +
  NAT, modem)). Banc SLIP de bout en bout bloqué. Le modem (`--modem`) est un pont transparent `ATDT hôte:port` ↔ socket
  TCP ; pour STinG en SLIP, il manque trois choses, recensées le 2026-11-12 :
  1. **`SERIAL.STX`**, le module STinG des ports série (« Modem 1 » = USART du MFP) : il est dans l'archive STinG 1.26
     mais **pas** sur `disks/sting_ethernec.st` ni ailleurs dans le dépôt. `tools/make_sting_test.py` ne le recopie pas.
  2. **Un pair SLIP côté hôte** : après `CONNECT`, les octets sont des trames SLIP (RFC 1055) qu'il faut router. NeoST
     n'en a pas ; sous Linux `slattach` ou un `slirp` en mode SLIP derrière un serveur TCP feraient l'affaire, rien de
     tel sur macOS sans Docker. Piste retenue : un numéro réservé du modem branché sur le NAT intégré, qui jouerait le
     serveur de terminaux d'un fournisseur d'accès de l'époque.
  3. **La numérotation** : STinG ne compose pas lui-même ; il faut son `DIALER` (dans l'archive) ou un PRG qui envoie
     `ATDT …` avant d'activer le port, avec `ROUTE.TAB` sur `Modem 1` et une adresse IP fixe.

  Sans ces trois pièces, le seul chemin modem vérifié reste le pont octets ↔ TCP sans pile TCP/IP côté ST
  (`tools/make_net_test.py`, `docs/EXTENSIONS.md` § Modem).
- **NAT : essai sur un LAN physique** · P3 ⏸ matériel — le NAT intégré est jugé en boucle locale
  (`tools/run_nat_sting.py`) ; `docs/EXTENSIONS.md` écrit que ces contrôles « ne qualifient pas toutes les piles Atari
  ni un LAN entre deux ordinateurs physiques ». Jamais essayé entre deux ordinateurs. Source : CHANGELOG 2026-11-09,
  « NAT intégré : remplacement de libslirp par le réseau de POM2 » (« Les nouveaux jobs CI et un LAN physique entre
  ordinateurs restent à exécuter » ; les jobs CI ont tourné depuis, [archive](docs/archive/CHANGELOG_0.6.md)).
- **Banc STinG → theoldnet.com** · P3 ⭘ — le site répond 403 à une requête sans User-Agent depuis 2026-11 :
  ajouter un User-Agent à STGTEST ou changer de cible ; les docs qui attendent « 200 » sont à revoir.
- **Passerelle intégrée au NAT** · P3 ⏸ décision — relais TLS côté hôte pour HTTP, IMAP, SMTP et
  FTP, aux ports des clients AERA ; les services lourds (images, scripts, PDF) restent à une
  AERA externe. Lire d'abord le protocole d'EWeb sur le fil, avec la vraie passerelle.

- **Cartes graphiques VME : Nova, ET4000, Mach32** · P2 ◐ — [Nova ET4000](docs/NOVA.md) en 1024 × 768
  avec les pilotes Joebar sur TT et Mega STE. Mesurer les attentes, le retour
  vertical et les interruptions sur carte. La Mach32 et son accélérateur restent à étudier.
- **Cartouches Ultimate Ripper et Multiface ST** · P3 ⏸ média — les boutons et leurs lignes d'interruption sont
  émulés (`--plug`, `multiface` et `urc`) ; aucune des deux ROM n'a encore tourné. Vérifier gel, menu et
  reprise avec un dump fourni par l'utilisateur (`--cart`). Les clés Cubase 2 et 3 et Notator existent ; pour
  les autres logiciels musicaux, partir de l'[inventaire des clés](docs/EXTENSIONS.md#inventaire-des-clés-st-connues-et-non-émulées).

### Station MIDI
Cas visé : le ST mène la séance (Cubase, Notator), un Mac porte les AU/VST. La sortie est au
niveau (gigue σ 0,4-1,7 ms, `run_midi_sequencer.py`).
- **Interfaces multi-ports** · P3 ⏸ source — C-Lab Unitor, Steinberg Midex : la clé Unitor-N est émulée, pas
  les boîtiers. Aucun protocole publié (ni Hatari ni MAME ne les émulent). Débloqué par un schéma [B], un
  relevé de carte et de PAL [A], ou le pilote Unitor/M.ROS capturé en mémoire [C]. →
  [ce qui manque et les trois sources attendues](docs/EXTENSIONS.md#interfaces-multi-ports-et-smpte-unitor-midex--ce-qui-manque-pour-émuler-le-boîtier)
- **Synchro SMPTE/MTC** · P3 ◐ — MTC tiré du transport du ST vers les sorties hôtes (`midi_mtc=`), éprouvé en
  selftest. Restent l'essai contre un logiciel hôte réel et le SMPTE de l'Unitor (même blocage que ci-dessus).
- **ALSA : identifiants réels** · P3 ⭘ — l'identifiant stable `alsa:<adresse USB>/<port>` est compilé (syntaxe
  vérifiée contre alsa-lib 1.1.3), jamais exécuté : `--midi-list` sur un Linux avec deux claviers identiques.
- **Port virtuel sous Windows** · P3 ⏸ décision — Windows MIDI Services évalué le 2026-11-12 : héberger un
  port exige le SDK C++/WinRT et un runtime séparé, hors MinGW ; ne pas implémenter. Les paires de bouclage
  de *MIDI Settings* (ou loopMIDI) suffisent, à confirmer sur un vrai Windows.
- **Anneau MIDI** · P3 ◐ — réception headless cadencée et saisie du pair dans le GUI (page MIDI, `midi_net=`)
  livrées ; reste un test à deux nœuds (un seul processus, bloqué par A33, § 9).
- **MIDI hôte et manettes : corrections du 2026-12-03 jamais vues sur du matériel** · P3 ⏸ matériel — appareil
  occupé re-tenté sans fermer les autres, statut rappelé en entrée, MTC arrêté avec l'horloge du ST, panique sans
  perte de messages : vus sur CoreMIDI à points virtuels seulement. « Non vérifié : appareil MIDI physique, manette
  réelle, Windows exécuté, Android. » Source : CHANGELOG 2026-12-03, « Chasse aux bugs en cinq zones ; Moira
  `5011f37f` ; format d'état v73 » ([archive](docs/archive/CHANGELOG_0.7.md)).

---

## 7. 📦 Livraison et interface

- **Disquettes `.zip`, `.7z` et `.gz` sur le web et Android** · P3 ⭘ — le GUI de bureau et la
  borne les montent depuis le 2026-11-26 (`util/ArchiveDisks`) ; la page web et l'APK n'en
  montent pas encore. Le web extrairait dans son FS (ou `/uploads`, gardé dans IDBFS) ; Android
  passerait `archiveCacheRoot` à `scanDiskImages` comme la borne.
- **Web : médias gardés, essais à la main** · P2 ⭘ — C:/D: (`/keep`, 2026-12-15) et les
  disquettes de l'utilisateur (`/uploads`, 2026-12-19) sont gardés dans IndexedDB ; les bancs
  `hdkeep` et `fdkeep` tournent sous Chrome sans écran. Restent Safari et Firefox (la page y démarre,
  2026-12-19, mais ces deux bancs n'y ont pas tourné), un vrai
  quota plein (le banc le simule) et la navigation privée (refus attendu, message à voir).
- **Disquette : dialogue avant perte de pistes en mémoire, à jouer à la main** · P3 ⭘ — le bureau demande confirmation à
  l'éjection, au remplacement de l'image et à la fermeture quand des pistes formatées ne vivent qu'en mémoire (0.7.9,
  `App::confirmTrackLoss`, [IMPLEMENTED](docs/IMPLEMENTED.md#écritures-hôte-compagnon-wd1772-et-reprises)). Compilé, jamais
  essayé en interaction, absent de `run_gui_windows.py` : jouer les trois cas à la main après un formatage partiel d'une
  copie `.st`, ou les ajouter au banc.
- **PGO ou LTO pour la page web et l'APK** · P3 ⭘ — seuls les paquets de bureau et le Pi sont compilés avec profil. Web
  (Emscripten) et Android (NDK clang) restent en `-O3` : leur entraînement demanderait un navigateur ou un appareil. Le LTO
  seul se passe d'entraînement et vaut −6 % sur ce Mac (clang) ; essayé sur le web le 2026-12-19, il n'y gagne rien et est
  écarté ([CHANGELOG 0.7.9](docs/archive/CHANGELOG_0.7.md)). Restent l'APK, et pour le web `-msimd128` (non essayé ; Safari ≥ 16.4 requis).
- **Web : l'émulation borne le démarrage accéléré** · P3 ⭘ — mesure du 2026-12-19 ([CHANGELOG 0.7.9](docs/archive/CHANGELOG_0.7.md),
  « Démarrage accéléré de la Workstation ») : 99 % du temps dans les trames, 8,1 ms de wasm par trame contre
  ~5 en natif. Une piste hors émulation : ne pas rendre les pixels du VIDEL des trames jamais montrées
  pendant le démarrage accéléré (`Videl::renderPixels`, 12 % du profil) ; mais l'image (`picture_`) est dans
  l'état sauvegardé : un état pris pendant ce démarrage différerait. À ne faire qu'avec un état qui la
  recalcule, ou en refusant l'état pendant le démarrage accéléré.
- **Page web légère : site publié** · P3 ⭘ · 2026-12-16 — le chargement à la demande
  (0.7.8, `wasm/data/`, `neostFiles`) passe `check_web_jspi.mjs --only firstload,ondemand` sous
  Chrome et Firefox, en local, et la page démarre sous Safari 27.2 (2026-12-19, page sonde). Restent :
  la compression réelle de GitHub Pages pour `.st`, `.msa`, `.wav` et `.sf2` (constat du
  2026-12-16 : `index.data` en `application/octet-stream` était servi en gzip, les nouveaux
  types non vérifiés avant publication) et une visite juste après un déploiement (page de
  max-age 600 contre fichiers neufs : le chargeur doit dire « reload the page », jamais monter).
  À lever : `curl -I` sur chaque type après la première publication.
- **Retour du cours d'assembleur (issue #45)** · P2 ⏸ retour — Devpac 3 et MonST sous
  EmuTOS en C:/D: dans la page publique : ni testés par nous (logiciels commerciaux), ni
  confirmés par l'enseignant. Ne pas en faire une réussite avant son retour. Le 2026-11-24 :
  réponse de l'issue corrigée (lien de cours, `neostReady`) et enseignant contacté
  directement avec une offre d'aide ; le paquet publié passe `--only hdui,statedisk,gemdos`.
- **Vérifier un état sauvegardé juste après l'écriture** · P3 ⭘ — le relire et contrôler son CRC
  (déjà vérifié au chargement) ; un état raté est supprimé et le menu le dit, comme BMAtariST 0.1.1.
- **Format `.scp` (SuperCard Pro, flux magnétique)** · P3 ⭘ — lu par BMAtariST via Hatari ; NeoST lit
  `.st/.msa/.dim/.stx/.ipf`. Formats SCP et KryoFlux STREAM (`.raw`, transitions de flux) toujours absents.
  Confronter au modèle FDC des `.stx`.
- **Page web : lien vers les licences** · P3 ⭘ — la page web ne **renvoie** vers aucune licence
  (`web/shell.html` ne cite ni GPL ni licence, revérifié le 2027-01-01). UX, pas conformité : les trois
  fichiers sont livrés dans `wasm/licenses/` depuis le 2026-09-01, ce qui satisfait la GPL ; un lien en
  pied de page serait mieux. → [`docs/HW_VALIDATION.md`](docs/HW_VALIDATION.md)
- **Borne Pi : écran calé sur la fréquence du ST** · P3 ⭘ — passer l'écran à 50/60/71 Hz (KMS sous
  Linux) et rythmer l'émulation sur ses rafraîchissements, pour un défilement sans à-coup ;
  `AudioPacer` garde déjà le son en phase. BMAtariST le fait sur Pi 4/5.
- **Borne Raspberry Pi : premier essai sur le fer** · P2 ⭘ (priorité à confirmer) — les scripts de `packaging/raspberry/`
  (`provision.sh`, `install_kiosk.sh`, `build_native_pi.sh`, `neost-kiosk.sh`, `neost-session.sh`, `neost-bt.sh`)
  **n'ont pas encore été exécutés sur une machine réelle** : ils sont écrits à partir des recettes standard Debian/Pi OS et
  de ce que `src/gui/` et `src/audio/Audio.cpp` attendent réellement. La cible n'est validée que sur le papier pour
  **Pi 4 / Pi 400 (64 bits)** ; les scripts détectent aussi le Pi 5 et le Pi 3. À faire : dérouler les voies 2.a
  (cloud-init) et 2.b (manuelle) de [packaging/raspberry/README.md](packaging/raspberry/README.md) sur un Pi 4 ou un Pi 400,
  avec un clavier et une carte SD de secours, puis HDMI et Bluetooth, et relever les trames/s et les underruns du journal
  `[Audio]`.
- **Borne Raspberry Pi : valeurs par défaut des scripts absentes du dépôt** · P2 ⭘ (priorité à confirmer) —
  `packaging/raspberry/neost-session.sh:21` prend `roms/tos162uk.img` quand `NEOST_ROM` est vide, et
  `packaging/raspberry/provision.sh:109-112` écrit dans `/etc/neost-kiosk.conf` `NEOST_ROM="roms/tos162uk.img"` et
  `NEOST_DISK="disks/st/New Zealand Story.st"`. Ni cette ROM Atari ni `disks/st/` n'existent dans le dépôt (`roms/` ne
  contient, pour ROM système, que les EmuTOS `etos192/256/512` `fr/uk/us`) : une borne provisionnée sans médias personnels ne démarre pas sur
  ces valeurs. À faire : prendre `roms/etos256uk.img` et `disks/diskA.st` (ou aucune disquette) par défaut dans les deux
  scripts. Le README a été corrigé de son côté (exemple du § 3 et commande `tar` du § 2.a, qui citait aussi `carts`,
  `disks/st` et `disks/stx`, absents).
- **Borne Pi : joysticks câblés sur le GPIO** · P3 ⭘ — vraies manettes d'arcade sur le connecteur du Pi
  (libgpiod), en plus des manettes USB.
- **Retour arrière : essais à la main** · P3 ⭘ — livré dans le GUI de bureau, le web et
  Android (2026-11-11), jugé par `--rewind-test` ; le GUI réel recule aussi (`--rewind-at N`).
  Le bouton *Back* du web a reculé deux fois dans Chrome sans écran, piloté par CDP (refus
  éteint, anneau vide, puis deux pas). Restent à presser Ctrl+Alt+R au clavier, et `REWIND`
  sur un téléphone : l'APK, construit en CI, n'a tourné que sur l'émulateur (`packaging/android/README.md`).
- **Android : clavier physique sur un appareil réel** · P3 ⭘ — clavier (US et FR) et page ROM
  (quatre EmuTOS, choix persistant) exécutés sur l'émulateur arm64 API 36 le 2026-11-12. Reste un
  vrai clavier physique (couche `.kl/.kcm`, disposition AZERTY choisie dans Android), jamais exercé.
- **Android : bruits du lecteur** · P3 ⭘ *(proposé)* — `audio/DriveSoundMix` (cœur, PCM
  sans bibliothèque) les rend déjà pour le cœur libretro ; l'APK n'a qu'un flux SDL et ne
  les joue pas. Le brancher comme `neost_libretro.cpp` (événements des trames entendues,
  moteur suivi par trame).
- **Android : catalogue des disquettes de menus** · P3 ⭘ — le bureau et la borne nomment les disquettes de menus
  par `data/compdisks/` (`src/io/CompDisks.hpp`, lu par `src/gui/AppInit.cpp` et `src/gui/KioskMenu.cpp`) ; rien
  dans `src/android/` ne le lit. Source : CHANGELOG 2026-11-11, « Disquettes de menus nommées » (« Le menu Android
  ne lit pas encore le catalogue », [archive](docs/archive/CHANGELOG_0.6.md)).
- **Android : ce qui manque au frontend** · P3 ⭘ — le frontend (`src/android`, [README du paquet](packaging/android/README.md), qui renvoie à cet item par son titre exact : ne pas le renommer) démarre ST, STE, TT030 et Falcon030, mais il lui manque :
  - stick et boutons virtuels (une manette physique tient seule le port joystick 1) ;
  - import de disquettes par le sélecteur de fichiers système (SAF) : depuis Android 11, les gestionnaires de fichiers sur l'appareil n'ouvrent plus `Android/data`, la copie ne se fait que depuis un ordinateur, par USB (MTP) ;
  - import de ROM utilisateur (TOS Atari) par le même sélecteur : l'APK n'embarque que les six EmuTOS, aucun TOS Atari (politique du Play Store) ; seule la ROM du clavier s'importe déjà (`ACTION_OPEN_DOCUMENT`) ;
  - réglages restants : RAM de la famille ST, volume, zoom, coprocesseur ;
  - sauvegarde d'état ;
  - bruits de lecteur — déjà suivi par l'item « Android : bruits du lecteur » (même §) ;
  - effets CRT (portage du GLSL de bureau vers ES 3) ;
  - relever `targetSdk` (34 aujourd'hui, volontairement) : Google Play exige un `targetSdk` plus récent pour publier, mais le relever peut imposer une autre version d'AGP/Gradle (Gradle 8.9 et AGP 8.5.2 sont épinglés, décalés par rapport au gabarit SDL2). À faire avec un appareil sous la main, pas à l'aveugle ;
  - mesures et essais sur appareil réel : rien n'a tourné ailleurs que sur l'émulateur Android arm64 API 36. En particulier, re-mesurer la cadence : le cœur arm64 sous `qemu-aarch64` a rendu 1000 trames ST (20 s émulées) en 7,1 s le 2026-08-11 ([Valider le cœur arm64 sous QEMU](packaging/android/README.md#valider-le-cœur-arm64-sous-qemu)), ce qui ne dit rien d'un téléphone. Le clavier physique est suivi par « Android : clavier physique sur un appareil réel », les pages DRIVES et la TT-RAM par « TT030 et Falcon030 hors du bureau : essais réels » ;
  - défilement au doigt des listes du menu : compilé (NDK, aperçu de bureau), jamais rejoué sur l'émulateur ni sur appareil ;
  - vrai processeur du clavier : manette et retour arrière en mode réel non joués sur l'émulateur (déjà dans la ligne « Vrai clavier ailleurs que sur le bureau » du tableau d'ordre de reprise).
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
  `neost_core` dans le cadre de [BMAtariST v0.1.1](https://github.com/jhonnaker1/bmatarist/releases/tag/v0.1.1) (Hatari non
  modifié, bare metal sur Raspberry Pi avec Circle, GPL-3.0 comme NeoST ; idées relevées le 2026-11-13) : sa frontière matérielle tient dans `src/host.h` (image RGB565,
  son 16 bits, touches USB, souris, manettes), Hatari s'y branche par `src/port/`. À lever : `EmuFiber`
  (mode sans fibre du web), `std::filesystem` absent de newlib, et d'abord la VITESSE de NeoST sur un
  Pi 4/5 (A12). Leur simulateur PC permet de mettre la couche au point sur Mac.
  Même frontière que le cœur libretro (ci-dessous) : son démarrage partagé et ses entrées neutres servent les deux.
- **A12 — validation des paquets sur machines hôtes** · P1 ⏸ matériel — macOS arm64 passé (sauf
  le pas visuel en session graphique). Restent les pas 3 à 5 pour **Raspberry Pi** (aucun
  budget temps réel mesuré), **Windows** (jamais lancé hors CI), **APK** (émulateur arm64 seulement, aucun appareil :
  l'APK entier a tourné sur l'émulateur Android arm64 API 36 le 2026-11-12, pas 3 et 4 passés sur émulateur, pas 5 non
  mesuré ; `docs/HW_VALIDATION.md` § « Android arm64 », `packaging/android/README.md` § « Essayer sur l'émulateur
  Android ») et **Linux**. Ne dit rien de la fidélité. Le budget temps réel est à mesurer
  sur ces machines (`run_perfbench.py --budget`). → [`docs/HW_VALIDATION.md`](docs/HW_VALIDATION.md)
  - Correctifs propres à Windows, compilés et jamais exécutés sur un PC (à rejouer lors de la passe Windows d'A12) :
    minuterie de 1 ms demandée pour toute la session (issue n° 48, signalée par copsonit : une image sur deux
    pouvait sauter, environ 30 images par seconde sans sortie MIDI ; `TimerResolution`, `src/gui/AppLoop.cpp` ;
    CHANGELOG 0.8.0, « Windows : cadence du bureau (2026-12-28) » : « Compilé pour Windows, pas encore essayé sur
    un PC ») ; `_FILE_OFFSET_BITS=64` (au-delà de 4 Gio une écriture ACSI visait le mauvais secteur,
    `CMakeLists.txt`) et manifeste `activeCodePage` UTF-8 (`packaging/windows/neost.manifest`) : « Compilé en
    croisé, non lancé » (2026-11-11, « Chasse aux bugs en quatre vagues ; format d'état v60 »,
    [archive](docs/archive/CHANGELOG_0.6.md)) ; `connect` refusé lu dans `exceptfds` (`src/net/Socket.cpp` ; un `ATD`
    vers un port fermé attendait 5 s) : « Compilé avec MinGW, non lancé » (2026-11-11, « Retour arrière sur le web et
    Android », même archive).
- **Interface : vers la 1.0** · P1 ◐ *(demandé par l'auteur le 2026-12-13)* — ce qui est fait est au [CHANGELOG 0.7.9](docs/archive/CHANGELOG_0.7.md) et
  dans [`docs/IMPLEMENTED.md`](docs/IMPLEMENTED.md). Restent, dans l'ordre d'utilité pour qui découvre NeoST :
  1. **Essai par quelqu'un qui ne connaît pas NeoST**, dix minutes sans aide : le seul juge de cette liste.
  2. **Assistant de démarrage** : valider la mémorisation puis le redémarrage depuis une archive sur Windows et Linux.
  3. **Deux niveaux d'interface** : par défaut jouer, disquettes, états et réglages courants ; puces et débogueur à part.
  4. **Web et Android** : démarrent encore sur EmuTOS US à 60 Hz ; leur donner les réglages de départ du bureau.
  5. **Sélecteur de fichiers** : jamais ouvert sous Windows ni sous Linux (zenity, kdialog).
  6. **Choix d'une manette par appui** : essayé sans manette branchée seulement.
  7. **Bibliothèque** : jaquettes locales, regroupement des disquettes d'un même titre.
  8. **Configuration** : paragraphes remplacés par des infobulles, valeurs par défaut visibles, réglage trouvé surligné.
  9. **Débogueur** : pile d'appels ; édition de la mémoire dans les vues supplémentaires.
  10. **Enregistrement** : environ 260 Mo par minute au pire ; un codec plus dense, et le bruit du lecteur.
  11. **Lisibilité** : thème clair, parcours complet au clavier, contrastes vérifiés.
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

### Chantiers demandés par l'auteur *(2026-12-17, dans cet ordre)*

- **Paint editor, suite** · P2 ◐ — TT et Falcon, base de la trame présentée, rasters, bordures et défilement
  fin à l’arrêt, mode « smear » du TT et lignes doublées du VIDEL, Degas et NEOchrome sur TT et Falcon en
  résolution ST : faits (0.7.9). Restent : l'import et l'export des modes propres au TT et au Falcon (256
  couleurs, vrai-couleur : aucun format Degas ou NEOchrome, un PNG de l'écran serait le candidat) ; le
  retour de la couleur tenue du « smear » au début de chaque ligne ([F], cas `vga-hold` de
  docs/TT_BRINGUP.md) ; à l’arrêt, une ligne à bordure ouverte et de
  couleur unie (position non déterminable) et les lignes moyenne-dans-basse attendent la reprise ; l'aperçu
  à l’arrêt d'une fenêtre ouverte machine déjà arrêtée n'a pas le journal du faisceau. Le parcours d’import et
  l’afficheur Spectrum sont décrits dans [DEV](DEV.md#éditeur-de-dessin-corepaintmodel-guipainteditor).
- **NeoST Megademo : lectures du disque plus régulières** · P2 ⭘ — le TOS lit secteur par secteur ; quand la VBL
  de la démo retarde la commande suivante, le secteur attend un tour, et la période des secteurs, proche de celle de la
  trame, groupe ces pertes. Dans NeoST (ST, TOS 1.04), dix pistes prennent de 250 à 360 trames ; à la première boucle,
  deux images commencent en retard sur ST (14 et 27 trames ; deux fois 15 avant la refonte des illustrations du
  2026-12-18) et trois sur STE TOS 1.62 (2, 14 et 28 ; avant : 3, 25 et 25). Aucune avec EmuTOS ou TOS 2.06. Pistes :
  alléger la VBL pendant la lecture sans changer le bandeau, ou un chargeur à lecture multisecteur. À mesurer sur un
  vrai lecteur avant de choisir. → `neostgames/demos/neostmegademo/VERSION-10MIN.md` § Interludes Spectrum 512.
- **Workstation installable depuis l'application : clôture sur les paquets réels** · P1 ⭘ — le menu des
  modèles installe Ocean ou Graphite depuis `workstation/starter.lzma` et les démarre avec leurs services ;
  `tools/check_workstation_install.py` le prouve sur macOS avec un paquet factice et un compte neuf (fichier
  créé sous FreeMiNT retrouvé au redémarrage, bash et TOSWIN2 lancés, Graphite compris). Reste : le même
  parcours avec le `.dmg`, l'AppImage et le zip Windows produits par la CI, sur un compte neuf (le banc saute
  sans mtools, absent des runners). → [Workstation](docs/WORKSTATION.md#depuis-le-menu-des-modèles)

- **Bruits du lecteur au choix : restes** · P2 ◐ — bureau et libretro proposent Steem SSE (défaut) ou MAME
  (0.7.9, `audio/DriveSoundMix`), la page web aussi (menu « Drive: », jeu choisi seul téléchargé). Restent : le
  déplacement de tête de MAME selon la période des pas
  du WD1772 (le FDC ne la transmet pas : 6 ms toujours) ; licence des sons de Steem SSE : MIT selon
  l'auteur (2026-12-17), source écrite à retrouver avant de l'inscrire dans la notice ; un essai du module
  libretro construit (seule la compilation du fichier a été vérifiée).
- **Disquette réseau sans carte réseau : page de test** · P2 ⭘ — le bureau dit « This disk needs the network
  card » et branche EtherNEC et NAT au clic (0.7.9, [extensions](docs/EXTENSIONS.md)). Restent : la page de test
  distante (voir « Banc STinG → theoldnet.com », § 6) ; un pilote MiNTnet rangé à
  plus d'un niveau de dossiers (`\MINT\1-19-CUR\`) ; le même avis dans libretro, la page web et Android.

### Scène démo et outils de développement

*Annoncé seulement une fois livré : [ce qu'une annonce peut affirmer](docs/outreach.md#ce-quune-annonce-peut-affirmer-aujourdhui).*

- **Carte mère vivante** · P2 ⭘ — afficher dans le [débogueur](src/gui/Panels.cpp) un schéma interactif de la machine.
  Animer les échanges observés sur le bus et ouvrir les registres d’une puce au clic. En pause, avancer événement par événement.
  Premier cas sur STE et Mega STE — suivre la fin d’un bloc DMA audio, le front sur TAI et le décompte du Timer A du MFP.
- **Symboles DWARF : restes** · P3 ◐ — `--symbols prog.elf` lit .symtab et .debug_line (DWARF 2 à 5) ; le
  débogueur montre `fichier.c:ligne` et s'y arrête (`core/ElfDebug`, [CHANGELOG 0.7.9](docs/archive/CHANGELOG_0.7.md)), essayé sur m68k-elf-gcc et
  vasm (`tests/elf`). Restent : les lignes dans les traces (`--trace`) et la carte de chaleur, le DWARF 64 bits,
  .debug_info (variables, types) ; vlink et la chaîne m68k-atari-mint (sortie ELF de m68k-atari-mintelf, absente de
  ce Mac) pas essayés.
- **Step Back : restes** · P3 ⭘ — pas d'ancrage avant la première pause ; MIDI, réseau et port série vers l'hôte ne
  sont pas relevés (refus par divergence) ; une entrée posée pendant une instruction garée par le blitter est rendue à
  la fin de l'instruction.
- **NatFeats (Native Features)** · P2 ◐ — [socle et pilotes](docs/WORKSTATION.md) testés sous EmuTOS et FreeMiNT.
  Vérifier le presse-papiers GLFW hors macOS sur un bureau isolé, le premier résultat natif du banc HostFS Windows et la reprise
  des descripteurs après chargement. Étudier le vecteur 8 pour les appels interdits et le pilote disque NF_SCSIDRV.
- **Exemples par chaîne d'outils** · P3 ⭘ — vasm, gcc-m68k et rmac/rln : un projet minimal et une commande qui
  assemble, lance NeoST, s'arrête sur un symbole et lit une variable.
- **Installer son TOS sans chercher : restes** · P3 ◐ — le dépôt sur la fenêtre reconnaît, range et propose
  (0.7.9, `gui/TosInstall`) ; la page ROM, le choix d'un TOS par modèle et `pickTosForMachine` parcourent
  aussi le `roms/` de l'utilisateur (0.7.9). Restent : le même geste sur
  la page web, libretro et Android ; un TOS en `.rom` ou `.bin` d'une autre taille que celles d'une ROM
  reste refusé. « TOS intégré » ne sera pas annoncé.
- **Ouvrir avec NeoST hors macOS** · P3 ⭘ — macOS déclare ses types et reçoit le document (0.7.9,
  `gui/OpenDocuments_mac.mm`, `packaging/macos/write_info_plist.sh`). Linux : `Exec=neost %f`, mais aucun
  `MimeType` (les images Atari n'ont pas de type partagé ; il faudrait un paquet de types
  shared-mime-info et une intégration de l'AppImage). Windows : un `.zip` sans installeur, donc sans
  association ; « Ouvrir avec » passe le fichier en argument positionnel, qui n'accepte que ROM et
  disquette.
- **Vidéo courte pour les annonces** · P3 ⭘ *(proposé)* — vingt secondes d'une démo STE ou Falcon difficile et du MIDI,
  produites par une commande reproductible. Vérifier d'abord l'autorisation des auteurs de la démo montrée.
- **Visibilité** · P3 ⭘ *(priorité proposée)* — tâches sorties du [plan de communication](docs/outreach.md) le 2027-01-01 ;
  publics, ordre des démarches et [règles](docs/outreach.md#règles-de-prise-de-parole-publique) y restent. C'est l'auteur qui
  publie et prend contact.
  - Ce qui aiderait plus qu'une annonce : la recette de cours ; l'installation de la Workstation sans terminal (item
    « Workstation installable depuis l'application : clôture sur les paquets réels ») ; un essai sur un vrai téléphone et
    sous Safari (items « Android : clavier physique sur un appareil réel » et « Web : médias gardés, essais à la main ») ;
    des pochettes dans la bibliothèque (« Interface : vers la 1.0 », point 7) ; pour les archivistes, une option qui garde
    les écritures à part des images `.st` et `.msa`.
  - Fiche de presse à écrire : une page courte en anglais et en français, dans le dépôt : ce que fait NeoST, ses limites,
    sa licence, l'aide de l'IA, trois images, une vidéo de 20 à 30 secondes. Rien d'absolu : ni « fidélité parfaite », ni
    « sans bug ».
  - Wikis : ajouter NeoST à la page *Atari ST emulators* d'Emulation General Wiki et créer une fiche sur Atari-Wiki
    ([lieux et contenu](docs/outreach.md#a-wikis-techniques)).
  - Deuxième série de vidéos (voir aussi « Vidéo courte pour les annonces ») : garder le pilote, les actions envoyées à
    chaque démo, les minutages et les rushes hors du répertoire temporaire ; essayer une capture PAL à 50 images/s
    effectives et un cadre où l'émulation occupe plus de place ; caler la première note sur le lancement de la lecture
    dans Cubase et montrer le changement de profil entre FreeMiNT et Doom
    ([première série](docs/archive/videos-0.7.6.md#à-reprendre-pour-la-deuxième-série)).
- **Retours de la scène démo** · P2 ⏸ auteur — l'avis technique qui compte sur ST et Falcon vient des codeurs bas niveau :
  Paulo Simoes (*The Overscan Demos*, HWTST), Troed/Sync (*Closure*), Leonard/Oxygene, Evl/DHS, mikro
  (FreeMiNT, CT60), Thomas Huth et Nicolas Pomarède (Hatari). Préparer de quoi juger sur pièces : écarts avec
  Hatari documentés, mesures de vraies machines, cas reproductibles en une commande. C'est l'auteur qui
  prend contact et décide du moment ; chaque retour entre ici comme un cas à reproduire ou une mesure [A].

### Cœur libretro

État, règles et mesures → [`docs/LIBRETRO.md`](docs/LIBRETRO.md) ; guide livré avec le paquet
→ `packaging/libretro/README.md`. Jugé par `tools/run_libretro.py` et `tools/check_slang.py`, en CI (job « Cœur
libretro ») ; un zip par hôte sort de `release.yml` (jobs `libretro*`).

#### Soumission et RetroArch réel

- **Proposer le cœur à libretro** · P2 ⏸ décision — prêt depuis le 2026-12-17
  ([construction](docs/LIBRETRO.md#construction-par-la-chaîne-de-libretro) ; brouillons de la page libretro/docs et du
  message dans `packaging/libretro/`). Restent : (1) décider `is_experimental` (`"true"` aujourd'hui) ; (2) faire tourner
  `.gitlab-ci.yml` sur git.libretro.com (miroir à demander à un administrateur ; jamais exécuté). Les bruits du lecteur
  (Steem SSE, Stefan jL) restent dans les paquets, crédités et sans modification (auteur, 2026-12-17).
  Non vérifié dans la simulation des modèles du 2026-12-17 (`docs/LIBRETRO.md` § « Construction par la chaîne de
  libretro ») : la version de GCC de l'image `aarch64-ubuntu:latest` (plancher : GCC ≥ 10, C++20 de Moira), les images
  Linux de libretro et l'image MXE elle-même ; [F] les paquets MXE de `libretro-build-mxe-win-cross-cores:gcc16` lient en
  principe `msvcrt.dll` — à vérifier dans l'image.
- **Cœur libretro : Emscripten et armhf** · P3 ⭘ *(proposé)* — un autre cœur du même auteur teste un cœur statique Emscripten sous
  Node et un build armhf sous QEMU ; NeoST n'a ni l'un ni l'autre. RetroArch, lui, est lancé en CI sous Linux
  (`libretro-linux.yml`, job `retroarch`).
- **Le module dans un vrai RetroArch : Pi, Android, Windows, Linux** · P1 ⭘ — passé sur macOS (RetroArch 1.22.2, Vulkan ; le
  pilote Metal de RetroArch ralentit tout, la notice conseille Vulkan) et sous Linux (`libretro-linux.yml` démarre le bureau
  dans le RetroArch d'Ubuntu, 2027-01-01) ; journal par hôte dans [`docs/LIBRETRO.md`](docs/LIBRETRO.md). Restent :
  - Pi et Android : installation et jeu dans RetroArch, et le pilote GLES (les `.glslp` générés sont livrés depuis le
    2026-12-03, jamais essayés sur l'appareil ; le paquet Android ARM64 n'a tourné qu'avec un frontend de test dans
    l'émulateur Android 16) ;
  - Windows : jamais lancé dans RetroArch (le zip n'est joué que par le banc) ;
  - macOS, pilote **gl** (contexte 2.1) : effet à l'écran des `.glslp` à revoir depuis le retrait de la ligne `#version`
    (validé par `check_glsl.py` seulement), et fenêtre tombée à 0 % de CPU après ~3 min (Falcon sous EmuTOS, bureau jamais
    atteint avec ses icônes, 2026-12-05).
- **Publier les paquets libretro** · P3 ⏸ décision — pas de sortie libretro pour l'instant
  (auteur, 2026-11-26) : les zips `NeoST-libretro-*` restent des artefacts du run, écartés de
  `publish` ([paquets publiés](docs/RELEASE.md#la-procédure)). Rien de public sur le futur cœur 68000 dans leurs notes.
- **RetroArch : options TT et Falcon avec médias réels** · P3 ⭘ — le frontend
  de test libretro monte deux disques SCSI et un CD sur TT, puis un disque IDE
  et un CD ATAPI sur Falcon. EmuTOS voit les partitions et reprend les états.
  Les commandes CD et l'audio passent dans le banc 68030. RetroArch 1.22.2 sur
  macOS monte les mêmes combinaisons. Reste la lecture et la persistance depuis
  le bureau GEM avec les pilotes et sorties audio choisis.
  [Guide libretro](docs/LIBRETRO.md)
- **Coût des états du Falcon dans RetroArch** · P2 ⭘ — le bureau Falcon 4 Mio
  a été mesuré avec le frontend de banc sur Mac. Mesurer l'anticipation et le
  retour arrière en jeu dans RetroArch. [Mesures](docs/LIBRETRO.md#trame-états-et-anticipation-sur-st--neost-hatarib-hatari) ·
  [relevé du bureau Falcon 4 Mio](docs/LIBRETRO.md#bureau-sur-mega-ste-tt-et-falcon)
- **Module sans coroutine : confirmer le choix** · P2 ⏸ décision — depuis le 2026-12-03 le
  module joue `runFrame` sans `EmuFiber` pour que `retro_serialize` ne soit jamais refusé ;
  un blit HOG de plusieurs trames tient alors un seul `retro_run` plus longtemps. Mesurer
  la pire trame sur les titres à longs blits et confirmer ou revenir à la coroutine.
- **Libretro : seconde instance devenue principale** · P3 ⭘ — la première a écrit sur la disquette, puis est détruite : la seconde
  tient la copie privée pour modifiée par un tiers, refuse l'état et n'enregistre plus (`Fdc.cpp`, « backing image contents
  changed » ; 0.8.0 comprise, trouvé le 2027-01-01). RetroArch ne garde la seconde que pour ses trames cachées. Recette : cas `second_instance_media`
  sans `neost_fast_boot=disabled`. Une correction relirait la copie à la promotion sans perdre la garde contre un autre processus.
- **Cadrage d'un invité qui rejoint** · P3 ⭘ — l'invité cadre l'image autrement pendant
  environ deux trames. Affichage seul : l'émulation est identique, et le toucher ne dépend plus du
  cadre montré (2026-12-31, cas `state_touch_framing`).

#### Compatibilité et campagnes

- **Machine automatique : au-delà du son DMA** · P3 ⭘ — la détection repose sur
  `mmioNeedsBetterMachine` (son DMA, joypads, blitter, SCU, SCC, cache). Un jeu STE qui
  teste le matériel par la valeur lue (sans faute) reste sur ST : « STE » dans le nom (mot
  isolé ou `(STE)`), ou l'option. Recenser les titres de la collection qui le font.
  Falcon, relevé du 2026-12-31 sur les six archives de `disks/etalons/falcon` en *Automatique* : cinq rendent la
  main sans faute ou manquent de mémoire, une seule (`ENRAGE.ZIP`) faute sur un registre du Falcon, `$FF8006`. Le registre
  ne suffit donc pas ; `(Falcon)` dans le nom serait sûr, pas « Falcon » seul, qui est aussi un jeu ST.
- **Campagne : un classement qui voit les écrans « insérez le disque B »** · P3 ⭘ *(proposé)* —
  `tools/libretro_corpus.py` classe « noir » un écran presque noir à texte sombre : Epic et
  Golden Axe (2026-11-26) y finissent, fidèles, faute de disque 2 (`docs/CASE_STUDIES.md`).
  Insérer la disquette suivante de la liste (R3) et taper Return quand l'image se fige,
  ou relire la planche (`--sheet`).
- **Campagne IPF** · P2 ⏸ médias — un seul titre IPF validé (*Hammerfist*). Passer un lot
  d'IPF fourni par l'auteur au boot et au premier écran de jeu, noter ce que l'absence de
  DPLL pendant l'émulation fait tomber. Préalable à toute annonce « IPF sans capsimg ».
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
- **Retour arrière : franchir les écritures STX** · P3 ⭘ *(proposé)* — depuis le 2026-11-25,
  une copie de média porte l'overlay d'écriture d'une STX/IPF (format `.wd1772`) et
  `restoreMedia` le rejoue : le retour arrière (`core/Rewind.cpp`) pourrait reculer au-delà
  d'une sauvegarde de jeu au lieu de vider son anneau (`stxWrites`). Changer la règle et
  le cas `--rewind-test` qui la garde, sur le GUI, le web et Android ensemble.

#### Performance du module (PGO, LTO, hatariB)

- **Trame émulée : l'écart avec hatariB** · P2 ⭘ — mesures acquises :
  [jeu actif sur STE](docs/LIBRETRO.md#vector-rally-en-course-ste--trame-face-à-hatarib),
  [profils de `sync`](docs/archive/LIBRETRO_MESURES_2026-12.md#synchronisation-cpu-dans-vector-rally-et-obsession) (section archivée ; résultat retenu dans
  `docs/PERFORMANCE.md`),
  [module sans profil](docs/PERFORMANCE.md#pgo-et-lto-du-module-libretro),
  [trame et états au bureau ST face à hatariB 1.1](docs/LIBRETRO.md#trame-et-états-au-bureau-st--neost-face-à-hatarib-11).
  Reste à comparer l'anticipation au bureau stabilisé et à mesurer le cœur `hatari`.
- **Coût d'une trame sur Raspberry Pi** · P3 ⭘ *(proposé)* — la vitesse de l'accélération (`neost_fast_speed` : 2, 4 ou
  8, 8 par défaut) borne les trames émulées par trame de l'hôte ; un hôte qui ne tient pas huit trames dans la sienne
  saccade et vide son tampon de son. Le coût d'une trame du module sur Raspberry Pi n'est pas mesuré : le mesurer
  (`tools/libretro_bench.py`) avant de garder 8 comme défaut sur cet hôte.
  [Vitesse de l'accélération](docs/LIBRETRO.md#démarrage-automatique-machine-tos-mémoire-autorun-accélération)
- **Module PGO+LTO : Linux et Windows** · P3 ⭘ — Linux (GCC : `-fprofile-generate`/`-use`, ou passer le job à clang) et
  Windows (MinGW) restent en -O3 ; le paquet macOS sort de `tools/build_libretro_pgo.sh`, dont le job n'a pas encore tourné
  en CI. Réutiliser `packaging/pgo_build.sh`, qui fait ce travail pour les paquets de bureau (GCC et clang, contrôle des
  profils). [Recette](docs/PERFORMANCE.md#5-la-recette-de-build--pgo--lto)
- **Module : LTO sous MinGW** · P3 ⭘ — `NEOST_LIBRETRO_LTO` est actif par défaut avec Clang et, depuis le 2027-01-01, avec GCC
  sous Linux (`libretro-linux.yml` : 9 à 19 % par trame sur x86_64, 9 à 11 % sur ARM, banc entier vert). L'essayer sous Windows, puis étendre
  le défaut. [Mesure](docs/PERFORMANCE.md#pgo-et-lto-du-module-libretro)

#### Entrées et clavier virtuel

- **Clavier : une table de position neutre** · P3 ⭘ *(proposé)* — GLFW (`StKeys.cpp`), Android et libretro (`RETROK_*`,
  `neost_libretro.cpp`) ont chacun leur table touche → scancode ST. Une table indexée par position (usage HID USB), chaque
  frontend n'y branchant que sa traduction.
- **Jagpad, palettes et adaptateur parallèle : témoins** · P2 ⭘ — les périphériques du lot
  d'entrées (2026-12-02) compilent et se règlent, mais aucun programme ne les exerce. La
  matrice du Jagpad (boutons, directions) et le câblage de l'adaptateur sont sourcés depuis
  le 2026-12-03 par une mesure tierce sur vrai STE ([A] tiers : JOYTEST, S. Perez, `docs/fr/NOTES.md` (sha256 e1970cf9…), rouvert le 2027-01-01 ;
  STE réel pour le Jagpad, machine non nommée et adaptateur du type Gauntlet II pour le câblage) ; le pavé numérique et les
  rangées en parallèle n'ont qu'un document tiers (FAQ des ports étendus, 1996) ; les
  palettes restent sans source. À faire : jouer `JOYTEST.TOS` (MIT,
  github.com/stephane-perez/joystick-tester) au banc et lire son écran, puis un titre réel
  par périphérique et des profils vérifiés sur les jeux (les deux livrés ne le sont pas).
- **Clavier virtuel : essai dans RetroArch et sur Android** · P2 ⭘ — L3 long, deux doigts,
  souris vue comme pointeur, lisibilité sur téléviseur, moyenne résolution (non capturée),
  son pendant la pause de l'aide. Avec le Jagpad au joueur 1, L3 n'ouvre plus le clavier :
  il faut lui lier un bouton ; la section « On-screen keyboard » de l'aide dit toujours
  « Select, L3 : Close » quand L3 est relié à autre chose.
- **Clavier virtuel : clavier du 520/1040 ST** · P3 ⏸ source · [F] — les largeurs du bureau suivent le dessin du Mega STE ; une photo
  cotée du 520/1040 dirait si les siennes sont les mêmes. Dans RetroArch, les largeurs hors F1 à F10 restent approchées. Return reste sur une seule rangée.
- **Profils d'entrée relus à chaud** · P3 ⭘ *(proposé)* — `system/neost/input_profiles.txt`
  n'est lu qu'au chargement du cœur.
- **libretro : bouton tenu dans un état d'avant le bloc d'hôte** · P3 ⏸ décision — bureau, web et Android rendent à
  l'IKBD l'entrée que l'hôte tient après une reprise ou un retour arrière (`io/IkbdHeld.hpp`). libretro n'en a pas
  besoin pour ses propres états : le bloc d'hôte de l'état garde le bouton envoyé (`g_s.mouseL`,
  `neost_libretro.cpp`), et le relâchement part à la première trame, même résultat que sans
  rechargement (cas `mouse_released_after_state` de `run_libretro.py`, passe 9 du 2026-12-17 ; rouge si le bloc
  n'est pas relu). Reste un état sans bloc d'hôte (ancien format) : `g_s.mouseL` repart à faux, un bouton
  enregistré enfoncé reste tenu jusqu'au prochain mouvement. Trancher : l'accepter, ou relire le bouton de l'IKBD
  restauré à la place.

#### Shaders

- **Shaders : le bureau rattrape le module** · P3 ⭘ — `CrtEffectStack` n'a ni la passe de
  câble ni le halo, que le slang a repris de POM2 ; et le choix automatique du moniteur
  (SC1224/SM124 selon la hauteur) n'existe qu'en slang. Une seule source pour les deux.
- **Shaders GLSL et `neost-rf` sur un vrai pilote** · P2 ⭘ — la branche GLES 2 des `.glsl`
  (la seule que RetroArch prend sous GLES, GLES 3 compris, depuis le retrait de `#version` le
  2026-12-05) n'est que compilée par glslang (`tools/check_glsl.py`) : un vrai pilote GLES n'a jamais joué les `.glslp` ;
  sous GLES, même GLES 3, les passes compilent en ES 1.00, où `fwidth` dépend de `GL_OES_standard_derivatives`, sans quoi
  l'anticrénelage des bords, des lignes et du masque tombe ; le job CI « Rendu slang contre GLSL »
  (`tools/render_shaders.py --compare`) n'a jamais tourné ;
  `neost-rf` demande du `highp` en fragment (faux sur un Mali-400) et son coût sur un Pi
  n'est pas mesuré. Le manuel de service du 520ST/1040ST et le schéma C070231 (feuille 3)
  établissent le quartz couleur séparé (4,433618 MHz en PAL), sa boucle à phase asservie
  et les 283 périodes par ligne (2026-12-03 ; [B] Atari 520ST/1040ST Service Manual, « Video Interface », p. 2.7-2.8 (PDF 17-18), sha256
  2bb10c3c… : boucle à phase asservie, absente des premières cartes ; [B] Atari, Schematic Diagram (520ST/260ST),
  dessin C070231, feuille 3, table de référence, sha256 cabf194b… : PAL Y2 = 32,084988 MHz et Y3 = 4,433618 MHz ;
  les 283 périodes sont déduites du rapport 2048/283 des deux quartz) ; restent de grade F les filtres du
  téléviseur et l'avance de phase à 60 Hz.

---

## 8. 🧱 Dette d'architecture et de documentation

Issue de l'audit du 2026-08-27 et des revues suivantes ; le soldé est au `CHANGELOG.md`.
Le suivi de `src/core/Cpu68k.cpp` figure au § 9. Garde-fous permanents (ce qu'il ne faut pas faire) → [DEV.md](DEV.md#garde-fous-à-ne-pas-faire).

- **A38 — tenue du registre** · P3 ⭘ — `tools/fast_guards.json` inscrit les étapes du palier
  `fast` ; consigner chaque vrai déclenchement dans le commit qui corrige le défaut.
- **A39 — modules jamais audités** · P3 ◐ — désigner le prochain module jamais audité (`src/net` et le bac à sable GEMDOS
  sont faits, [archive du CHANGELOG 0.6](docs/archive/CHANGELOG_0.6.md), 2026-11-12).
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
- **SGDL (OrionSoft)** · à classer — bibliothèque payante : à vendoriser dans `dev/sgdl` seulement après achat
  (`dev/sgdl` n'existe pas). Elle se compile avec le GCC `m68k-atari-mint` et libcmini :
  [chaîne m68k-atari-mint](dev/TOOLCHAIN_M68K_MINT.md). À supprimer si SGDL est abandonné.
- **libcmini : `Makefile` et `Make.config.local` hors Git** · à décider — `git check-ignore -v` donne
  `.gitignore:11` (motif `Makefile`) pour `dev/libcmini/Makefile` et `dev/libcmini/.gitignore:1` pour
  `dev/libcmini/Make.config.local` ; aucun des deux n'est suivi, donc `cd dev/libcmini && make` échoue sur un clone.
  Soit les versionner (exception dans `.gitignore`), soit garder la recette de reconstitution écrite dans
  [chaîne m68k-atari-mint § Construire libcmini](dev/TOOLCHAIN_M68K_MINT.md#construire-libcmini).

---

## 9. 🔁 Suivi du cœur et questions du 68000

Le Moira officiel est en place depuis la 0.7.0 ([histoire du port](docs/MIGRATION_MOIRA_070.md)).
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
  boucles d'attente conservée, saut des `jclr`, prologue hors ligne). Reste après l'allègement du rattrapage
  (2026-12-10) : l'interpréteur lui-même (`dsp56k_execute_instruction`, `dsp_calc_ea`, `dsp_pm_*`, `read_memory`,
  `dsp_write_reg`, environ les trois quarts du temps du DSP) ; la boucle de `runUntil` (une dizaine de cycles par
  instruction, l'état relu après chaque appel opaque) ; les dates des trois domaines de la matrice recalculées à chaque
  `Crossbar::runTo`, puis dans `notifyNext` (le cache de `Crossbar::nextEvent()` a depuis répondu à ce dernier point pour
  `runTo`, voir PERFORMANCE § 8 « Gardé »). Profil 68030 du 2026-12-04 : l'interpréteur du DSP pèse un tiers d'EPlay
  ([mesures](docs/PERFORMANCE.md#7-le-68030-du-tt-et-du-falcon-2026-12-04)).
- **Ordonnanceur et SCC : points chauds du Falcon** · P3 ⭘ — `Scheduler::runTo` fait ~24 % du
  temps inclusif sur Sonolumineszenz (profil `sample` du 2026-12-10), `Scc::onBrgEvent` et
  `updateRR0` ~3 %. Les rendre paresseux changeait les échéances sérialisées (écarté au § 7 de
  `PERFORMANCE.md` pour le TT) ; chercher un gain qui garde l'état identique, mesuré en cycles.

### Questions du 68000

Le cœur donne au banc fx68k : 38 variantes sur 48 en accord cycle à cycle.
Les 10 écarts restants sont relevés sur fx68k @ `0602ee46`. Les
captures RTL localisent les accès et leur date. Les mesures sur matériel et les
documents primaires gouvernent la décision. Le microcode transcrit et fx68k
partagent leurs sources. La chaîne MFP→IPL de NeoST ajoute ses propres délais.
→ [Banc fx68k](docs/FX68K_BENCH.md)

- **Table BCD de flamewing** · P3 ⭘ · [— → A] — [A] hors ST : ABCD, SBCD et NBCD avec les drapeaux N et V
  que le manuel déclare indéfinis, validée sur deux Mega Drive. Comparer à Moira.
- **Double faute sur pile impaire : date de HALT** · P2 ⏸ matériel · [D] — NeoST
  s'arrête désormais sans écrire de trame arrondie. Restent à mesurer les cycles
  amorcés, la notification de la première faute et la date de HALT.
- **Prise d'IPL sur ST et Mega STE** · P2 ⏸ source · [F] — le STE suit fx68k + GSTMCU pour la HBL et pour la VBL pendant un STOP, depuis le 2026-11-04 (`docs/STCPU_BENCH.md`). Hors STOP, sa VBL se prend au dispatch, car l'intro de Vroom `[cr Elite]` se fige sinon ; ST et Mega STE gardent le commit
  d'Hatari, faute de modèle du GLUE. Le 68000 est le même : à trancher par un modèle du GLUE ST, ou un relevé de tiers.
- **Sonde d'entrée VBL : trois PC en désaccord avec le témoin, et collision VBL du TOS 2.06** · P3 ⭘ *(priorité
  proposée)* — `tools/run_vbl_entry_probe.py` : 16/19 PC empilés concordent entre NeoST et **[D] fx68k @ 0602ee46 + GSTMCU
  @ 4a6db7cc** ; c'est un désaccord entre modèles, pas trois erreurs matérielles établies. La variante préarmée donne 19/19
  mais bloque Vroom `[cr Elite]` : rejetée, les jeux fonctionnent sur le vrai matériel. L'audit du 2026-11-05 a écarté le
  verrou VBL de `register.v`, la réécriture synchrone de VSYNC et la durée du reset (19 PC inchangés à chaque
  substitution). Restent à vérifier : l'échantillonnage IPL de fx68k (`fx68k.sv:219-224`, deux étages sur `enPhi2`) face
  au point de reconnaissance du véritable 68000, que le modèle ne mesure pas ; la phase d'horloge entre CPU et GLUE
  (NeoST, phases E-clock 0/2/4/6/8 : 16/5/14/9/8 PC identiques au témoin ; ce balayage montre une sensibilité et ne sert
  pas à choisir une phase) ; une autre interaction de NeoST, que le blocage Vroom peut aussi désigner. Le correctif de la
  collision TOS reste ouvert (« Collision de pile au démarrage de TOS 2.06 », § 4) : le désaccord sur le PC interrompu et
  la compatibilité Vroom doivent être résolus ensemble, puis la recette TOS vérifiée de nouveau.
  [Résumé de l'audit](docs/STCPU_BENCH.md#sonde-dentrée-vbl--ce-que-laudit-a-établi),
  [la collision](docs/CASE_STUDIES.md#tos-206--la-vbl-écrase-le-contexte-sur-la-pile-temporaire-2026-11-04),
  [récit complet](docs/archive/STCPU_BENCH_AUDIT_VBL_2026-11.md).
- **Dio : six opérations .L immédiates où NeoST diffère** · P3 ⭘ — sur les 863 erreurs de bus de Dio ([A] STE réel,
  p228068 et p228069), la durée de six opérations `.L` immédiates vers un opérande `.L`, en phase « early », ne tombe pas
  au décalage constant de 4 cycles des autres (`tests/dio_ste_logic.cpp`, 679 concordantes attendues sur 685). PC, IR et
  code de faute concordent. Les 55 fautes tardives hors compte sont d'une autre nature : Dio y signale un débordement de
  ligne dans son chronométrage (p142885).
  [Résultats](docs/ATARI_FORUM_MESURES.md#résultats-de-neost-sur-les-tables-de-dio).
- **Latence IACK MFP** · P1 ⏸ matériel · [D] 12 cycles — capturer CLK CPU/MFP, IACK et les
  DTACK puce/CPU sur un vrai ST et un vrai Mega STE, aux trois régimes CPU/cache. Sonde prête
  (`tools/make_mfp_iack_probe.py`, contrôles verts). Le bloc IACK = 12 cycles bus (valeur
  d'Hatari, `includes/m68000.h:192` @ 36a8acf0, `CPU_IACK_CYCLES_MFP_CE`, « TODO value not measured on real STF ») ; le 16 du 2026-08-06 compensait le défaut STOP+4 de Moira. Le
  banc Mega STE (`docs/HATARI_MEGASTE_AUDIT.md`) est à refaire avec 12 ; le résidu
  blitter/IRQ du Mega STE à 16 MHz en dépend (comparaison temporelle exacte ; deux défauts Hatari isolés, 12-24 cycles
  résiduels après corrections expérimentales). → [protocole](docs/MFP_IACK_MEASUREMENT.md)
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

- **Crochets amont à la place de patches locaux** · P3 ⭘ · cœur — remplacer le patch `illegalOpcodeHook` (`Moira.h` +
  `execIllegal`) par une surcharge du délégué amont `handleIllegal(opcode, pc)`, appelé au même point ; y rendre `false`
  pour BKPT (`$4848-$484F`, que l'amont lui passe aussi). Le verrou TAS (`setBusLock`) n'a pas d'équivalent amont et reste
  un patch ; `ciin` est surchargé depuis le 2026-12-04. Chaque bascule passe par la porte (§ 2) et
  `tools/run_moira_runner.sh`. → [analyse](extern/moira/NEOST_VENDOR.md#crochets-amont-à-la-place-de-patches-locaux--analyse-à-lépingle-57a7035f)
- **Sérialisation amont du cœur** · P3 ⭘ · cœur — à décider : faire parler à `StateArchive` le protocole `operator<<` de
  `Moira::serialize(A&)` (retire le patch `Cache::serializeStorage`, suit l'amont sans relecture champ par champ), en
  gardant les contrôles de domaine de NeoST (`ar.check`) et le refus d'une autre version (nouveau format d'état).
  Aujourd'hui NeoST garde son format par champ, et `Cpu68k::coreChecksum()` sert de témoin.
  → [analyse](extern/moira/NEOST_VENDOR.md#sérialisation-amont-du-cœur--analyse-du-2026-11-30)

### Dette de l'adaptateur CPU

- **A33 — vrai parallélisme CPU** · P3 ⭘ — retirer les accès à `g_cur`
  dans `src/core/Cpu68k.cpp` pour l'anneau MIDI en un seul processus.
- **Points chauds du cœur** · P3 ⭘ — remesurer `NeostMoira::sync`, le dispatch
  de l'ordonnanceur et les lectures bus avec le cœur officiel (le profil d'avant la 0.7.0 est archivé dans
  `docs/archive/PERFORMANCE_CAMPAGNE_CALLGRIND.md`, § 6). Une piste mesurable sans risque sémantique : convertir
  l'échéance de broche IRQ (`pinNextDue`, champ de l'état CPU lu par `g_cur->pinNextDue` dans `Cpu68k.cpp`) en horloge
  cœur pour que `sync()` ne fasse plus qu'une comparaison — à valider contre le changement de vitesse Mega STE, qui
  déplace la conversion. Reste du profil 68030 du 2026-12-04
  ([mesures](docs/PERFORMANCE.md#7-le-68030-du-tt-et-du-falcon-2026-12-04)) : l'interpréteur du DSP (un tiers d'EPlay ;
  → « Interpréteur du DSP56001 : coût par instruction »), la PMMU et les caches de Moira (code tiers), `neostUpdateIpl`
  et `NeostMoira::dsack/read32` (adaptateur `Cpu68k.cpp`, chantier du comptage de cycles du 68030) ; voir aussi
  « Ordonnanceur et SCC : points chauds du Falcon ».
- **ST-RAM du Falcon à 68040 : raccourci d'accès** · P3 ⭘ — la ST-RAM du Falcon passe toujours par `busFaultN`,
  `falconDspHost` et `card040Cycle` (cycle de la carte mère, qui compte) avant `Bus::read16` : un raccourci de même forme
  que celui de la RAM rapide y garderait `card040Cycle`. `NeostMoira::dsack` et `willExecute` à chaque accès, et
  `Moira::translate` (code tiers, `extern/moira`, non touché).
  [Raccourci de la RAM rapide et mesures](docs/PERFORMANCE.md#10-neost-workstation--la-ram-rapide-du-68040-2026-12-18)

---

## 10. Falcon030, 68040/68060 et travaux communs TT-Falcon

Le [guide Falcon](docs/FALCON_BRINGUP.md) fixe les configurations et les contrôles
du profil utilisable. Les extensions ci-dessous viennent après la feuille de route TT.

### VIDEL, DSP, Crossbar

- **Horloge vidéo externe : adaptateur 3-in-1 et BlowUP030** · P3 ⭘ — le VIDEL prend son horloge de pixels sur la broche 15 quand `$FF820A` bit 0 est levé ; NeoST n'y voit qu'une absence de signal. Du matériel d'époque y branche un oscillateur : BlowUP030 Hard I (50 MHz) et Hard II (réglable par pas de 0,3 MHz), puis l'adaptateur 3-in-1 de New Beat (40 ou 50 MHz, commutateur RGB/VGA). [E] Manuel anglais de BlowUP030 § 6.2.2 (nb.atari.org/downloads/blowup/BLOWUP_E.PDF) : à 50 MHz en 256 couleurs la mémoire du Falcon n'alimente plus le VIDEL (« frayed image »), et plus de 32 MHz environ est impossible en 256 couleurs et true color. [E] Fil exxosforum t=935 : 1024 × 768 obtenu sous TOS avec le 3-in-1 et BlowUP, refusé par XaAES (« invalid screen-type: 1023 »), accepté par MyAES. À faire : une extension « oscillateur externe » (fréquence au choix), puis la pénurie de bande passante du VIDEL, à trancher sur un vrai Falcon. Logiciel libre de copie pour l'essai : BLOWUP.ZIP (« released by its author and can be copied freely », SHA-256 `c98fc341…cdffe`).
- **Balayage VIDEL** · P3 ⏸ matériel — le modèle est fait ([guide](docs/FALCON_BRINGUP.md#videl), `run_falcon_video.py`).
  Restent les [F] du modèle, à trancher sur un Falcon :
  - retard du pipeline entre compteur et pixel (cas « raster » ; le Cook Book d'Atari place deux rafales de lecture avant le
    DE) ;
  - date du HBL dans la ligne et écart entre l'origine d'une ligne NeoST et le début vrai de la ligne (le latch y tombe) ;
  - ligne du doublé qui porte le DE du Timer B (Enraged donne la même image dans les deux cas) ;
  - doublage retiré après le début d'une trame doublée et HBL des lignes répétées ;
  - avance du compteur pendant le DE ;
  - registres verticaux comparés à la ligne et non à la demi-ligne (VBL datée au début de la ligne NeoST) ;
  - ligne devenue affichée hors de la fenêtre de la trame (comptée par le Timer B, pas dessinée) ;
  - HSS sans effet (synchro non modélisée) ;
  - effacement à l'intérieur de l'affichage par des VBB/VBE fixes (« 124 Beers Later » selon Falcon_MiSTer, non modélisé) ;
  - diviseur après un `$FF8260` écrit avec des timings Falcon chargés ;
  - ce que la broche mono porte en 2, 4 et 8 plans ;
  - retard HDB → DE du mode deux couleurs en VGA (`$0010` : 3 pixels de trop avec le Cook Book) ;
  - le Cook Book et la spécification A5 précédant le VIDEL livré ;
  - l'arrêt du générateur de timings quand l'horloge externe (`$FF820A` bit 0) est choisie sans genlock (NeoST ne rend que
    l'image noire et garde HBL et VBL).
- **DSP56001 et Crossbar** · P2 ◐ — le DSP exécute le code chargé par TOS ; chargeur, flux, SSI, SCI et mode réseau sont
  modélisés et vérifiés sous TOS 4.04 ([guide](docs/FALCON_BRINGUP.md#dsp56001-dans-la-machine), `run_falcon_dsp.py`,
  `run_falcon_sound.py`). Restent :
  - la tranche de 64 unités du rattrapage du DSP ([F]) : juste au banc, non mesurée contre un Falcon ;
  - [SCI du DSP](docs/DSP56001_SCI.md) [F] — relever sur Falcon les six octets de `SCIPROBE.PRG` (RXD, SCLK, RE, STXA). Sur DSP à broches accessibles, mesurer le démarrage synchrone et la phase du compteur après écriture de SCCR.
  - [Port hôte du DSP : INIT avec TREQ et RREQ en DMA, lectures pendant RESET](docs/DSP56001_HI.md#points-restant-à-mesurer) — deux mesures à faire sur le fer :
    - [F] TREQ et RREQ ensemble en DMA sont explicitement illégaux. NeoST vide les deux voies sur INIT. À vérifier sur DSP isolé avec les deux files pleines, en relevant ISR et HSR avant et après l’écriture. Cette combinaison est exclue du décompte des 13 cas valides de `testHostControl` (`tests/dsp56001_logic.cpp`).
    - [F] Pendant RESET maintenu, le 68030 lit les valeurs de reset dans NeoST. Pour vérifier ce que fournit le bus, relever DSPDS, DSACK, les données et la direction des accès à ISR et IVR après plusieurs motifs sur le bus. Les [captures disponibles](docs/SILICIUM_MESURES.md#port-hôte-du-falcon) ne permettent pas cette attribution.
    - Sonde à photographier sur un Falcon : `HIPROBE.PRG` (`python3 tools/make_falcon_sci_probe.py --host`), recette dans [Sonde du port hôte](docs/DSP56001_HI.md#sonde-du-port-hôte).
  - attentes du DSP : accord sur huit coûts élémentaires ([A] Falcon030 d’Anima, [DSPPROBE](docs/ATARI_FORUM_MESURES.md#dsp56001-et-ssi)). La sonde de NeoST contourne le chargeur : rejouer le démarrage et le transfert complet séparément, en relevant BCR dès la première instruction après transfert par le port hôte.
  - les [F] de la sonde du PSG (passe-haut de 20 Hz ; [B] 17 Hz au plus d'après C133/C139, schéma rév. L f. 9 ; moyenne pour filtre du codec) et de l'échelle du gain de l'ADC : un relevé sur un Falcon les trancherait ;
  - SSI ([guide](docs/FALCON_BRINGUP.md#dsp56001-dans-la-machine)) : relever SC0/SRD/STD sur un Falcon pour trancher [F] la date de prise en compte de RE en handshake DMA → DSP (`dsp.ssi_re_cleared_mid_word`), RE posé en cours de mot (`dsp.ssi_re_set_mid_word`, nécessaire à Chaos A.D.), le mode à la demande sous la synchro de la matrice (`dsp.ssi_on_demand_no_data`) et les accès intercalés pendant l'effacement de ROE/TUE (`dsp.ssi_clear_sequence_interrupted`).
  - horloge interne du SSI : mesurer [F] la phase du premier mot, le comportement de SCKD = 1 sous la matrice branchée (`dsp.ssi_clock_contention`) et la réception asynchrone (`dsp.ssi_internal_rx_async`). Aucun titre du corpus ne pose SCKD et le connecteur DSP reste à éprouver avec un appareil.
  - confirmer sur Falcon réel le premier créneau gauche de Hmmm et Lockup ; rejouer Willie's Adventure, à l'origine de la rustine Hatari de 2009, quand le média sera disponible.
- **Cadence du handshake DMA → DSP** · P3 ⭘ — NeoST livre un mot par créneau de la trame
  continue (deux par trame en stéréo) ; le fer en livre un toutes les 18 périodes du bit
  ([B] Toolkit Hardware.29, horloge gatée), soit environ sept par trame. Lockup, qui décode
  sa musique à mesure (un mot par demande), ne les départage pas ; un relevé de XO_CLK
  pendant une lecture en handshake fixerait l'intervalle réel, et l'instant où la liaison
  reprend son retard de deux bits (premier mot absorbé, [F], `Crossbar::slotDmaPlay` ; depuis le
  2026-12-05, chaque lecture qui démarre sur la liaison établie recommence comme la première,
  `Crossbar::startPlay`, [F] : aucun logiciel connu n'enchaîne deux lectures en handshake à 32 MHz).
- **Écriture de palette en cours de ligne sur Falcon : à confirmer** · P3 ⏸ matériel · [F] — NeoST colore le pixel qui sort à l'instant de
  l'écriture, 19 pixels après DE en 256 couleurs et 1 en couleurs directes ([A] [relevé](docs/ATARI_FORUM_MESURES.md#fronts-du-videl-en-rgb)). Que
  l'écriture agisse sur ce pixel même est déduit ; une ligne à la géométrie propre (LWD ou HHT changé en cours de trame) garde sa fin.
  Tranché par un raster vertical filmé ou capturé.
- **Démos Falcon et TT : titres restants du corpus** · P2 ⏸ matériel · [F → A] — mesurer la
  hauteur du premier plasma de Chaos A.D. sur un Falcon030 RGB. Capturer le champ entier
  avec les deux cadres et consigner le mode vidéo et le chemin de capture.
  [Corpus et verdicts](docs/CASE_STUDIES.md#démos-falcon-et-tt--verdicts-titre-par-titre)
- **Electric Night : une image toutes les trois trames, deux sous Hatari** · non tranché — Falcon030 16 MHz, 4 Mio, RGB,
  `etos512us.img`, disque GEMDOS hôte, `--auto 'C:\ELECTRIC.PRG'`. Electric Night (Dune 2016) compose une image toutes
  les trois trames sous NeoST (200 changements d'image sur 600 trames aux remerciements, 100 sur 300 dans les scènes 3D),
  toutes les deux sous Hatari `36a8acf0`. Écart hors du correctif de la VBL du VIDEL. Non tranché : vitesse du 68030 ou
  du DSP de l'un ou de l'autre ; tranché par le nombre d'images par seconde mesuré sur un Falcon.
  [Étude](docs/CASE_STUDIES.md#sonolumineszenz-et-electric-night--vbl-du-videl-datée-de-vss-2026-12-09-précisé-le-2026-12-30).
- **Essai DMA2DSP de f030test dans NeoST** · à classer — [B] Atari, ECO 1643 (1993, f. 1–3, `7933d9e1…`) ajoute au
  disque d’usine C303237 rév. E les deux fichiers DMA2DSP : test lancé par F8, bande verte de gauche à droite, bordure
  rouge en cas d’erreur. [C] La lecture statique du PRG (1 692 octets, `4b8fb44eecfb…`) montre qu’il écrit `$0400` à
  `$FF8240` si le troisième long reçu du DSP est non nul. Lancer le test dans NeoST, comparer le flux reçu et l’écriture
  palette. Aucun résultat d’exécution n’existe encore.
  [Lecture du programme](docs/BUS_FALCON_MESURES.md#test-de-réception-du-son-par-le-dsp)
- **Fiches Falcon** · P3 ⏸ source — compléter la carte des registres du VIDEL et les sources sur le Crossbar (ATA-1, ATA-2, ATA-3 et fiche DS12887 épinglés). Les documents déjà archivés sont listés dans `tools/setup_silicon_refs.sh`.
- **Interface vidéo commune** · P2 ⭘ — découpler les frontends de `Shifter&` lorsqu’un mode TT exige une information que l’interface actuelle ne fournit pas. [Hypothèses ST](docs/HYPOTHESES_ST.md)

### Bus, cadences et 68030

- **Partage de la ST-RAM du Falcon : restes** · P3 ⏸ matériel · [F → A] — la vidéo et le rafraîchissement suivent depuis le
  2026-12-28 la [loi du retard](docs/BUS_FALCON_MESURES.md#loi-du-retard) relevée sur un Falcon ([A]). Restent : la gigue du
  rafraîchissement hors vidéo ([A] [les retards de plus de trois horloges suivent VLD en VGA](docs/BUS_FALCON_MESURES.md#rafraîchissement-après-un-chargement-vidéo)),
  la phase des pages de 4 Kio ([essai](docs/BUS_FALCON_MESURES.md#essai-discriminant-sur-la-base-vidéo))
  et le délai variable entre VREQ et RAS. [A] L’[avance de la première demande](docs/BUS_FALCON_MESURES.md#dates-de-vreq-par-rapport-à-ras0-et-à-de)
  sur DE est mesurée en RGB, VGA et monochrome. Pour dater son service, relever ensemble DE, VREQ, VLD, RAS, CPUCLK et AS.
- **Cycles de bus du 68030 sur le Falcon et le TT** · P2 ◐ · [F → A/B] — [A] Sur Falcon, [minimum de quatre horloges au VIDEL](docs/BUS_FALCON_MESURES.md#acquittement-des-registres-du-videl) et [espacement de DSACK0 sur un long](docs/BUS_FALCON_MESURES.md#chemin-du-dsp-et-horloges). Les E/S viennent de la [netlist du COMBEL](docs/COMBEL_NETLIST.md) ([D]) ; reste à dater le premier acquittement du port DSP. Lockup fournit un flux graphique pour relever HEN, DSACK0 et les données du port à la suite du correctif de prélecture HTDE. Sur TT, dater les rafales TT-RAM (U111/U112), la ROM, les E/S et les tranches ST-RAM hors affichage. Mesurer aussi l’attente MFP et PSG, estimée à 500 ns, et la phase de l’horloge E de l’ACIA. Confronter les boucles au matériel ou aux équations des GAL et préserver le calage d’Entracte. [Banc](tools/run_bus030_bench.py)
- **68030 : durée réelle des multiplications et divisions** · P3 ⭘ · [F] — les autres familles, MUL.L et DIV suivent le tableau du manuel depuis le 2026-12-27 ([noyau](extern/moira/NEOST_VENDOR.md)), mais il ne donne là que des maxima (§ 11.6.8, renvoi « + »). MUL.W vaut 27 horloges, entre les 28 du manuel et les 26 d'un Falcon de série pour MULU #2 ([A] rapporté, NemBench 2.1). Tranché par une boucle de MULU, MULS, DIVU et DIVS à opérandes choisis, chronométrée sur un Falcon. Pour CAS2, CHK2 et les exceptions de CHK, mesurer aussi les durées réelles selon les opérandes, le manuel ne donnant que les maxima (§ 11.6.16).
- **CoreMark du Falcon** · P2 ◐ · [A] rapporté — il manque 3,5 à 5 % à 8 et 16 MHz dans les modes à plans (« 4 à 5 % »
  dans l'ancien résumé de `docs/PERFORMANCE.md`), 1 % en True Color
  ([mesures](docs/PERFORMANCE.md#recouvrement-des-instructions-du-68030)). L'écart est du côté du 68030, pas du bus. Pistes [F] : MULS.W
  à 27 horloges, recouvrement des lectures. Le moniteur des deux relevés est déduit ; leurs auteurs le trancheraient.
- **Enraged : scène 3D 6 % trop lente** · P3 ⭘ · [F] — 53,1 trames NeoST pour une seconde de la [vidéo d’un Falcon](https://www.youtube.com/watch?v=Jes9K8n7sYs), au lieu de 50. La scène calcule en
  roue libre, sans attendre la VBL ; MULS.W y pèse 23 % du temps, MOVEM 20 %. Même sens que l’écart de « CoreMark du Falcon », ci-dessus.
- **Écart CoreMark du TT en ST-RAM** · P2 ◐ — [A] CoreMark « TT, ran from ST-RAM » 8,70, NeoST 10,554 sous EmuTOS (+21,3 %) et 8,449 sous TOS 3.06 UK avec le lanceur officiel (−2,9 %) ; [A] NemBench, TT de dexterslab, lp, Moulinaie et Cyprian : ST-RAM 7,867 Mo/s en lecture et en écriture. Le banc NemBench donne 7,876 Mo/s en lecture et en écriture et 3,947 en copie, à 0,12 % près du fer. Mesure à poursuivre : relever sur un TT les scores et CRC des [sondes de pile et de données](docs/PERFORMANCE.md#coremark-tt--influence-de-la-pile-et-des-données) sous TOS 3.06 UK, avec la même ROM et les mêmes caches (NeoST y varie selon le placement de la pile et des données, tableau au même endroit). Débit ST-RAM du TT selon le mode vidéo : [A] Cyprian publie 7,867 MByte/s dans les deux modes 320 × 200 à 16 couleurs et 320 × 480 à 256 couleurs ([relevé](docs/ATARI_FORUM_MESURES.md#débit-st-ram-du-tt-sous-nembench)). Comparer les modes avec la même version de NemBench, en fixant le cache et le placement mémoire. Le banc du projet emploie la 2.1, l’archive de Douglas Little la 2.2.
- **Cadences du TT et du Falcon : écarts restants à GEMBench 6** · P3 ◐ · [F] — écarts connus dans `KNOWN` de
  `tools/run_gembench.py` ; tableaux essai par essai : [Falcon](docs/FALCON_BRINGUP.md#gembench-6),
  [TT](docs/TT_BRINGUP.md#cycles-de-bus-du-68030). À revoir : la queue des écritures de Blitting sur TT avec cache (−3,7 %
  avant le recouvrement des instructions, −15,0 % dans `KNOWN`). Pistes : recouvrement de la prélecture du 68030 par
  l'exécution, chronogramme du MCU et équations de U111/U112. Coprocesseur du TT : les deux relevés d'exxos supposent l'un
  un 68882 à 16 MHz (W101), l'autre un 68881 à 32 MHz ; à confirmer auprès d'exxos.
- **ACIA clavier du Falcon : horloge retenue (TOK, KHZ500W)** · P3 ⭘ — [B] schéma rév. L f. 3 et f. 4 : l'ACIA clavier U52 reçoit KHZ500W (broche 163 du COMBEL), distincte de KHZ500 de l'ACIA MIDI ; le COMBEL reçoit TOK (broche 150, net KROK du connecteur clavier) et TXD. [B] Service Guide § 2.1.5.10 : « Keyboard transmit OK holds a transmitted character to keyboard until TOK turns HI ». Non modélisé : NeoST cadence les deux ACIA à 500 kHz sans retenue. La porte est connue : l'horloge s'arrête quand TOK et TXD sont à 0 ([D] [netlist](docs/COMBEL_NETLIST.md#horloge-du-clavier)). Reste le sens de KTOK/KROK au connecteur J18.
- **COMBEL : phase de CLK4 et d'ECLK à la mise sous tension** · P3 ⏸ matériel *(priorité proposée)* — la [netlist du COMBEL](docs/COMBEL_NETLIST.md) ne donne pas la phase de CLK4 et d'ECLK face au processeur, à la mise sous tension. Reste ouvert.
- **Câblage d'entrées Falcon restant** · P3 ◐ — GPIP1 vaut l'ACK de l'imprimante ([B] schéma rév. A feuille 2, IO1 sur PRTACK), au repos haut faute de modèle d'imprimante. Le blitter a son item au § 3.3.

### Stockage, systèmes et accélérateurs (68040, CT60)

- **Falcon à 68040 générique : restes** · P3 ◐ — le profil démarre EmuTOS 512k et passe son banc ([guide](docs/FALCON_BRINGUP.md#falcon-à-68040-générique), `run_falcon040.py`). Restent :
  - ⏸ décision de l’auteur (2026-12-12 : ne pas toucher à Moira) — caches du 68040 absents (cohérence parfaite, [F]) : un défaut de CPUSH avant DMA ou de CINV après du code modifié ne se voit pas ; tranché par un cache 040 émulé (Moira amont ou patch). Test de régression prêt : l'ataboot Debian NON corrigé (sans `cpusha bc`, `linux/src/ataboot/patch_ataboot.py`) devra alors échouer à démarrer Linux sur `falcon040`, le corrigé passer ;
  - durées de la « carte » ([F], sonde `cpu.card040.motherboard_cycle`) et 68040 non cycle-exact (table du 68020) ;
  - trame d'access error : bits CP/CU jamais posés (CT l'est depuis Moira `8668f3d8` pour une trace en attente), continuation MOVEM (bit CM) non modélisée (un 3ᵉ défaut d'écriture relance l'instruction), erreur de bus physique sur une écriture encore relancée, format `$4` de la F-line du 68LC040, vecteur 55 absent. Le PC d'une faute d'écriture (instruction suivante) et l'accès à cheval sur deux pages (bit MA) sont faits depuis le 2026-12-09 (`extern/moira/NEOST_VENDOR.md`) ;
  - ajouter les vues du 68040 au débogueur (registres MMU et ATC), les réglages CPU et fréquence à la page Machine du GUI, puis exposer le profil dans libretro et sur Android (la barre d'outils et la page web le proposent depuis le 2026-12-09, modèle « Falcon 040 ») ;
  - étendre le banc du cœur avec RandomUAE en mode 68040 et ajouter un programme flottant sous FPSP040 qui vérifie la reprise après une instruction émulée par le logiciel.
- **Falcon à 68060 : socle Moira puis CT60/CT63** · P3 ⏸ cœur — reprendre les étapes de l'étude r9 dans cet ordre.
  [Sources, schémas, chronogrammes et contrôles SPD](docs/CT60_SOURCES.md). Identifier les
  versions ABE et SDR sur la machine de référence avant de régler le délai de TEA.
  1. Implémenter et valider dans Moira le modèle 68060, ses trames, sa MMU et son FPU, avec les tests Motorola et les tests différentiels disponibles.
  2. Démarrer EmuTOS 512 Kio sur un Falcon générique avec `060sp.prg` et vérifier la reprise d'état.
  3. Modéliser la carte CT60/CT63 selon le guide de Czuba [B] : plan mémoire, flash, SPD et bascule 030/060 ; vérifier le démarrage du CT60 TOS, puis dater les accès à la carte mère sur une carte réelle [F]. Cible demandée par l'auteur (2026-12-12) : une vraie CT60/CT63, avec ses registres, son horloge réglable, sa NVRAM et sa SDRAM, à la place du « Falcon + 68040 générique ». Dépend de l'étape 1, donc de Moira.
  - Protocole de lecture des sondes de température de la CT60e : à retrouver. Seule pièce locale :
    la capture de l’utilitaire de JIL, qui documente l’affichage des sondes
    (`extern/datasheets/ct60/complements/CT60e-JIL/`, [CT60e et variantes du logiciel](docs/CT60_SOURCES.md#ct60e-et-variantes-du-logiciel)).
- **Afterburner040** · P3 ⏸ source — obtenir un manuel, un schéma ou un relevé de carte pour établir le plan FastRAM, les registres et l'arbitrage du bus. Les pilotes `AB40_*.PRG` peuvent préciser le contrat logiciel [C].
- **Stockage Falcon** · P2 ◐ — l'IDE est fait ([guide](docs/FALCON_BRINGUP.md#disque-ide), `run_falcon_ide.py`). Restent :
  - audio CD SCSI : vérifier sur un lecteur la durée de la phase de commande avec `Immed=0` ([F], `CdRom.cpp`), puis couvrir le résultat dans `run_cdrom.py`.
  - CD-ROM ATAPI, limite de transfert de un octet ([dix contrôles des pages de mode](docs/CDROM_MODE_PAGES.md), passe 10) : pour deux octets demandés, l’arrondi de la limite donne zéro et NeoST applique ABRT avant tout DRQ de données. Ce refus est une déduction des deux règles ([B] SFF-8020i rév. 2.6 § 5.4 p. 22–23 et ATA/ATAPI-4 T13/1153D rév. 18 § 8.21.4 p. 119) ; le pilote enfreint la contrainte de parité. Il reste à comparer ce cas à un lecteur PIO en observant Status, Error, DRQ et INTRQ.
  - CD-ROM, READ CD et formes XA ([dix contrôles des pages de mode](docs/CDROM_MODE_PAGES.md#lecture-de-secteurs)) : NeoST traite MODE2/2336 et MODE2/2352 comme des secteurs sans forme ; une demande explicite XA forme 1 ou 2 échoue donc sans livrer 2 336 octets. La détection des formes XA reste ouverte. Il faudrait comparer les réponses d’un lecteur sur des secteurs sans forme et des secteurs XA de chaque forme identifiés indépendamment, y compris sur une même piste.
  - les valeurs [F] : délais de BSY hors du reset matériel d'un maître seul (450 ms, [B] ATA-1), rotation du disque et attente d'un esclave, bus flottant sans disque (Hatari lit 00h aux registres et $FF à l'octet pair, ce qui retarde de 3 s le démarrage d'EmuTOS : [guide](docs/FALCON_BRINGUP.md#emutos-512-kio--paquets-et-durée-du-démarrage)). Une capture DIOR-/INTRQ sur un Falcon les trancherait. Le SCSI a son propre item ;
  - lecteur de CD-ROM ([guide](docs/FALCON_BRINGUP.md#lecteur-de-cd-rom)) : temps d'accès et débit d'un vrai lecteur ([F],
    réponse immédiate), aucun pilote ATAPI libre essayé sur l'IDE (ExtenDOS est commercial) ;
  - audio CD ([guide](docs/FALCON_BRINGUP.md#audio-cd)) : niveaux [F] (pleine échelle du CD en sortie ligne et à la prise
    micro, formule VMAX du Toolkit illisible), intervalle entre sessions [F] (Livre Orange non archivé), EDC/ECC d'une image
    de 2 048 octets non recalculé pour READ CD, sous-canal brut P-W non servi, READ CD au LBA FFFF FFFFh (position de la
    lecture audio, MMC § 5.1.8) refusé ;
  - entrée « Audio In » du Falcon, mêlée au PSG avant le codec ([B] Service Guide § 2.2.2.1) : modélisée sur option
    (`--cd-audio audioin`, `cd_audio=audioin` de `neost.cfg` et du GUI, `--falcon-audio-in` ; jugée par `run_cdrom.py` et
    `run_falcon_sound.py`) mais le schéma rév. A ne lui donne aucune broche (la broche 9 de la prise vidéo y est une
    sortie) : `line` reste le défaut, tranché par le schéma d'une carte de série ;
  - une feuille `.cue` dont l'INDEX 00 est dans le fichier précédent (EAC, « gaps appended ») est refusée ; aucun logiciel
    Atari réel de lecture audio essayé.
- **SCSI du Falcon** · P2 ◐ — le 5380 répond par le DMA ST ([guide](docs/FALCON_BRINGUP.md#disque-scsi), `run_falcon_scsi.py`). Restent :
  - les valeurs [F] : débit de 2 Mo/s (plafond du Service Guide), rafales du SDMA, adresse de fin +16 reprise de Hatari ; niveau de DISKCHNG et MDET1/2 dans `$FF860F` : voir « DMA du Falcon : broches et retenue » (§ 3.5) ;
- **Systèmes réels sur TT et Falcon : restes** · P2 ◐ — HDDRIVER démo, FreeMiNT et NetBSD 11.1 tournent
  ([guide TT](docs/TT_BRINGUP.md#systèmes-et-pilotes-réels),
  [guide Falcon](docs/FALCON_BRINGUP.md#systèmes-et-pilotes-réels), `tools/run_os_judges.py`). Restent :
  - NetBSD sur Falcon charge son ramdisk à un secteur par tour de disquette, et le TT en perd un sur douze (le pilote
    relance READ SECTOR 1,29 ms après l'IRQ au Falcon, 0,54 ms au TT, contre 0,9 ms entre deux secteurs au format de TOS ;
    cause instruite le 2026-12-05, [guide Falcon](docs/FALCON_BRINGUP.md#systèmes-et-pilotes-réels) ; tranché par le temps
    de chargement sur un vrai Falcon avec une disquette formatée par TOS) ;
  - NetBSD sur TT, lecture de disquette ralentie (2026-12-30) : le ramdisk de sysinst se lit en ~119 s, contre ~80 le 5
    décembre (`tools/run_os_judges.py --only netbsd-tt`, même durée sur `2ba22bebc`). Trouver le commit, puis le juger sur
    les cycles d'un vrai TT ;
  - NetBSD sur Falcon sonde 27 s l'esclave IDE absent ([F], Hatari 18,5 s) ;
  - le juge NetBSD du TT tape à dates fixes (marges d'au moins 300 trames depuis le 2026-12-05, 1 000 après la lecture du
    ramdisk) : il ne sait pas reconnaître une invite (texte dessiné en pixels, tampon des messages du noyau hors de la
    ST-RAM) ;
  - AHDI, ICD et CBHD à essayer ; SysInfo et les tests FPU/PMMU de la scène non essayés.
- **Lecteur B branché par défaut sur TT** · P3 ⏸ décision — un TT livré n'a qu'un lecteur interne ([B] Field Service Manual C302483-001 § 1.3 : prise externe pour un second). NeoST en branche deux ; NetBSD 11.1 panique alors dans `fddone()` (défaut de NetBSD, `--drive-b off` le contourne). Faut-il un seul lecteur par défaut sur TT ?
- **TT030 et Falcon030 hors du bureau : essais réels** · P3 ⭘ — proposés depuis le 2026-12-04 par l'APK, la page web, la borne et tous les paquets, avec l'EmuTOS 512 Kio ([guide](docs/FALCON_BRINGUP.md#options-et-réglages-par-frontend-headless-gui-libretro-android-web)). Restent :
  - Web : mesurer l'empreinte mémoire à la sauvegarde et à la reprise au plafond actuel de 256 Mio dans `check_web_jspi.mjs`, puis vérifier le refus d'une allocation au-delà du budget. Toute hausse du plafond dépend de ces résultats.
  - la cadence sur un appareil Android réel, un Pi et sous Windows, où TT et Falcon n'ont jamais été lancés
    ([coût du 68030 et points chauds](docs/PERFORMANCE.md#7-le-68030-du-tt-et-du-falcon-2026-12-04)) ;
  - Sonolumineszenz sur le MacBook Air M1 8 Gio : comparer une passe GUI au repos et une sous charge hôte de 8 à 11. Relever les trames longues et les interruptions audio avec le même binaire. [Parcours et mesures précédentes](docs/archive/PERFORMANCE_SONOLUMINESZENZ_2026-12.md) · [recette](docs/PERFORMANCE.md#8-dsp56001--coût-hôte-du-rattrapage-et-de-linterpréteur-sonolumineszenz-2026-12-10).
  - disque dur (SCSI 0 du TT, IDE maître du Falcon), CD-ROM (SCSI ID 6) et TT-RAM : sur Android, pages DRIVES et réglage ROM
    à jouer sur un appareil réel (l'APK de ce poste, JDK 17, n'a tourné que sur l'émulateur : `packaging/android/README.md`,
    recette du 2026-12-19) ; sur la page web, un pilote réel et une image de disque dur formatée (le scénario `drives` de
    `check_web_jspi.mjs` passe sans eux ; TT-RAM plafonnée à 256 Mio tant qu'un état sauvegardé n'y a pas été mesuré
    au-delà, 1 024 Mio sur Android comme le GUI).
- **Jeux Falcon de référence** · P2 ⏸ média — à jouer pour éprouver le profil, dans l'ordre où DSP,
  VIDEL et stockage avancent : Llamazap, Zero-5 (édition STE, annoncée compatible Falcon), Robinson's
  Requiem (édition CD-ROM Falcon), Gravon et Running. Hors jeu : Cubase Audio
  Falcon (DSP, audio). Médias fournis par l'auteur, jamais téléchargés. Liste [E] :
  <https://www.spritefountain.com/atari-falcon-computer-arrived-too-late/>.
- **Suite AERA de yaary.music** · P2 ⏸ Falcon — <https://yaary.music/software/atari-st/>.
  Dix programmes GEM en C, sous GPL v2 : EWeb, EMail, ECal, EContact, EFTP, EPDF, EPlay,
  EHypView, EUpdate, ClaudeST. Sur Falcon, EWeb fait son TLS 1.2 et ses JPEG **sur le DSP**,
  et EPlay y décode le MP3 : de vrais juges du DSP56001. Sur ST, ils passent par AERA-Gateway.
