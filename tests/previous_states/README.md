# Reprise des versions publiées

Vingt états sauvegardés par les versions 0.7.5 à 0.7.9, que le lecteur courant doit encore reprendre.
Ouvrir ce document quand l’étape `previous-states` échoue, après un changement du format d’état ou de la cadence du cœur,
ou pour régénérer le corpus. Il donne la commande, ce que le banc compare, la recette de régénération, les grandeurs
que le banc ne compare plus à l’ancien témoin et la valeur donnée à un état antérieur pour chaque champ ajouté.

## Lancer le banc

Depuis la racine, lancer `python3 tools/run_all.py --tier full --step previous-states --headless`.
Les vingt fichiers compressés proviennent des tags 0.7.5 à 0.7.9 reconstruits sur macOS.
EmuTOS UK du dépôt, A vide, sauvegarde à la trame 60. ST et STE ont 1 Mio, TT et Falcon 4 Mio.

## Ce que le banc compare

Le lecteur courant reprend chaque état pendant 60 trames. Le contrôle compare CPU et état complet
à +20, +40 et +60, puis l’image finale. Pour 0.7.7, 0.7.8 et 0.7.9, il compare à un démarrage continu de 120 trames.
Pour 0.7.5 et 0.7.6, les références sont les reprises des mêmes fichiers par le lecteur 0.7.7.
Les anciens formats n’enregistraient pas tous les champs actuels et la cadence du 68030 a changé.

Chaque trajectoire est aussi comparée à `migration-current.json`, enregistré
par le lecteur courant avec `--record-current` : c’est une garde de non-régression, pas un témoin indépendant.
L’empreinte complète inclut le numéro de format : elle change à chaque nouveau format, même quand aucun champ de la
machine reprise ne bouge (sans ROM du clavier, sans carte réseau).

## Régénérer le corpus

Pour reproduire le corpus, compiler chaque tag séparément puis utiliser ses propres binaires.

```sh
python3 tools/run_previous_states.py --generate 0.7.5 /chemin/0.7.5/neost-headless
python3 tools/run_previous_states.py --generate 0.7.6 /chemin/0.7.6/neost-headless
python3 tools/run_previous_states.py --generate 0.7.7 /chemin/0.7.7/neost-headless
python3 tools/run_previous_states.py --generate 0.7.8 /chemin/0.7.8/neost-headless
python3 tools/run_previous_states.py --generate 0.7.9 /chemin/0.7.9/neost-headless
python3 tools/run_previous_states.py --reference-reader /chemin/0.7.7/neost-headless
```

Ces commandes remplacent les références. Examiner les différences avant de les retenir.

## Grandeurs réenregistrées

Depuis le 2026-12-26, des corrections matérielles séparent NeoST de l’ancien témoin. `CHANGED`, dans
`tools/run_previous_states.py`, nomme les grandeurs concernées ; toutes les autres restent comparées au lecteur 0.7.7
ou au démarrage neuf. Les grandeurs de `CHANGED` ne sont plus gardées que par `migration-current.json`.

| Grandeur | Machines | Témoin écarté | Cause | Date |
| --- | --- | --- | --- | --- |
| Image | ST, STE | lecteur 0.7.7 | lignes de VBLANK noires | 2026-12-26 |
| CPU | Falcon | lecteur 0.7.7 | bit de parité du registre 4 du 5380 ([B] NCR 5380/53C80 Design Manual, mars 1986, § 6.5 « Current SCSI Bus Status Register », bit 0 = DBP, et broche DBP : « Data parity is odd », sha256 8bf11ad5…) | 2026-12-26 |
| CPU, état complet | ST, STE | lecteur 0.7.7 et démarrage neuf | attente d’un cycle par accès au YM2149 ([B] déduit d’Atari, schéma ST-4081 rév. A (17 nov. 1988), ST4081S.PDF sha256 935c4dd9, feuille 8 : ISNDCSB passe par les bascules P8015 et P8016 avant /DTACK ; ST sans schéma du GLUE, cf. `Cpu68k::addPsgWaitCycles`) : EmuTOS y accède depuis la ROM, sa phase change avant la reprise | 2026-12-26 |
| CPU | TT (lecteur 0.7.7 et démarrage neuf), Falcon (démarrage neuf) | voir « Machines » | cadence du bus du 68030 recalée sur GEMBench 6 et NemBench, et durées du 68882 | 2026-12-26 |
| État complet | ST, STE, TT, Falcon | lecteur 0.7.7 | formats 101 à 116 | du 2026-12-26 au 2027-01-01 |
| État complet | TT, Falcon | démarrage neuf | départ du générateur de bauds du SCC : premier Zero Count 2 coups plus tard | 2026-12-26 |

Les corrections suivantes n’ont rien ajouté à `CHANGED` : elles ont seulement fait réenregistrer `migration-current.json`,
sans changer aucune image finale.

| Date | Correction | Cas réenregistrés (CPU et état complet) |
| --- | --- | --- |
| 2026-12-27 | durées du 68030 suivant le tableau du manuel (`extern/moira/NEOST_VENDOR.md`) | TT, Falcon |
| 2026-12-28 | partage de la ST-RAM du Falcon selon la loi relevée sur la machine ([§ Loi du retard](../../docs/BUS_FALCON_MESURES.md#loi-du-retard)) | Falcon |
| 2026-12-28 | recouvrement des instructions du 68030 (`src/core/Overlap030.hpp`) | TT, Falcon |
| 2026-12-29 | attente du MFP selon la phase de son horloge à 4 MHz ([A] Dio, STFM, analyseur logique, Atari-Forum p=255994, 30 juillet 2014 : trois cycles pour un accès aligné ; [B] déduit de SGS-Thomson MK68901, caractéristique 5 « CLK Low to DTACK Low », sha256 8a032fa1… : quatre pour un départ décalé ; [F] départ décalé et STE non relevés, à trancher par la même capture sur un accès depuis la ROM, et sur un STE ; [relevé](../../docs/ATARI_FORUM_MESURES.md#attente-du-mfp-sur-stfm)) ; mot réécrit après sa lecture par le MMU ([A] ljbk, 1040 STF, mmuupd0.prg, Atari-Forum p=236067, 13 août 2013 ; [relevé](../../docs/ATARI_FORUM_MESURES.md#écriture-en-ram-pendant-la-ligne)) (un seul octet de l’état du STE diffère à la trame 60) | ST, STE |
| 2026-12-30 | attentes de bus et VBL à VSS, tirées de la netlist du COMBEL ([D] netlist d’ijor, C302995 @ v0.1, Atari-Forum p=504492, archive sha256 10866466…, simulée par `tools/combel_sim.cpp` ; [relevé](../../docs/COMBEL_NETLIST.md), §§ « Durée d'un cycle de bus » et « Base vidéo et interruptions » ; la netlist donne le front descendant de VINT, VSS s’en déduit, cf. `Videl::vblAtLine`) | Falcon |
| 2026-12-31 | format 114 : le processeur avance par le recouvrement des copies (`docs/PERFORMANCE.md`) | TT, Falcon |

Avant un `--record-current` : vérifier que le binaire d’avant le changement reproduit l’ancien enregistrement, et que
seules les grandeurs attendues bougent (CPU aux trois points de contrôle, état complet, image finale).

Le détail de chaque réenregistrement (format par format, jour par jour, avec le binaire qui a servi de contre-épreuve)
est dans [l’archive des réenregistrements](../../docs/archive/PREVIOUS_STATES_REENREGISTREMENTS_2026-12.md).
La liste des formats est dans le commentaire de `kStateVersion` (`src/core/Machine.cpp`).

## Relecture des anciens formats

Valeur donnée à un état antérieur au format qui ajoute le champ.

| Format | Champ ajouté | Dans un état antérieur |
| --- | --- | --- |
| 107 | registres de contrôle de RAM et de minuterie du HD6301 | la reprise d’un état 106 avec ROM de clavier se contrôle séparément en local |
| 109 | neuf octets au bloc fixe de la NE2000 (FIFO et position) | la FIFO est vide |
| 110 | demande BREAK, réception engagée et date du prochain départ SCI du DSP | aucune impulsion n’est en attente ; le banc de bouclage déduit la réception du mode courant |
| 111 | deux bits à la place de l’ancien témoin de lecture de SR MIDI : parité fautive de RDR et D7 initial du TSR | PE est déduit de l’octet brut et du format sauvegardé. Si TSR était déjà passé en sept bits, le D7 initial manque : une reprogrammation en huit bits avant son émission réutilise alors le bit présent dans le TSR sauvegardé |
| 112 | booléen du bloc CPU du Falcon 68030 : demi-horloge restant à déduire du prochain transfert admissible vers le DSP | le reste vaut zéro. Le recouvrement fractionnaire a été retiré avant publication : l’octet reste écrit à zéro et sa valeur est ignorée à la lecture. Le mot attendu au milieu d’une paire, présent depuis le format 92, demeure indépendant de cette fraction |
| 113 | bloc IDE du Falcon : mode de chaque unité, code du délai de veille, date de la dernière activité | unités actives, délai désactivé |
