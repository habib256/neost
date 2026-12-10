# Sources de test grade A — son et entrées-sorties (YM2149, son DMA/LMC1992, MFP, ACIA/IKBD, FDC, RTC, SCC, cartouche de diagnostic)

Recherche du 2026-12-10. Échelle NeoST : A = mesuré sur machine réelle ; B = document primaire ;
C = désassemblage de ROM ; D = autre émulateur ou RTL ; E = affirmé sans source ; F = inconnu.
Statut vis-à-vis de NeoST vérifié par `grep` dans `docs/TEST_SOFTWARE.md`, `docs/REFERENCE_LADDER.md`,
`docs/MFP_IACK_MEASUREMENT.md`, `TODO.md`, `docs/CASE_STUDIES.md`, `src/core/YM2149.cpp`,
`tools/run_hwtst_loop.py`. Hatari lu en local : `extern/hatari` @ `36a8acf0` (2026-11-24).
atari-forum.com est derrière Cloudflare : lu avec `scrapling extract fetch --solve-cloudflare`
(curl et WebFetch échouent, web.archive.org refusé par WebFetch).

Constat d'ensemble : **aucune source trouvée n'atteint la qualité des tests BLiTTER de Cyprian**
(programme publié, licence confirmée, captures du fer). Ce qui existe : des **tables mesurées**
(YM2149), des **relevés multi-machines d'un programme de forum** (HWTST, déjà exploité), des
**constats de mesure isolés dans les commentaires d'Hatari** (protocole non publié), et des
**formats de préservation** (STX) dont le contenu est de l'A mais presque toujours commercial.

## 1. YM2149 : tables de volume mesurées, enregistrements, licences

### Takeaway
Deux jeux de mesures sur un vrai ST existent : la table mono-voie de gwEm (Mega ST, oscilloscope,
2004, **nouvelle** pour NeoST, sans licence) et la table 16×16×16 des trois voies mélangées de
Paulo Simoes (2012, **déjà intégrée** par Hatari, GPL v2, protocole jamais publié). Les tables de MAME
viennent de mesures de puce nue (AY8910, et YM2149 calibré par moindres carrés sur des mesures de
fpgaarcade.com), pas du circuit du ST : grade D pour NeoST. Aucun enregistrement WAV de référence
d'un vrai ST, avec licence, n'a été trouvé.

### Cited Findings
- **gwEm (Gareth Morris), « YM volume », Alive 9, novembre 2004** — mesure sur ST réel, voie seule.
  Passage de provenance : « These values were measured on my Atari Mega2 ST and a Tektronic digital
  oscilloscope », « taking into account the noise floor of the YM and normalising to $F = 1 ». But
  déclaré : « to send to the authors of STEem for a more accurate emulator » et pour un convertisseur
  8→4 bits de digidrums. Table normalisée : $0 .000, $1 .005, $2 .008, $3 .012, $4 .018, $5 .024,
  $6 .036, $7 .048, $8 .069, $9 .095, $A .139, $B .191, $C .287, $D .407, $E .648, $F 1.00. Pas de
  mélange 3 voies ; les valeurs Falcon « diffèrent légèrement » (par courriel, non publiées). **Aucune
  mention de licence.** — [Alive 9, ymvolum](https://alive.atari.org/alive9/ymvolum.php)
  → Grade **A** (machine nommée : Mega ST 2 ; instrument nommé ; protocole sommaire). Statut NeoST :
  **nouveau** (aucune occurrence de gwEm/Alive dans les docs ; `YM2149.cpp` n'utilise que la table
  Simoes). Jugement headless : extraire de `YM2149::dacTable()` la colonne A=niveau fixe, B=C=0,
  soustraire le plancher, normaliser à $F et comparer aux 16 valeurs (tolérance à fixer, 2 chiffres
  significatifs publiés).
- **Paulo Simoes (ljbk), table 16×16×16 des trois voies** — en-tête du fichier d'Hatari : « Data
  measured by Paulo Simoes. Copyright 2012 Paulo Simoes. » ; `sound.c` : « Table of unsigned 4 bit D/A
  output level for 3 channels as measured on a real ST ». Commit d'introduction `ecaeff6b`
  (2012-11-10, N. Pomarède) : « This table was measured by Paulo Simoes on a real ST, and converted to
  Hatari's format by David Savinkoff ». Le commit `c86b0fdd` (2011-12-22) parle déjà d'une méthode
  « table » « based on many measures on a real STF ». — `extern/hatari/src/includes/ym2149_fixed_vol.h`
  et `src/sound.c:195-212` @ `36a8acf0` (Hatari, GPL v2) ; dépôt amont
  [hatari/hatari](https://github.com/hatari/hatari)
  → Grade **A déclaré** (machine « real ST »/« real STF », instrument et protocole non publiés), **transmis
  par D**. Statut NeoST : **déjà intégré** (`src/core/YM2149.cpp:94-107`, vendorisé, cité `[D]`).
  Licence : GPL v2 (copie dans Hatari). Le fil d'origine sur atari-forum n'a pas été retrouvé.
- **ljbk = Paulo Simoes** : il signe « Paulo. » ses messages sous le pseudo ljbk (Estoril, Portugal)
  dans le fil Hatari des constantes matérielles — [atari-forum t=24853](https://www.atari-forum.com/viewtopic.php?p=230837).
  Même auteur que le hardscroll LO/MED/LO déjà cité par NeoST (`docs/REFERENCE_LADDER.md:126`).
- **MAME `ay8910.cpp`** (licence `BSD-3-Clause`, copyright-holders Couriersud ; master
  `6d5e17d48cd3ff234f94822c7c5634b11ef09187` lu le 2026-12-10) :
  - « Measurements from fpgaarcade.com where used to calibrate channel mixing for the YM2149. This
    was done using a least square approach using a fixed RL of 1K Ohm. » → `ym2149_param` (16 résistances
    73770…251 Ω) et `ym2149_param_env` (32 pas).
  - Couriersud, juillet 2014 : AY8910 nu piloté par Arduino, « I measured the output voltages using a
    Extech 520 », sortie B chargée par RD = 983 Ω, 9,83 kΩ, 99,5 kΩ, 1,001 MΩ, ouvert ; « A YM2149 is now
    on it's way » (pas de mesure YM publiée dans le fichier).
  - Mesures AY de Matthew Westcott (déc. 2001, ZX Spectrum, voie C, 16 tensions 1,147…2,58 V) : « I'm
    placing them in the public domain ».
  — [MAME ay8910.cpp](https://github.com/mamedev/mame/blob/master/src/devices/sound/ay8910.cpp)
  → Pour NeoST : grade **D** (modèle ajusté d'émulateur) ; les relevés bruts sont de l'**A sur puce nue
  AY**, pas sur YM2149 ni sur le mélangeur résistif du ST. Statut : **nouveau**, intérêt faible.
- **Mesures de Nicolas Pomarède sur un STF, consignées dans Hatari** (A déclaré, protocole non publié) :
  période nulle = période 1 (« As measured on a real YM2149 », `sound.c:1046`), lectures de
  `$FF8801/02/03` = `$FF` « tested on STF » (`psg.c:36-58`, 2008-12-21) ; bruit LFSR 17 étages
  « As measured by David Savinkoff » (`sound.c:960-966`, commit `df043d53` 2012-09-22) ; commit
  `fb406cf0` (2017-06-16) : « Some undocumented cases where also measured on real STF ». — `extern/hatari`
  @ `36a8acf0`. Statut NeoST : **partiellement intégré** — période nulle déjà gradée `[A]` par le message
  atari-forum t=31610 (`YM2149.cpp:213-215`) ; LFSR gardé en `[D]`.
- Fiche primaire déjà en local : `YM2149_199209.pdf` (`docs/REFERENCE_LADDER.md:82`) — grade B.

### Inferences
- La table gwEm est le seul relevé ST **publié avec machine et instrument** ; elle ne couvre qu'une voie
  et est normalisée, donc elle juge la **forme** de la loi de volume, pas le mélange. Elle permettrait
  de vérifier que l'interpolation 16³→32³ de la table Simoes reste cohérente avec un second ST
  indépendant (un écart systématique serait un écart entre machines, pas forcément un bug).
- Le grade de la table Simoes pourrait passer de `[D]` à « A déclaré, tiers, protocole non publié »
  selon la règle de `REFERENCE_LADDER.md:162-163` (« compte en `hardware` s'il nomme sa machine ») —
  mais elle ne nomme qu'« un vrai ST/STF » : rester prudent.
- MAME n'apporte rien d'exploitable sur le ST : son modèle suppose RL = 1 kΩ, pas le câblage ST.

### Gaps
- Fil d'origine de la table Simoes (2011-2012) introuvable par moteur de recherche ; protocole, machine
  exacte et instrument inconnus. À chercher sur la liste hatari-devel (archives mail.gna.org / Hatari
  sur framagit) ou sur atari-forum par la recherche interne.
- Aucun enregistrement WAV/oscillogramme d'un vrai ST publié avec licence (bruit, enveloppes, sons
  « SID », digidrums) n'a été trouvé. Le crate Rust `ym2149` prétend coller à « la référence ST » sans
  citer de source ([docs.rs ym2149 constants.rs](https://docs.rs/crate/ym2149/latest/source/src/constants.rs)) :
  à ne pas utiliser.
- Les valeurs Falcon de gwEm n'ont jamais été publiées.

## 2. Son DMA STE et Microwire/LMC1992

### Takeaway
Pas de programme de test publié avec résultats matériels pour le LMC1992. Le seul relevé chiffré de
machine réelle est la **fréquence DMA à 50 kHz** mesurée par HWTST (50067-50068 Hz sur Mega STE et 1040
STE, 49172 Hz sur Falcon), **nouvelle** pour NeoST (le banc `run_hwtst_loop.py` n'en exploite que
l'horloge CPU/MFP). Le reste : constats d'Hatari « verified on real STE » et une note qualitative sur le
rapport PSG/DMA du mélangeur STE.

### Cited Findings
- **HWTST (ljbk), valeurs SOUND DMA** : Cyprian, 7 mai 2013 — « Mega STE first pass: … SOUND DMA: 50067 »,
  « second pass: … SOUND DMA: 50068 », « 1040STE: … MFP_VBL CLOCK: 8020894 … SOUND DMA: 50067 » —
  [atari-forum t=24853 p.2](https://www.atari-forum.com/viewtopic.php?p=230837) ; DarkLord, Falcon
  (TOS 4.04, carte modifiée, 95 MHz) : « SOUND DMA: 49172 », commentaire de ljbk : « Sound DMA speed is
  below STE DMA speed: that is correct » — [atari-forum t=24862](https://www.atari-forum.com/viewtopic.php?t=24862).
  Méthode (ljbk, 2 avril 2013) : « It tries to measure the CPU clock rate using the MFP clock as reference
  via 2 methods. … If your machine has a Sound DMA, like the STE one, its speed will also be measured. »
  → Grade **A** (tiers, machines nommées). Statut NeoST : **partiel** — `tools/run_hwtst_loop.py:3-31` et
  `REFERENCE_LADDER.md:29` exploitent le fil pour le quartz CPU/MFP (Mega STE), pas la ligne SOUND DMA.
  Jugement headless : rejouer HWTST (si le PRG est récupérable) et comparer la ligne « SOUND DMA » à
  ±1 Hz, ou reproduire la mesure : compter les fins de trame DMA (GPIP/Timer A événement) sur N secondes
  d'horloge MFP.
- **Proposition de test non tranchée** : N. Pomarède suggère de « play a 50066 Hz stereo sound during an
  overscan screen and hear if sound is altered », et note que lire l'adresse courante DMA synchronisée sur
  `$FF8209` « can be used to check if the machine is a real STE or Hatari, because there can be 2 bytes
  difference » ; Cyprian répond « ok, I do that new test on my STE, MSTE and TT » — résultat non trouvé
  dans les pages lues. — [atari-forum t=24853](https://www.atari-forum.com/viewtopic.php?p=230837)
- **Constats d'Hatari (N. Pomarède)** : « as verified on real STE, if frameEndAddr == frameStartAddr and
  repeat is ON, then frame counter is increased anyway and end of frame interrupt is not generated »
  (démo « A Little Bit Insane », Lazer) ; FIFO de 8 octets rechargée à chaque HBL. —
  `extern/hatari/src/dmaSnd.c:338-345,381-383` @ `36a8acf0`. → A déclaré, protocole non publié.
  Statut NeoST : à vérifier dans `src/core/DmaSound.*` (non contrôlé ici).
- **« STE audio mixer fixing », signé « PP, August 2021 »** (atari.8bitchip.info) : « by default PSG audio
  level is about 6x louder than DMA audio level » ; pour un rapport 1:1 « need to set LMC1992 mixer inputs
  in state %01 - unlike %10 » ; correctif matériel (couper R531 51 kΩ côté R530, ajouter 10 kΩ), photo d'un
  Mega STE modifié. Aucun oscillogramme, aucun fichier son, aucune licence. —
  [STEamFix](https://atari.8bitchip.info/STEamFix.html) → grade **A faible** (observation d'oreille sur le
  fer, rapport « about 6x » sans instrument). Statut : **nouveau**.
- Procédure du manuel de service 520STE : oscilloscope sur les prises stéréo, 1 ms/div, 5 V/div (test
  DMA sound du Field Service) — [manualslib, Atari 520STE p. 38](https://www.manualslib.com/manual/2170364/Atari-520ste.html?page=38) ;
  manuel de service STE déjà référencé dans la mémoire du projet (meezenest.nl). Grade B pour le protocole,
  pas de valeurs mesurées publiées.

### Inferences
- La ligne SOUND DMA de HWTST est la seule mesure A chiffrée du son DMA ; elle tranche le diviseur
  (50066 Hz nominal vs 50067-50068 mesurés : cohérent avec un quartz vidéo STE à ~32,04 MHz). Intégration
  peu coûteuse : NeoST a déjà le banc HWTST.
- Le rapport PSG/DMA « ~6× » de PP juge le mélange du STE (`AudioMix`) à un ordre de grandeur près
  seulement ; utile en garde-fou, pas en étalon.

### Gaps
- Aucun relevé publié des courbes volume/basses/aigus du LMC1992 sur STE, ni d'enregistrement DMA de
  référence. Fiche National LMC1992 : non vérifiée dans `extern/datasheets` lors de cette recherche.
- Le fichier HWTST00x.PRG est une pièce jointe atari-forum réservée aux membres connectés (« You do not have
  the required permissions to view the files attached to this post ») ; aucune licence n'est énoncée.

## 3. MFP 68901 (timers, IACK, GPIP, USART), ACIA 6850, IKBD HD6301, boucles MIDI

### Takeaway
Le seul jeu de relevés multi-machines exploitable est HWTST (horloges CPU/MFP), **déjà intégré**. Pour
l'IACK, NeoST a sa propre sonde mais **aucune capture n'existe** et rien d'externe n'a été trouvé. Pour
l'IKBD, il n'existe que des RTL (harbaum/ikbd, D, sans licence) et les constats d'Hatari ; pour l'ACIA,
une table de cycles d'accès « measured on a real 520 STF » dans Hatari. Les tests série d'Hatari
(`tests/serial`) n'ont **aucune** provenance matérielle.

### Cited Findings
- **HWTST (ljbk), horloges** : « allow anyone to test his or her own real hardware with this little
  utility: HWTST002.PRG », « please state the model, the TOS version and if possible the serial number ».
  Relevé de l'auteur : « 1040STF / 1MB / TOS 1.0 UK / SN: A1 65 4008220 », « Video crystal: 32.02840 MHz =>
  CPU should be 8.0071 MHz », PAL 50 Hz « 160244 / 8006935 / 8006324 / 8006434 ». Autres machines : 520 STF
  FR de N. Pomarède (MFP_VBL 8010583/8010713), Mega ST4 à 8 MHz (MFP_VBL 8010295), STacy, Falcon. ljbk :
  « The clock ranges until now go from 8.007100 MHz to 8.021247 MHz ». Versions 002→004. —
  [atari-forum t=24862](https://www.atari-forum.com/viewtopic.php?t=24862) → **A** (tiers). Statut :
  **déjà intégré** (`tools/run_hwtst_loop.py`, `REFERENCE_LADDER.md:29`, `TODO.md:200,385-388`), limité au
  Mega STE.
- **Sonde IACK NeoST** : « programme et protocole contrôlés dans NeoST ; aucune capture matérielle n'a
  encore été faite » — `docs/MFP_IACK_MEASUREMENT.md` ; `REFERENCE_LADDER.md:45` (`run_mfp_iack_probe.py`,
  échelon « aucun »). Aucune mesure tierce d'IACK MFP sur ST/STE trouvée sur le web.
- **Hatari `tests/serial`** (MFP, MIDI, SCC) : attendu « The quick brown fox / jumps over the lazy dog »
  (`expected.txt`), écrits par Thomas Huth (commits `bfd25a52`, `ae72e40a`, `fefa5cee`, déc. 2018), GPL v2,
  « Partly based on … serport.c and mfp.h from EmuTOS ». — `extern/hatari/tests/serial/` @ `36a8acf0`.
  → **D** (ou plutôt « contrat logiciel », aucun relevé de machine). Statut : **déjà intégré**
  (`run_hatari_suite.py serial`, échelon `hatari`, `REFERENCE_LADDER.md:32`).
- **Hatari `tests/buserror/results`** : relevés nommant leurs machines (1040 STF, Mega ST4, STE, Mega STE
  4 Mo, Falcon) — **déjà intégré** en `hardware` (`REFERENCE_LADDER.md:28`). Seul jeu A du dépôt Hatari.
- **ACIA, cycles d'accès** : « Examples for some common instructions measured on a real 520 STF » —
  `move.b (a0),d2 : 14 cycles = 8 + 6 + n`, `move.l : 24`, `movep.w : 28`, `movep.l : 48`, et « the MFP will
  then add a 4 cycle delay ». — `extern/hatari/src/acia.c:130-150` @ `36a8acf0`. → **A déclaré** (machine
  nommée, programme non publié). Statut NeoST : non vérifié ici (probable intégration via le portage
  Hatari ; à contrôler dans `src/io`).
- **IKBD, délais** : « Fix timings for the commands $16, $1C, $87-$9A. The first byte is returned between
  'min' and 'max' cycles … to simulate the slight variations measured on a real ST » (N. Pomarède,
  2012-12-23) ; `ACIA_CYCLES 7200 … (approx' 6920-7200cycles from test program)`. —
  `extern/hatari/src/ikbd.c:53-56,99` @ `36a8acf0` → A déclaré / E (programme non nommé).
- **harbaum/ikbd** : « a verilog implementation of the HD6301 running the rom of the Atari ST ikbd within a
  verilator environment », basé sur HD63701 ; banc : « @65218.25µs IKBD RX f1 => BOOT OK V1 ». Dépôt sans
  licence (`"license": null` par l'API GitHub), dernier push 2021-07-09, contient un dossier `rom`
  (ROM Atari, droits non libérés). — [github.com/harbaum/ikbd](https://github.com/harbaum/ikbd) → **D**
  (RTL). Statut : **nouveau** ; utile comme témoin D de la latence de démarrage (~65 ms après reset).
- **Spécification IKBD (Atari)** : « self-test result … within 300mS of receipt of the RESET command » —
  [kernel.org atarikbd](https://kernel.org/doc/Documentation/input/devices/atarikbd.rst) → **B**.
  NeoST a déjà le *HD6301/HD6303 Series Handbook* (1989) et cite la ROM HD6301V1 en `[C]`
  (`TODO.md:280-294,393`).
- Demande sans réponse d'un programme de test clavier/souris (AtariAge) —
  [AtariAge t=278196](https://forums.atariage.com/topic/278196-looking-for-keyboard-controller-test-program-for-mega/).

### Inferences
- Les commentaires « verified/measured on real STF » d'Hatari sont la meilleure source A disponible pour
  ACIA/IKBD/MFP, mais **sans programme publié** : pour devenir des étalons, il faudrait les reformuler en
  programmes NeoST (comme la sonde IACK) et chercher un propriétaire de machine.
- HWTST pourrait être étendu aux autres machines du fil (1040 STF TOS 1.0 UK, 520 STF FR, Mega ST4, STE),
  le banc existant ne visant que le Mega STE.

### Gaps
- Aucun test publié avec résultats matériels pour : prédiviseurs et chargement des timers MFP (hors
  HWTST), mode événement/largeur d'impulsion, USART du MFP, IACK/vecteur, débordement ACIA.
- Aucune capture d'oscilloscope du lien série IKBD (7812,5 bauds) ni dump publié et libre de la ROM
  HD6301V1 (les copies circulent dans les émulateurs ; droits Atari).
- Steem SSE (« true 6301 emulation ») : documentation non retrouvée par les recherches.

## 4. Disquette : WD1772 + DMA, captures de préservation, mesures de timing

### Takeaway
Les images **STX (Pasti)** sont de l'A par construction (réponses d'un vrai WD1772 enregistrées sur un
vrai ST), mais quasi toutes commerciales : inutilisables comme étalons versionnés. Les sources libres
sont documentaires : spécification WD1772 retravaillée et document sur les protections de Jean
Louis-Guérin (DrCoolZic), constats de N. Pomarède dans `fdc.c`. Aucun « disque de test » libre avec
comportement documenté sur lecteur réel n'a été trouvé.

### Cited Findings
- **Format Pasti** : « an observational format, not a generative one … it encodes the raw responses of the
  WD1772 to the read track, read ids and read sectors commands » (commentaire de MAME `pasti_dsk.cpp`,
  BSD-3) — [MAME pasti_dsk.cpp](https://git.redump.net/mame/tree/src/lib/formats/pasti_dsk.cpp?h=xtal) ;
  description de Petari (« Made without format's author ») : « fuzzy bit mask, timing info for every sector,
  FDC status flag », images « made with public tool and stock Atari ST » (type 0x0100) ou avec la Discovery
  Cartridge (0xCC00), « Pasti is made in cowork with Steem authors » —
  [atari.8bitchip.info STXdesc](https://atari.8bitchip.info/STXdesc.html) ; référence de format citée par
  MAME : `http://www.sarnau.info/atari:pasti_file_format`. → contenu **A** (lecture sur fer), format **C**
  (rétro-ingénierie). Statut NeoST : **déjà intégré** (lecteur `.stx`, `CLAUDE.md` § Disquettes ;
  overlay `.wd1772`).
- **Jean Louis-Guérin (DrCoolZic)** : *Atari Floppy Disk Copy Protection* V1.4 (juin 2015) —
  [archive.retro.co.za](https://archive.retro.co.za/archive/computers/Atari/Atari-Copy-Protection-V1.4.pdf) ;
  *WD1772 Specification* V1.3 (janvier 2015, fiche WD retravaillée pour l'Atari) —
  [cpcwiki WD1772-JLG.pdf](https://www.cpcwiki.eu/imgs/3/35/WD1772-JLG.pdf) ; outils KFAnalyze (« decodes
  stream files the way a WD1772 would ») et KFPanzer — [info-coach analyzer](https://info-coach.fr/atari/software/PC-projects/analyzer.php) ;
  conversion KryoFlux/SCP → STX pour émulateurs — [info-coach preservation](https://info-coach.fr/atari/software/preservation.php).
  → **B** (fiche) + **A** pour ses analyses de flux (Discovery Cartridge, KryoFlux, SCP). Licences non
  énoncées dans les pages lues. Statut NeoST : `info-coach.fr` connu de la mémoire du projet pour le FDC ;
  documents V1.4/V1.3 **non cités** dans les docs grep-ées → **nouveau** comme référence.
  Un message AtariAge (2020) dit qu'il héberge un dépôt de flux accessible sur demande —
  [AtariAge t=315242](https://forums.atariage.com/topic/315242-sourcing-good-flux-traces-of-old-game-disks/).
- **Constats de N. Pomarède dans Hatari `fdc.c`** (A déclaré, 520 STF) : WPT à l'éjection/insertion
  « measured with a custom program … tested on a 520 STF with a single sided drive and with a double sided
  drive » (l. 205-221) ; impulsion d'index « remains high during 3.71 ms … ([NP] tested on my STF, can vary
  between 1.5 and 4 ms depending on the drive) » (l. 422) ; ~740 cycles « measured on a 520 STF » (l. 428) ;
  compteur de secteurs DMA illisible, bits inutilisés de `$FF8606`, masquage de `$FF8609` « verified on real
  STF » (l. 171-179, 1268, 1323, 4834-4856, 5052, 5160) ; à l'inverse « not measured » / « not tested on
  real HW » pour le type IV et certaines attentes (l. 169, 432, 4861, 5593, 5622). — `extern/hatari/src/fdc.c`
  @ `36a8acf0`. Statut NeoST : FDC repris le 2026-11-04 (`TEST_SOFTWARE.md:834`) — intégration probable,
  grades à vérifier.
- Article d'époque « Probing the FDC » (START vol. 1 n° 2, automne 1986) —
  [atarimagazines.com](https://www.atarimagazines.com/startv1n2/ProbingTheFDC.php) : programme de sonde
  publié en magazine, résultats non relus ici.

### Inferences
- Un étalon FDC « A » libre devrait être fabriqué : disquette de test écrite par un programme libre
  (secteurs de tailles exotiques, pistes sans index, bits faibles impossibles sans matériel spécial),
  relue sur un vrai ST avec un outil Pasti/KryoFlux, puis publiée. Rien de tel n'existe publiquement.
- Le format SCP (flux brut) est ouvert dans `TODO.md:533` ; les flux de DrCoolZic seraient la source A
  naturelle mais concernent surtout des jeux commerciaux.

### Gaps
- Pas de capture KryoFlux/SCP de disquette **libre** (domaine public) avec comportement du WD1772 documenté.
- Pas de mesure publiée du délai de recherche, du temps de stabilisation, de la PLL du WD1772 sur ST hors
  commentaires d'Hatari et documents de DrCoolZic (non lus en détail ici).
- Licence de redistribution de Pasti (outil d'imagerie, freeware fermé) non vérifiée ; site
  pasti.fxatari.com non consulté.

## 5. Cartouche de diagnostic Atari, RTC RP5C15, SCC Z85C30

### Takeaway
Les cartouches de diagnostic Atari (Field Service) sont des ROM Atari sous droits ; leurs sorties sur
vrai matériel ne sont documentées que par des récits (ctrl-alt-rees, 260ST). NeoST exploite déjà la
cartouche Mega STE (échelon `rom`). Pour la RTC RP5C15 et le SCC 85C30 : **aucune source de test à
résultats matériels trouvée**.

### Cited Findings
- **ctrl-alt-rees, 16 octobre 2022** : cartouche « version 4.3 … from 1990 », boîtier C070182/C070183,
  banc de test Atari C026108 ; exécutée sur un **260ST** (détecté « Spanish OS version 0.0 »), échecs et
  TOS non reconnu sur STE 1.62 ; tests « bus error handling », MFP, GLUE, vidéo, haute résolution passée,
  DMA/ACSI passé, MIDI testé avec un câble MIDI OUT→IN (résultat non indiqué), RS-232 non testé (dongle
  manquant). Licence du billet : CC BY-SA 2.0 UK ; ROM non publiée. —
  [ctrl-alt-rees](https://ctrl-alt-rees.com/2022-10-16-how-atari-st-service-engineers-diagnosed-faults-in-1989-rare-hardware-hands-on.html)
  → **A** (récit, observations sans valeurs). Statut : **nouveau** (récit), cartouche ST v4.3 non
  intégrée ; NeoST a la cartouche Mega STE (`run_megaste_diag.py`, suite Q 12/12, échelon `rom`,
  `REFERENCE_LADDER.md:36`) et sa propre cartouche `$FA52235F` (`TEST_SOFTWARE.md:712-717`).
- Compilations matérielles de ROM Field Service (« Atari ST Test Kit All in One », PCBWay ; Tindie) :
  ROM Atari, pas de licence de redistribution — [PCBWay](https://www.pcbway.com/project/shareproject/Atari_ST_Test_Kit_All_in_One_fef8933c.html),
  [Tindie](https://www.tindie.com/products/retrofletch/atari-test-kit-aio-cartridge-tt-st-ste-mega-falcon/).
- **RP5C15** : fiche absente (« Non trouvés : RP5C15 (RTC), HD6301 (IKBD) » — `REFERENCE_LADDER.md:88`,
  HD6301 rapatrié depuis, `TODO.md:393`). Aucun test publié trouvé.
- **SCC 85C30** : fiches Zilog en local (`REFERENCE_LADDER.md:85`) ; seul test : `tests/serial/scc_ser.c`
  d'Hatari (D, déjà intégré). Hatari `scc.c` : « On real hardware HW_Reset would be true when /RD and /WR
  are low at the same time » (l. 638) — affirmation sans mesure.

### Inferences
- La cartouche Field Service reste un témoin `rom` (C) : elle dit ce que le logiciel d'Atari exige, pas
  le silicium ; un « PASS » sur NeoST est un contrat, pas une fidélité.
- Pour RTC et SCC, la seule voie A est de produire une sonde NeoST (modèle `MFP_IACK_MEASUREMENT.md`).

### Gaps
- Aucune capture publiée d'écran ou de port série de la cartouche ST v4.x sur machine réelle avec
  verdicts chiffrés.
- Aucune mesure publiée sur le RP5C15 (registres de mode, alarme, bits non câblés) ni sur le SCC du
  Mega STE/TT (débits, vecteurs).

## 6. Inventaire de synthèse

### Takeaway
Une seule source **nouvelle et immédiatement intégrable** en A : la ligne SOUND DMA de HWTST (déjà dans
le fil exploité). Ensuite la table YM mono-voie de gwEm (A, sans licence : citer les 16 valeurs, ne rien
redistribuer). Tout le reste est déjà intégré, de grade inférieur, ou sous droits.

### Cited Findings
| Source | Teste | Provenance de l'attendu | Grade | Licence | Format | Jugement headless | Statut NeoST |
|---|---|---|---|---|---|---|---|
| gwEm, Alive 9 ([lien](https://alive.atari.org/alive9/ymvolum.php)) | Loi de volume YM, voie seule | Mega ST 2 + oscilloscope Tektronix | A | aucune énoncée | table de 16 valeurs | comparer `dacTable()` (A seul, normalisé) | nouveau |
| Table Simoes (Hatari `ym2149_fixed_vol.h`) | Mélange 3 voies 16³ | « real ST/STF », protocole non publié | A déclaré (via D) | GPL v2, © 2012 P. Simoes | tableau C | déjà la table par défaut | intégré |
| MAME `ay8910.cpp` ([lien](https://github.com/mamedev/mame/blob/master/src/devices/sound/ay8910.cpp)) | Résistances YM/AY | moindres carrés sur fpgaarcade ; AY nu (Couriersud, Westcott) | D (A puce AY) | BSD-3 ; Westcott domaine public | tables C | sans objet pour le ST | nouveau, faible |
| HWTST, ljbk ([t=24862](https://www.atari-forum.com/viewtopic.php?t=24862), [t=24853](https://www.atari-forum.com/viewtopic.php?p=230837)) | Horloge CPU/MFP ; **fréquence DMA** | relevés de membres, machines et n° de série | A | aucune ; PJ réservée aux membres | PRG + texte | comparer les lignes de sortie | CPU/MFP intégré (Mega STE) ; DMA **nouveau** |
| STEamFix, PP ([lien](https://atari.8bitchip.info/STEamFix.html)) | Rapport PSG/DMA du mélangeur STE | observation sur STE/Mega STE | A faible | aucune | page | ratio de niveaux YM/DMA | nouveau |
| Hatari `dmaSnd.c`, `acia.c`, `ikbd.c`, `psg.c`, `fdc.c` (constats NP) | cas limites | « verified/measured on real STF/STE », protocole non publié | A déclaré (via D) | GPL v2 | commentaires | à transformer en sondes | partiel |
| Hatari `tests/serial` | sortie MFP/MIDI/SCC | aucune machine | D | GPL v2 | PRG + texte | sortie série | intégré (`hatari`) |
| Hatari `tests/buserror` | bus errors | machines nommées | A | GPL v2 | texte | dump | intégré (`hardware`) |
| harbaum/ikbd ([lien](https://github.com/harbaum/ikbd)) | IKBD (ROM sur HD6301 RTL) | simulation Verilator | D | aucune (dépôt sans licence) | Verilog + ROM | latence F1 ~65 ms | nouveau |
| Pasti STX ([desc.](https://atari.8bitchip.info/STXdesc.html)) | réponses WD1772 par piste/secteur | vrai ST + outil Pasti | A (contenu) / C (format) | images commerciales | `.stx` | rejouer le titre | lecteur intégré |
| DrCoolZic, Copy Protection V1.4 / WD1772 V1.3 | PLL, marques, protections | Discovery Cartridge, KryoFlux, SCP ; fiche WD | B + A | non énoncée | PDF | référence de modèle | nouveau (comme référence) |
| Cartouche Field Service ST v4.3 ([récit](https://ctrl-alt-rees.com/2022-10-16-how-atari-st-service-engineers-diagnosed-faults-in-1989-rare-hardware-hands-on.html)) | RAM, MFP, GLUE, vidéo, ports | ROM Atari ; récit sur 260ST | C (ROM) / A (récit) | ROM sous droits ; billet CC BY-SA 2.0 UK | ROM cartouche | écran/série | Mega STE intégré (`rom`), ST v4.3 non |

### Inferences
- Priorité 1 : ajouter au banc HWTST la ligne SOUND DMA (STE PAL 50067, Mega STE 50067-50068) en
  `hardware`, à ±1 Hz.
- Priorité 2 : comparer la loi mono-voie de NeoST à la table gwEm et consigner l'écart (grade A, citation
  sans redistribution).
- Priorité 3 : transformer les constats « verified on real STF/STE » d'Hatari en sondes NeoST publiables,
  sur le modèle de `docs/MFP_IACK_MEASUREMENT.md`, faute de propriétaire de machine dans l'équipe.

### Gaps
- Pas de source équivalente aux tests de Cyprian (programme libre + photos/captures du fer) pour le son,
  le MFP, l'ACIA/IKBD, le FDC, la RTC ou le SCC à la date de cette recherche.
- Les recherches sur Steem SSE (documentation des tests matériels de Steven Seagal) et pasti.fxatari.com
  n'ont pas abouti dans le budget imparti.
