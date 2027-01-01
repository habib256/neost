# Audits du témoin VBL du banc CPU + GSTMCU (2026-11-04 et 2026-11-05, dossier clos)

Ce que couvre cette archive : le récit complet des deux audits de la sonde d'entrée VBL (`tools/run_vbl_entry_probe.py`,
16/19 PC) — sources relues, contre-épreuves séparées, défaut du harnais, lecture des signaux, limites conservées.
Texte d'origine retiré de [`docs/STCPU_BENCH.md`](../STCPU_BENCH.md) (à partir de sa ligne 109) lors du nettoyage du
2027-01-01. Aucun comportement du cœur n'a été changé par ces audits.
Le document vivant [`docs/STCPU_BENCH.md` § Sonde d'entrée VBL : ce que l'audit a établi](../STCPU_BENCH.md#sonde-dentrée-vbl--ce-que-laudit-a-établi)
y renvoie et tient le résumé à jour ; il garde aussi, seul, les sources relues et le tableau des contre-épreuves ; la sonde elle-même est présentée dans
[TOS 2.06 : la VBL écrase le contexte sur la pile temporaire](../CASE_STUDIES.md#tos-206--la-vbl-écrase-le-contexte-sur-la-pile-temporaire-2026-11-04).

## Audit du témoin VBL (2026-11-04)

Les 16/19 PC du test `run_vbl_entry_probe.py` constituent un **désaccord entre
modèles**, pas trois erreurs matérielles établies dans NeoST. Le score 19/19
de la variante préarmée ne prouve pas sa fidélité.

Points vérifiés dans GSTMCU @ `4a6db7cc` : `gstmcu.v:918-926` instancie un
VSYNC asynchrone, mais sa sortie `iivsync_a` ne pilote pas la VBL ; le chemin
actif est la réécriture synchrone `iivsync` (`gstmcu.v:930-962`). Le verrou VBL
(`gstmcu.v:322`) passe par `register.v`, dont l'en-tête annonce un retard d'un
demi-cycle de l'horloge de simulation. Il s'agit de choix d'implémentation à
contrôler, pas d'une transcription électrique exacte garantie par le schéma.

Contre-épreuve isolée : remplacer **seulement** le verrou VBL par le registre
sur front natif présenté en commentaire dans `register.v:18-26`, reconstruire
le témoin puis rejouer la même ROM. **Les 19 PC sont inchangés** ; ce retard
ne suffit donc pas à expliquer les trois écarts de cette sonde. Les sources,
le binaire et le résultat n'ont pas été conservés (purge de `build/` du 2026-12-09).

Restent à vérifier : la réécriture VSYNC, les phases d'horloge/reset et
l'échantillonnage IPL de fx68k. Le blocage Vroom contredit la compatibilité de
la variante NeoST, mais ne démontre pas à lui seul une erreur du RTL : une autre
interaction de NeoST peut être en cause. La collision TOS reste ouverte.

## Audit contradictoire de la chaîne VBL (2026-11-05)

**Contrainte matérielle rappelée par l'utilisateur : les jeux fonctionnent sur
le vrai matériel.** Un correctif qui bloque Vroom Elite pour obtenir 19/19 au
banc est rejeté. Le résultat du banc ne prévaut pas sur ce fonctionnement.
Il reste à localiser la responsabilité entre le témoin, son intégration et
NeoST ; les 3 PC différents ne désignent pas trois fautes matérielles établies.

### Sources relues

Les trois sources relues (schéma ST-4081 feuille 28, M68000 User's Manual § 3.5, § 5 et § 6.3.2, GSTMCU et fx68k
aux révisions épinglées) sont citées avec leurs empreintes dans
[STCPU_BENCH § Sources relues](../STCPU_BENCH.md#sources-relues).

### Contre-épreuves séparées

Recette (`python3 tools/audit_vbl_witness.py`, variantes dans `build/vbl-witness-audit/`) et tableau des six
contre-épreuves : [STCPU_BENCH § Contre-épreuves séparées](../STCPU_BENCH.md#contre-épreuves-séparées).

**Défaut confirmé du harnais, corrigé.** Le pilote posait directement les resets
à zéro. Le bloc VSYNC asynchrone, sensible au front de reset et à son horloge
verticale, pouvait donc garder le zéro d'initialisation de Verilator. Au tick
33 après la sortie du reset, sa montée créait une VBL initiale absente du chemin
synchrone. Les VSYNC concordaient ensuite sur toute la capture. Produire un
front explicite 1 → 0 à l'initialisation supprime ces six écarts ; le témoin
synchrone courant garde exactement sa table précédente. Ce défaut explique
la fausse divergence de la variante asynchrone, **pas** les trois écarts NeoST.

Le pilote refusait aussi trop peu d'exécutions invalides : ROM tronquée,
arguments/range RAM invalides, CPU arrêté ou nombre de VSYNC non atteint.
Il rend désormais un échec avant de produire le dump, et vérifie son écriture.
`tools/test_stcpu_driver.py` couvre sept arguments invalides, une ROM tronquée
et une ROM qui provoque une double faute. Une capture interrompue n'est pas
une référence réussie.

**Lecture des signaux.** Dans la capture normale, la VBL observée au tick
641041 atteint `rIpl` au tick 641045 puis `iIpl` au tick 641049 : un cycle CPU
par étage dans ce câblage. Les deux VSYNC sont identiques avec le reset
explicite. Cela vérifie le fonctionnement du modèle ; cela ne mesure pas le
point de reconnaissance du véritable 68000.

**Limites conservées.** La sonde compare des chronologies cumulées, pas 19
mesures indépendantes du silicium. Elle remplace MOVEA vers A7 par MOVEA vers
A4 pour garder une pile sûre, n'a ni MFP ni FDC, et n'exécute ni TOS ni Vroom.
L'horloge et les buffers idéaux ne représentent pas les temps de propagation
réels. Le balayage E-clock montre une sensibilité, et ne sert pas à choisir
une phase qui maximise le score. Le correctif de la collision TOS reste ouvert ;
aucun comportement du cœur n'est changé par cet audit.

Validation de la passe : les neuf cas de refus de `test_stcpu_driver.py`
passent (trois tests, sept sous-cas d'arguments) ; `run_stcpu_bench.py` est
vert contre ses références inchangées, PAL/NTSC et son DMA compris. Les
variantes reconstruites sont comparées dans `report.json`, sans verdict de
fidélité matérielle. Aucune conclusion nouvelle sur le rendu des jeux.
