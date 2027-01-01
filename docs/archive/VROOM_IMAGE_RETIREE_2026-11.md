# Vroom : dossier de l'image sans suffixe, retirée le 2026-11-05

Ce que couvre cette archive : la campagne du 2026-11-05 sur l'image `Vroom (1991)(Lankhor).st` — menu atteint selon l'image
et le TOS, parcours de conduite, Timer A relancé après son arrêt, phases audio de NeoST et d'Hatari, arbitrage matériel manquant.
Texte d'origine des lignes 240 à 286, 304 à 318 et 363 à 485 de [`docs/CASE_STUDIES.md`](../CASE_STUDIES.md), sorti de ce
document lors du nettoyage du 2027-01-01.
Le document vivant [`docs/CASE_STUDIES.md` § Vroom STE](../CASE_STUDIES.md#vroom-ste--image-elite-rejouée-image-sans-suffixe-retirée-2026-11-05)
y renvoie, ainsi que la ligne Vroom de [`TODO.md`](../../TODO.md).

Dossier clos, sorti de [`docs/CASE_STUDIES.md` § « Vroom STE : image Elite rejouée, image sans suffixe retirée
(2026-11-05) »](../CASE_STUDIES.md#vroom-ste--image-elite-rejouée-image-sans-suffixe-retirée-2026-11-05). L'image `Vroom (1991)(Lankhor).st` a quitté la ludothèque à la demande du mainteneur ; ses six
scénarios sont dans `tests/replays/archive/vroom_retired.json` et ne font plus partie des suites actives. Les mesures
décrivent les médias avant ce retrait ; les défauts restent documentés, sans être déclarés corrigés. Pour rejouer un
cas, rétablir l'image privée dont l'empreinte est consignée dans le manifeste et passer
`--manifest tests/replays/archive/vroom_retired.json`. Ce qui reste vivant (image Elite, trois causes, règle du
MC68901) est dans [CASE_STUDIES](../CASE_STUDIES.md).

## Vroom : menu atteint selon l'image et le TOS (2026-11-05)

**Les échecs de chargement et d'arrêt audio de cette campagne concernent
l'image sans suffixe.** Comparaison native depuis reset : STE 1 Mo, TOS UK
1.62 puis 2.06, FDC normal, graines 1 à 8 pour chaque image et chaque TOS
(32 combinaisons). Entrées communes : SPACE à 2000 et 3008, tenu 8 trames,
Fire à 6040, tenu 20 trames. Captures à 6000 et 7000 ; les menus encore en
cours de dessin sont revérifiés depuis reset jusqu'à 8500, sans nouvelle
entrée. Les captures sont inspectées : un code de sortie zéro ou l'absence
de halt ne suffisent pas à compter un succès.

| Image | TOS 1.62 UK | TOS 2.06 UK |
|---|---|---|
| `Vroom (1991)(Lankhor).st` | 2/8 atteignent le menu ; 6/8 affichent deux bombes avant Fire, graines 3–8 | 7/8 atteignent le menu ; graine 5 : titre correct, puis bruit, bombes et halt après Fire |
| `Vroom (1991)(Lankhor)[cr Elite].st` | 8/8 atteignent le menu | 5/8 atteignent le menu avec les entrées communes ; graines 2, 4 et 5 restent dans l'intro, puis atteignent le menu après les entrées supplémentaires ci-dessous |

Pour les trois intros Elite sous 2.06, rejeu depuis reset avec SPACE aussi à
7008, 8008 et 9008, puis Fire à 10040 : **3/3 au menu à 12000**, sans halt.
Ce résultat écarte un blocage persistant de l'intro dans ces essais, mais ne
compte pas comme un succès avec le script initial ni comme un essai audio à
la même phase. **Contre-épreuve sans nouvelles entrées : Elite/2.06/graine 5
affiche une intro rayée à 8500, sans halt.** Un autre rejeu sans nouvelle
entrée, jusqu'à 12000 pour les trois graines, conserve l'intro intacte aux
captures 8000, 9000, 10000, 11000 et 12000, sans halt. L'aspect rayé à 8500
restait alors à qualifier ; la reprise détaillée de
[CASE_STUDIES § Vroom STE, « Intro rayée, graine 5 »](../CASE_STUDIES.md#vroom-ste--image-elite-rejouée-image-sans-suffixe-retirée-2026-11-05)
l'isole à une trame et localise les écritures de bordure décalées.
Les appuis supplémentaires ne doivent pas masquer cette observation ; la
cause de l'attente initiale et de l'aspect rayé n'est pas établie par cette
campagne. Le
reproducteur sans suffixe/2.06/graine 5 est également
rejoué avec le seul SPACE à 2000 : captures 6000/7000 identiques à celles du
script commun, même halt. Le second SPACE n'a donc pas créé cet échec.

Le contrôle des fichiers détecte la relocation courte dans
`AUTO\VROOM.PRG` de l'image sans suffixe, aucune sur Elite. Le témoin Hatari
`f0736b24`, patchs TOS/fast boot/fast FDC désactivés, est aussi exécuté sur
les quatre combinaisons à graine 5 : les deux images atteignent le menu sous
les deux TOS à 8500, sans halt observé. La même valeur de graine n'impose pas le
même angle de disque entre les émulateurs ; cette passe n'annule pas les
échecs Hatari de relocation précédemment reproduits avec d'autres graines.

Les commandes, scripts de reproduction, captures, journaux, classifications et
empreintes de cette passe n'ont pas été conservés (purge de `build/` du 2026-12-09). Les deux disquettes,
les deux ROM et le binaire NeoST ont les mêmes empreintes avant et après.
Aucun patch de compatibilité ajouté. Ces observations portent sur le passage
au menu ; elles ne prouvent ni l'absence de défaut rare sur Elite ni la
fidélité matérielle, et ne remplacent pas les parcours de conduite ci-dessous.

## Vroom sans suffixe : parcours de conduite archivés

Le parcours `vroom_tos206_ste_race` utilise l'autre image, TOS 2.06 UK,
graines 5. Fire à 4008, navigation souris puis conduite : 280 km/h à 7400,
CPU vivant des deux côtés. Les écarts sont **0,05 / 0 / 0,10 / 12,35 %**.
La dernière capture reste rouge ; ni fenêtre ni seuil ne sont augmentés.
Le parcours est conservé comme diagnostic de comparaison, à distinguer du
plantage de chargement et de celui décrit ci-dessous.

Parcours longs natifs, état du 2026-11-05 (depuis, `tests/replays/vroom_laps.json` ne garde que les deux tours de
l'image Elite ; le tour de l'image sans suffixe est `vroom_tos206_ste_lap` dans le manifeste archivé) :

**Parcours longs natifs** : les deux images atteignent maintenant **Lap 1**,
puis continuent à rouler, avec le cœur courant. Un pilote externe a dirigé le
joystick d'après les captures (virages, tunnel, collisions et reprise de
vitesse). Ses entrées ont été figées, puis rejouées **depuis le reset pendant
15 401 trames**, sans chargement d'état. Les deux images finales sont exactement
celles des parcours pilotés, et les deux CPU restent vivants. Elite : TOS 1.62
UK, graine FDC 1 ; image sans suffixe : TOS 2.06 UK, graine 5. STE 1 Mo, FDC
normal, médias inchangés.

## Vroom sans suffixe : le Timer A relancé après son arrêt

Reproducteur minimal sur l'image sans suffixe, TOS 2.06 UK, STE 1 Mo,
graine 5 : SPACE à **2000**, tenu 8 trames, puis **un seul Fire à 6040**,
tenu 20 trames. À 6000 le titre est correct ; à 6200 apparaissent le bruit
et les bombes, puis le CPU s'arrête. Hatari `f0736b24`, graine 5, atteint
le menu. `vroom_tos206_audio_stop` conserve ce diagnostic **actuellement
rouge**, exclu de la suite normale :

```sh
python3 tools/run_game_replay.py --only vroom_elite_ste_race
```

La seconde commande d'origine, celle des deux diagnostics archivés, doit encore rendre 1 : elle est dans [CASE_STUDIES § Vroom STE](../CASE_STUDIES.md#vroom-ste--image-elite-rejouée-image-sans-suffixe-retirée-2026-11-05).
Chaîne causale lue dans le jeu :

1. `$588B2` masque les IRQ avec `ORI #$700,SR`. Le timer A expire pendant
   cette section. La sonde depuis l'état avant Fire donne une échéance à
   +17 cycles ; IPRA passe de `$00` à `$20` pendant l'instruction.
2. `$588BA` arrête TACR. À `$588BE`, TACR vaut 0 mais IPRA vaut toujours
   `$20`. `ANDI #$F3FF,SR` autorise l'IRQ en attente.
3. Le gestionnaire `$58A50` termine le dernier échantillon (`$A2=1→0`),
   passe en `$58976`, choisit l'échantillon suivant et **réarme TACR=1 en
   `$589BC`**. Le programme principal croit la musique arrêtée.
4. La lecture piste 49 / face 0 / secteur 5 recopie 512 octets à `$5888E`,
   écrasant la table audio puis le début du gestionnaire `$58A10`. Une IRQ
   exécute ces données, omet la sauvegarde des registres et dépile un faux
   SR/PC. Les bombes puis la double faute sont des conséquences.

La règle du MC68901 sur le bit pending (l'arrêt de TACR n'acquitte pas), sa source et la réserve sur la phase au vrai
STE : [CASE_STUDIES § Vroom STE](../CASE_STUDIES.md#vroom-ste--image-elite-rejouée-image-sans-suffixe-retirée-2026-11-05).

## Vroom sans suffixe : phases audio NeoST et Hatari

Depuis l'état NeoST avant Fire, 81 dates d'appui (6040–6120) atteignent
l'arrêt : 28 ont le bit Timer A pendant, mais seul 6040 termine le dernier
échantillon et réarme le timer. Depuis un état Hatari à 6000, 599 appuis
(6002–6600) atteignent l'arrêt : 177 ont le bit pendant, aucun ne réarme
le timer ; aucun halt n'est observé dans les 200 trames suivantes.
Les plages et les états des deux émulateurs restent distincts : ce ne sont
pas des probabilités de panne sur matériel.

**Audit de la sonde** : les deux relevés de pending sont pris à `$588BE`,
avant `ANDI` qui rouvre les IRQ. Une première sonde Hatari à `$588C2`
voyait déjà l'IRQ acquittée et donnait artificiellement zéro pending.
Le point d'arrêt de relance `$589BC` est également armé avant `ANDI`,
pour ne pas manquer un gestionnaire servi avant le retour au débogueur.

Une exécution depuis le reset confirme le compteur audio au même point
d'entrée `$588B2`, appui 6040 : **1 pour NeoST, 62 pour Hatari**.
Les 19 changements d'échantillon précédents utilisent exactement les mêmes
compteurs, pointeurs de données et positions dans la séquence musicale.
Le décalage des horloges absolues est de **236 032 cycles** au premier,
**235 960** au dernier : seulement −72 cycles de dérive sur 2264 trames
NeoST. L'écart de phase est donc principalement présent dès le démarrage
de la musique ; changer la fréquence du Timer A n'est pas justifié par
ces mesures. L'origine précise de ce décalage initial reste à isoler, avec
les angles FDC et les origines VBL propres aux deux témoins.

La fin de la dernière lecture avant la musique a ensuite été datée :

| Point observé | NeoST | Hatari | Écart Hatari − NeoST |
|---|---:|---:|---:|
| Dernier secteur chargé | 579 247 280 | 579 483 316 | 236 036 |
| Premier `TACR=1`, PC `$5896A` | 579 254 864 | 579 490 912 | 236 048 |

Le traitement après lecture prend donc **7584 / 7596 cycles**, soit 12 cycles
d'écart. Le décalage audio est déjà présent à la fin du chargement ; il ne
naît pas dans l'initialisation du lecteur musical. Les horloges restent
propres à chaque témoin, avec des phases FDC indépendantes.
Calcul NeoST depuis la dernière transition FDC : `indexTime + 1604249 −
delayIndex`, soit `578769990 + 1604249 − 1126959`. Calcul Hatari, même VBL
3616 : `CycleCounter − FrameCycles + video_cyc(fin FDC)`, soit
`579490912 − 86128 + 78532`.

La variante VBL préarmée hors STOP est reconstruite depuis le cœur courant
et recontrôlée avec **toutes** les entrées du parcours piloté Elite jusqu'à
7400 : elle reste dans l'intro. L'ancien rejet ne dépend donc pas seulement
d'un appui SPACE manqué. Cette variante séparée ne résout pas non plus la
recette d'arrêt audio. Captures non conservées.

Observations de grade D, cœur inchangé ; scripts, empreintes, relevés et
comparaison des horloges non conservés.

Les trois causes sont distinctes : relocation tronquée au démarrage,
désélection du lecteur pendant une lecture, et relance audio après arrêt.
Les nouvelles recettes ne résolvent pas ces échecs en choisissant simplement
un moment d'appui favorable. Les captures et traces de cette passe n'ont pas
été conservées (purge de `build/` du 2026-12-09).

**Arbitrage matériel encore manquant.** Le reproducteur audio a été relancé
une dernière fois sur le binaire courant : même double faute, médias et
exécutable identiques aux empreintes de l'audit. Les parcours longs réussis
ne permettent donc pas de clôturer l'objectif. Il manque toujours une
mesure des images exactes sur STE avec TOS identifié, puis une chronologie
matérielle pour départager les phases des témoins. La variante VBL qui
bloque Elite et l'effacement injustifié du pending MFP restent exclus.

Une trousse pour le fer avait été préparée : `RELOCPRB.ST` généré par
`tools/make_reloc_probe.py`, les empreintes des deux images et des ROM, et un
protocole `README.txt`. Ce dossier local a été supprimé le 2026-12-09 ; la sonde
se régénère avec le même outil. La sonde publique
ne contient pas le jeu ; elle mesure uniquement le chargement de la table
de relocation courte. Elle ne tranche pas les collisions audio ou FDC.
Le relevé à faire concerne d'abord un STE 1 Mo sous TOS 1.62, avec la ligne
`INTACT` ou `CHANGED +$…` affichée à chaque essai. Aucun résultat matériel
n'est déduit du fonctionnement de la sonde dans un émulateur.

Validation de cette passe : les contrôles non graphiques de `--tier fast` et
`--tier full` passent, références CPU/GLUE et pixels inchangées. Les deux
orchestrateurs terminent en échec après interruption de leur processus GUI,
bloqué par le bac à sable macOS ; le même boot GUI de 400 trames, relancé hors
bac à sable, termine normalement et sa capture passe `check_ppm_nonuniform.py`.
Les deux anciens rejeux Vroom et le nouveau parcours Elite passent. Les deux
nouveaux diagnostics de l'autre image échouent aux points indiqués ci-dessus.
