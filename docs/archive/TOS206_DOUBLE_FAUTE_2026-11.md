# TOS 2.06 : journal des reprises du 2026-11-04 (double faute au démarrage)

Ce que couvre cette archive : le journal des reprises du 2026-11-04 sur la double faute du TOS 2.06 UK au démarrage (STE 1 Mo, graine 4) — traces appariées avec Hatari, contre-essais rejetés, correctif du Timer B, phases du disque, résidu du Timer C et sonde d'entrée VBL.
D'où vient le texte : lignes 640 à 846 de [`docs/CASE_STUDIES.md`](../CASE_STUDIES.md), § « TOS 2.06 : la VBL écrase le contexte sur la pile temporaire (2026-11-04) », sorties de ce document lors du nettoyage du 2027-01-01.
Document vivant qui y renvoie : [`docs/CASE_STUDIES.md` § TOS 2.06](../CASE_STUDIES.md#tos-206--la-vbl-écrase-le-contexte-sur-la-pile-temporaire-2026-11-04), qui garde le verdict, la recette, le mécanisme dans la ROM et les résultats chiffrés. Les passages que ce document a gardés mot pour mot (tableaux, correctif du Timer B, sonde d'entrée VBL) ne sont pas répétés ici : un renvoi les remplace.

**Le cas est clos depuis le 2026-11-10 : course réelle de la ROM, aucun correctif d'émulation.** Les mentions « le cas
reste ouvert » et « la collision finale reste ouverte » ci-dessous datent d'avant ce verdict, comme les mesures annoncées
« à faire » (échéance du Timer C, désaccord sur le PC interrompu), faites ou dépassées depuis. Les traces et captures
citées n'existent plus (purge de `build/` du 2026-12-09).

**Reprise du 2026-11-04 : le cas reste ouvert.** La correction de cadence DMA,
la conversion d’horloge SCLK sur STE et l’ancrage des attentes d’index ne
suppriment pas le halt à graine 4. Hatari `f0736b24`, graines 1 à 256, même
recette avec `--patch-tos off --fast-boot off` : aucun halt. Ce contrôle exclut
le patch de checksum ROM d’Hatari comme explication suffisante. Le masquage
spécifique à cette adresse TOS reste une contre-épreuve, pas un correctif.

**Traces appariées du 2026-11-04**, reprises depuis un boot neuf du binaire
courant : même ROM, copie identique de `diskA.st`, STE 1 Mo, SPACE 100/300
pendant huit trames, aucun patch TOS ni fast boot/FDC. Graines indépendantes
NeoST/Hatari 4/4 : ce même nombre ne garantit pas le même angle de disquette.
Depuis `$E01240`, les **1190 premières instructions et les registres disponibles
concordent**. Première divergence de flux : après `$E0FB7A`, NeoST entre dans
la VBL `$E00C06` au cycle 55 209 510 ; Hatari exécute `$E0FB7E` au cycle
55 811 124. Le décalage de chronologie existe déjà à `$E01240`
(55 194 832 contre 55 796 504), pas seulement au point de prise d'IRQ.
Les petits écarts de datation internes aux entrées d'exception ne sont pas une
égalité cycle par cycle. Aucun correctif CPU n'est déduit de ce seul alignement.

Le comparateur `tools/trace_diff.py` sait désormais lire le mélange Hatari
`cpu_disasm,cpu_regs,cpu_video_cycles` : le dump de registres décrit le PC
suivant et contient un aperçu désassemblé, qu'il ne faut pas compter comme
une seconde instruction exécutée. Les opérandes `D0` ne sont plus prises pour
la valeur du registre dans la trace NeoST. Quatre contrôles de non-régression
complètent le banc du comparateur. L'audit des patchs ROM/RAM et leur effet sur
la chronologie figurent dans [`HATARI_AUTOMATION.md`, section « Patchs TOS »](../HATARI_AUTOMATION.md#patchs-tos--capturer-le-démarrage-et-auditer-les-rom).

**Contre-essais du 2026-11-04, reprise ciblée TOS 2.06.** Aucun des quatre changements essayés n'est retenu dans
le cœur. Tableau (essai, résultat, motif du rejet) :
[CASE_STUDIES § TOS 2.06 : pistes écartées](../CASE_STUDIES.md#tos-206--pistes-écartées).

Hatari sans patch, graine 4, a également été essayé avec **129 couples d'appuis** :
SPACE aux trames `k` et `k+200`, pendant huit trames, pour `k=4,8,…,516`.
Aucun halt. Ces essais ne constituent pas 129 phases distinctes : plusieurs
appuis précoces conduisent à la même date d'entrée dans AUTO. Le témoin NeoST
sans aucun appui, graine 4, atteint 2000 trames sans halt ; ce n'est pas un
correctif de la recette avec SPACE précoce.

Le témoin du fragment `$E0FB6A-$E0FB83` sur les deux cœurs nus (écrasement de `$CD32` aussi dans fx68k) et la
réserve sur la fréquence de la collision :
[CASE_STUDIES § TOS 2.06 : mécanisme dans la ROM](../CASE_STUDIES.md#tos-206--mécanisme-dans-la-rom).

**Traces remontées jusqu'au reset (2026-11-04).** Le nouveau pilote `tools/trace_tos206_boot.py`, l'écart de
registres à l'instruction 6669, le défaut de `Scheduler::runMfpTimersTo` (front DE de Timer B exclu), ses sources et
la concordance des 25 491 PC après correction :
[CASE_STUDIES § TOS 2.06 : correctif Timer B trouvé en route](../CASE_STUDIES.md#tos-206--correctif-timer-b-trouvé-en-route).

La capture `auto` fraîche confirme encore les **1190 instructions concordantes**
puis la VBL en `$E00C06` contre `$E0FB7E` chez Hatari. Le correctif Timer B
ne suffit donc pas à fermer la collision de pile à graine 4. Les artefacts de
cette reprise n'ont pas été conservés (purge de `build/` du 2026-12-09).

**Séparer les phases disque des horloges (même reprise).** La trace FDC montre
des index initiaux différents malgré les graines 4/4. Dans un binaire NeoST de
diagnostic seulement, remplacer les trois dates d'index par celles relevées
chez Hatari (`37031232`, `45959357`, `47174628`) ramène l'entrée AUTO à
55 796 436 cycles, contre 55 796 504 chez Hatari : écart de 68 cycles au lieu
de 601 672. Les **1287 instructions et registres disponibles concordent**, et
la collision disparaît. Cette substitution d'état rotationnel sert à isoler
les causes ; elle ne constitue pas une correction de l'émulateur.

L'essai inverse, avec les deux index NeoST (`36296002`, `45351085`) dans une
copie instrumentée d'Hatari, rapproche AUTO à 52 cycles mais laisse la VBL
plus précoce. Les traces vidéo révèlent une anomalie supplémentaire du témoin, des trames PAL de 160244 cycles au
lieu de 160256 : constat, lignes d'Hatari et exemple de la trame 40 dans
[CASE_STUDIES § TOS 2.06 : pistes écartées](../CASE_STUDIES.md#tos-206--pistes-écartées), « Trames d'Hatari trop courtes ».

Contre-épreuve dans la **copie temporaire d'Hatari uniquement** : employer
`Cycles_GetClockCounterImmediate()` pour l'origine et soustraire ces cycles
internes du compteur vidéo historique. Les origines deviennent celles de
NeoST : 133604, 267208, 401832, puis période PAL constante de 160256 ; à la
trame 345, origine=55209384 dans les deux modèles. Aucun changement de ROM,
disque ou RAM invité. Cette dérive d'Hatari n'est pas portée dans NeoST.

Avec cette correction expérimentale du témoin et les index NeoST, AUTO reste
60 cycles plus tard chez Hatari (55194892 contre 55194832). Sa VBL interrompt
après `$E0FB6A`, avant la sauvegarde du pointeur : pas de corruption.
65 décalages du second index de −2048 à +2048 cycles, par pas de 64, donnent
la même entrée AUTO et aucun halt ; ils ne couvrent donc pas 65 phases CPU
distinctes. **La collision finale reste ouverte**, et ces contre-épreuves ne
prouvent pas sa fréquence sur un vrai STE.

**Résidu localisé dans la sortie d'attente 200 Hz (reprise suivante).**
Une capture des trames 340 → entrée AUTO, avec le même témoin expérimental
(index NeoST et correction d'origine VBL), montre que le décalage précède AUTO :

Tableau des cinq points du TOS 2.06 UK (de l'entrée Timer C `$E03662` à l'entrée AUTO `$E01240`, écarts de +78 à
+60 cycles) et lecture de la ROM en `$E0171E` :
[CASE_STUDIES § TOS 2.06 : pistes écartées](../CASE_STUDIES.md#tos-206--pistes-écartées), « Résidu de 60 cycles ».

**[D/F]** La prochaine mesure est l'échéance Timer C depuis son armement,
puis le délai échéance → requête MFP → entrée CPU. Les entrées du gestionnaire
seules ne distinguent pas ces trois causes. Aucun retard artificiel n'est ajouté
au cœur et la collision de pile n'est pas déclarée corrigée.

Capture livrée reproductible (témoin Hatari habituel, sans alignements expérimentaux) : commande et lecture de
`checkpoints.json` dans [CASE_STUDIES § TOS 2.06 : pistes écartées](../CASE_STUDIES.md#tos-206--pistes-écartées). Les captures
expérimentales, leur pilote, leurs empreintes et la capture avec le témoin habituel n'ont pas été
conservés (purge de `build/` du 2026-12-09).

**Armement Timer C et contre-épreuve VBL (reprise « corrige »).**
Les sondes distinguent maintenant l'armement de la prise d'IRQ : Timer C démarre
au cycle **5250702** dans NeoST, **5250790** dans le témoin expérimental, soit
88 cycles d'écart avant sa première expiration. Le résidu ne démontre donc pas
un défaut dans le rechargement du timer. Pendant les sondages matériels du TOS
($E00402, $E00418, $E004C0, $E00584), chaque bus error coûte environ 60 cycles
supplémentaires dans NeoST : c'est son délai STE issu du modèle GSTMCU, qui
ne doit pas être supprimé pour aligner le boot sur Hatari. Une contre-épreuve
avec la conversion MFP d'Hatari (8 021 247 Hz au lieu de 8 021 248) conserve
la double faute ; aucune modification d'horloge n'est retenue.

La nouvelle sonde `tools/run_vbl_entry_probe.py` (16 PC sur 19 concordants avec fx68k + GSTMCU, variante à 19/19 non
retenue) est décrite dans [CASE_STUDIES § TOS 2.06 : pistes écartées](../CASE_STUDIES.md#tos-206--pistes-écartées), « Entrée de la VBL ».

Les preuves supplémentaires (Timer C, cadence, VBL) n'ont pas été conservées
(purge de `build/` du 2026-12-09) ; la sonde d'entrée VBL se rejoue par
`tools/run_vbl_entry_probe.py`.
Les sources instrumentées sont séparées du cœur livré. **Aucun correctif de la
collision validé à ce stade** ; le désaccord sur le PC interrompu et la compatibilité
Vroom doivent être résolus ensemble, puis la recette TOS vérifiée de nouveau.

Les scripts, sources instrumentées et captures de cette passe (FDC, origines,
instrumentation vidéo d'Hatari, contre-épreuve d'horloge) n'ont pas été
conservés (purge de `build/` du 2026-12-09).
Validation du cœur livré après Timer B (palier `--tier full`, 17 rejeux, balayage de 64 graines) :
[CASE_STUDIES § TOS 2.06 : correctif Timer B trouvé en route](../CASE_STUDIES.md#tos-206--correctif-timer-b-trouvé-en-route).

Le bruit Vroom est expliqué dans le cas précédent : la recette initiale a été
retrouvée dans les scripts temporaires après cette enquête. Avec la copie réparée,
SPACE à partir de 900,
joystick à 1000 et 8000 trames, aucun bruit sur 12 graines STE 1 Mo et 12 graines
Mega STE 4 Mo. Les rejeux `vroom_tos206_ste` et `vroom_tos206_megaste` utilisent
l'image originale, graines indépendantes 1/1 : menu à 4000, entrée en course
à 6000 et 8000, respectivement 0,0 % et au plus 0,05 % d'écart avec Hatari.
Ils ne valident ni une course complète ni toutes les phases de démarrage.

