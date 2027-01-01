# Rustines d'Hatari et de Steem SSE : base de travail

Une rustine est un morceau de code qui reconnaît un titre (par son PC, ses opcodes, une empreinte) ou
qui compense un effet sans le modéliser. Chacune signale un **phénomène matériel mal compris** :
c'est une piste, jamais une solution à recopier.

**Règle du projet** *(auteur, 2026-12-12)* : on ne corrige jamais une démo. On corrige NeoST, et seulement si la
démo fonctionne sur le silicium. Les rustines héritées disparaissent à mesure que le modèle progresse.

Le juge est toujours le silicium ; ordre des preuves et grades : [CLAUDE.md § Grades](../CLAUDE.md#grades).

Statuts de la colonne « NeoST » : **comprise**, **inutile**, **remplacée**, **héritée**, **ouverte** (reste à faire,
inscrit au [TODO](../TODO.md) sous « Faire disparaître les rustines »). Une ligne sans statut dit seulement ce que fait
NeoST ; son reste éventuel est au TODO sous l'item cité.

Trois parties : les rustines par titre, les rustines sans titre, puis les réglages de NeoST qui restent à réduire.

Pour traiter une ligne : 1. établir que le titre tourne sur une vraie machine ; 2. trouver la règle dans une
fiche, un schéma, une mesure ou le banc RTL ; 3. corriger le modèle ; 4. vérifier sur le titre ; 5. supprimer la
rustine si NeoST l'avait reprise, puis passer la ligne à « comprise ».

Relevé du 2026-12-12 : Hatari @ `36a8acf0`, Steem SSE 4.2.1 @ SVN r1514 (branche « V4.2.1 Releases »). Grade D.

## Rustines par titre

| Titre | Où | Ce que fait la rustine | Phénomène à comprendre | NeoST |
|---|---|---|---|---|
| **E605** (Light, STE), partie Earth | Hatari `video.c:5329-5332` | reconnaît `movep.l d0,-$3d(a1)` et ajoute 6 octets au compteur vidéo (« or -2 ? ») | compteur `$FF8205-09` écrit en plein DE, sur une ligne à retrait gauche et prefetch | **comprise** (2026-12-12) : un mot préchargé change le compteur et l'alignement des plans ; règle générale, sans condition sur le titre |
| **Delirious Demo IV**, *Tekila* | Hatari `video.c:5334-5343` | reconnaît trois `move.b` vers `$FF8205/07/09` et ajoute 2 octets | même phénomène, trois écritures séparées | **comprise** (2026-12-12) : basse résolution rendue au cycle 12 avec un mot préchargé ; l'écran s'affiche sans rustine, étalon `tekila_ste` |
| **Delirious Demo IV**, protection | Hatari `video.c:1409-1413` | au PC `$2110`, force la basse résolution | compteur lu entre une bascule haute et une basse sur la même ligne | **inutile** (2026-12-12) : la démo passe sa protection et charge son menu sans rustine |
| **Closure** (Sync) en WS2 | Hatari `video.c:1811-1824` | reconnaît deux `move.w` et pose la géométrie du stabilisateur moyen | haute résolution tenue 16 cycles, 4 → 20 | **remplacée** par une fenêtre de cycles ; géométrie [F] : [dossier, Cycle 8](CLOSURE_CHANTIER.md#cycle-8-2026-12-05--ste-mega-ste-et-ws2--la-ligne-stabilisée-en-haute-résolution-seule) |
| **Closure** (Sync) sur STE | Hatari `video.c:1826-1839`, `3986-3992` | idem, de 0 à 16, décalage −10 « should be measured on real STE » | même bascule, Shifter du STE | **remplacée** par une fenêtre de cycles ; pixel mesuré sur un vrai STE, pixel absolu [F] : [dossier, Cycle 9](CLOSURE_CHANTIER.md#cycle-9-2026-12-12--mesure-sur-la-capture-dun-vrai-ste) |
| **Death of the Left Border** (TNT) | Hatari `video.c:1841-1854` | au PC `$72C`, décale de 13 pixels | haute résolution tenue 16 cycles sans stabilisateur, STF | **inutile sur STE** (2026-12-12) : image identique à la capture d'un vrai STE ([VideoDB de DHS](HARDWARE_SOURCES.md#vidéos-de-vrais-atari--videodb-de-dhs) n° 129 ; [A] rapporté : fiche « Atari STe, PAL composite video », `data/dhs_videodb_atari.tsv`) ; sur ST, plans décalés, comme la démo l'annonce pour certaines machines |
| **Gen4 Demo** (Ziggy / OVR) | Hatari `video.c:3090-3105` | cherche « iggy » en `$C000`, annule un retrait « gauche + 2 » | bordure haute ouverte 4 cycles trop tard après un double `STOP` | **ouverte** : non reprise ; média absent |
| **Lethal Xcess** (annoncé « wod2 ») | Hatari `mfp.c:1422-1429` | au PC `$14D72`, ajoute une gigue aléatoire de ±2 cycles au timer | dérive entre les quartz du CPU et du MFP | non reprise ; horloges séparées ([étude](CASE_STUDIES.md#lethal-xcess-ste--la-bordure-haute-calibrée-sur-la-gigue-du-mfp-2026-11-10)) |
| **Utopos**, **Double Bubble 2000** | Hatari `ikbd.c:2243-2249` | envoie un paquet joystick dès la commande `$14` | délai d'émission du 6301 après `$14` | **remplacée** (2026-12-28) : NeoST suit la ROM ([C] `$FA47-$FA55`), états remis au repos puis paquet après l'anti-rebond (5 ms, 10 ms pour le feu) ; jeux non rejoués, aucune copie ici ([TODO](../TODO.md), « Firmware IKBD, restes face à la ROM ») |
| **Froggies**, **Transbeauce 2**, **Dragonnels**, **Chaos A.D.**, **Audio Sculpture** | Hatari `ikbd.c:353-430` | reconnaît le programme 6301 envoyé par son empreinte et simule ses réponses | code 6301 téléversé, exécuté par le clavier | **inutile avec la ROM du clavier** (2026-12-13, `--ikbd-rom`) ; sans la ROM, **héritée** (`Ikbd.cpp`, empreintes et gestionnaires) : [Hatari](HATARI_DIVERGENCES.md), « Vrai processeur du clavier », [TODO](../TODO.md), « Vrai processeur du clavier, suites » |
| **E605**, **RGBeast** (`movep`) | Hatari `cycles.c:149`, `205` | durée d'accès ajustée, « works with RGBeast, but not with E605 » | date de chaque octet d'un `MOVEP` | sans objet : Moira date chaque accès |
| **Ventura**, **Sphere**, **Lame Trop** (Falcon), **Overdrive / Dragon** | Steem `glue.cpp:1740-1757` | reconnaît le vecteur de bus error ou `$24`, décale les plans | phase du Shifter gardée après une ligne sans stabilisateur (STF) | **comprise** sur STE (2026-12-12) et sur ST (2026-12-13) : [état du Shifter à la mise sous tension](HARDWARE_SOURCES.md#état-du-shifter-du-stf-à-la-mise-sous-tension), [Steem § À instruire](STEEM_DIVERGENCES.md#à-instruire) ; Dragon (2026-12-17) : [F] la note de Steem ne s'y appliquerait pas, la trame passant par la recopie de la Glue ; à vérifier sur son code, absent du dépôt ([TODO](../TODO.md), « Overdrive / Dragon ») |
| **Light.prg**, **E605** intro | Steem `mmu.cpp:369-378` | lit d'avance les derniers échantillons du son DMA | fin de trame du son DMA et position dans la ligne | **ouverte** : modélisée à part ; à comparer |
| **Infestation** | Steem `fdc.cpp:2373` | ignore la commande `$FF` du contrôleur de disquette | décodage de `$FF`, ou cause en amont | **ouverte** : non reprise ; à observer sur une copie du disque |
| **Awesome**, **Froggies**, **Overdrive** | Steem `fdc.cpp:258-268`, `3811-3816` | accepte ou ignore une commande écrite pendant BUSY selon le cas | commande remplacée pendant le démarrage du moteur ou un SEEK | fenêtre préparation et démarrage, comme Hatari |
| **Powerdrome** | Steem `fdc.cpp:3856-3861` | ajoute un tirage de ±2 µs aux longues zones sans flux | zone « no flux » relue par le séparateur de données | aléa des STX seulement |
| **Barbarian** (Psygnosis), **No Second Prize**, **Just Bugging** | Steem `ikbd.cpp:1294-1311` ; Hatari `ikbd.c:169` | réactive souris ou joystick selon la suite de commandes autour d'un reset | commandes reçues pendant le reset du 6301 | fenêtre de reset calée sur la ROM : [C] ROM du clavier HD6301V1 (`extern/mistery/ikbd/rom/IKBD.ASM`, désassemblage Steem), `$F010` (`sei`) à `$F139` (`cli`) : interruptions masquées ; déduit, un octet retenu dans le RDR (`src/io/Ikbd.hpp`, « Fenêtre de reset ») |
| **Time Slices** | Steem `shifter.cpp:326-345` | décale les pixels directement en mémoire vidéo | scroll fin du STE en haute résolution | scroll en haute résolution modélisé |
| **NOBORDER** (mono) | Steem `glue.cpp:1668-1674` | seuil de 120 cycles « ad hoc » | bordure basse en haute résolution | **ouverte** : à comparer |
| **Pacemaker** | Steem `psg.cpp:784-796` | le mixage LMC1992 = 00 laisse passer le YM, « hardware bug » | commande Microwire invalide, décodée à tort | 00 coupe le YM ([B] LMC1992, National TL/H/10789, déc. 1994, p. 10, Table I : code 0 = « OPEN », `LMC1992_TLH10789_1994-12.pdf`, sha256 `624a6635…` ; [B] schéma STE C300780-001 rév. A, f. 2 et 5 : sortie du YM (AUDIOS) sur INPUT 1, br. 4 et 26 (brochage : même fiche, p. 5), cité par `src/core/DmaSound.cpp`, `lmcYmFactor`) ; ne pas suivre |

## Rustines sans titre

| Sujet | Où | Ce qui est compensé | NeoST |
|---|---|---|---|
| Écriture du compteur vidéo en DE | Steem `mmu.cpp:739-763` | pointeur d'affichage changé seulement pour l'octet bas, « this is hacky » | **comprise** (2026-12-12) : les mots restants viennent de la nouvelle adresse, puis LINEWID s'ajoute (`run_stcpu_counter_write.py`) |
| Retrait gauche affiché 4 pixels plus loin | Steem `shifter.cpp:601-608` | « the most tricky part of our hack » | trames truquées : sorti du modèle du Shifter ; autres lignes du STF, repère du faisceau [F], `shifter.leftoff_beam_ref` |
| Amorçage du DMA en écriture | Steem `iow.cpp:484`, `535` | reconnaît un `MOVE.W` ou `MOVE.L` vers le registre | 33ᵉ bloc contre 32ᵉ ; [TODO](../TODO.md), « Compteur DMA en écriture » |
| Durée d'un transfert Microwire | Steem `parameters.h:501` | 144 cycles, « quite the hack, TODO » | modèle bit à bit |
| Attentes du YM2149 | Hatari `psg.c:100-148`, `469-506` | règle « 4 cycles, puis 4 tous les 4 accès de MOVEM » tirée de mesures, dit Hatari ([D] `psg.c:117-150`, `:475` @ `36a8acf0` : « measured on real STF », sans auteur ni relevé, donc pas un [A]), « certainly not the way it's working » | **ouverte** : même règle depuis le 2026-12-12 ; mécanisme réel du DTACK à modéliser |
| Strobe de l'imprimante | Hatari `psg.c:373` | « prelimary dirty hack » | reprise sur le front descendant, date [F] |
| Mot lu hors RAM | Hatari `stMemory.c:50` | constante au lieu du dernier mot du bus | bus ouvert, trois valeurs [F] |
| Préparation d'une commande FDC de type IV | Hatari `fdc.c:432` | 100 µs, « this was not measured » | **ouverte** : reprise ; à mesurer |
| Horloge du FDC en cycles CPU | Hatari `fdc.c:1020`, `1054`, `2038` | conversion à 8 MHz | même arrondi sur STE et TT ; [TODO](../TODO.md), « Délais du WD1772 en haute densité » |
| Retrait gauche en moyenne résolution à 60 Hz (STE) | Hatari `video.c:3946-3955` | décalage de 3 pixels posé à la main | **ouverte** : à comparer au banc RTL |
| Correctifs de TOS en mémoire | Hatari `tos.c:443` ; Steem `tos.cpp:1007-1175` | ROM modifiée (démarrage DMA, STE sous TOS 2.05, souris, somme de contrôle) | aucune : NeoST ne modifie pas la ROM |

## Réglages de NeoST à réduire

Ce ne sont pas des rustines par titre, mais des constantes réglées sur des images et non déduites du matériel,
reprises d'Hatari ou calées sur ses images : `kVideoCounterReadOffsetCyc`, `kSyncWriteOffsetCyc`, `kSpec512AlignCyc`,
`kMedCal` et les décalages de `Shifter.cpp` (13/9/5/1). Reste à faire, avec `kMedCal` : item « Offsets de datation
dérivés d'Hatari » du [TODO](../TODO.md) ; valeurs et origine des autres :
[IMPLEMENTED § Vidéo (Shifter)](IMPLEMENTED.md#vidéo-shifter).

NeoST ne reconnaît aujourd'hui aucun titre par PC ni par opcode dans le CPU, la vidéo, le MFP ou le son. Une seule
famille héritée reste dans le clavier (`src/io/Ikbd.cpp`) : les programmes 6301 reconnus par empreinte, sans `--ikbd-rom`.
