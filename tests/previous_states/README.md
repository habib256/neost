# Reprise des versions publiées

Depuis la racine, lancer `python3 tools/run_all.py --tier full --step previous-states --headless`.
Les vingt fichiers compressés proviennent des tags 0.7.5 à 0.7.9 reconstruits sur macOS.
EmuTOS UK du dépôt, A vide, sauvegarde à la trame 60. ST et STE ont 1 Mio, TT et Falcon 4 Mio.

Le lecteur courant reprend chaque état pendant 60 trames. Le contrôle compare CPU et état complet
à +20, +40 et +60, puis l’image finale. Pour 0.7.7, 0.7.8 et 0.7.9, il compare à un démarrage continu de 120 trames.
Pour 0.7.5 et 0.7.6, les références sont les reprises des mêmes fichiers par le lecteur 0.7.7.
Les anciens formats n’enregistraient pas tous les champs actuels et la cadence du 68030 a changé.

Depuis le 2026-12-26, six corrections matérielles séparent NeoST de ce témoin : lignes de VBLANK noires (image
ST et STE), attente d’un cycle par accès au YM2149 (CPU et état des ST et STE), bit de parité du 5380 (CPU du Falcon),
formats d’état 101 à 104, départ du générateur de bauds du SCC (état complet du TT et du Falcon), et cadence du bus du 68030
avec ses durées de 68882 (CPU du TT et du Falcon). Le 2026-12-27, les durées du 68030 suivent le tableau du manuel (`extern/moira/NEOST_VENDOR.md`) : les huit
trajectoires TT et Falcon ont été réenregistrées (CPU et état ; image inchangée). Le binaire d’avant ce changement passe les
seize cas de l’ancien enregistrement, et les huit cas ST et STE n’ont pas bougé. Avec l’ancienne attente
du YM, les seize trajectoires redeviennent celles d’avant. `CHANGED`, dans le script, nomme ces grandeurs ; toutes les autres restent comparées
au lecteur 0.7.7 ou au démarrage neuf. Chaque trajectoire est aussi comparée à `migration-current.json`, enregistré
par le lecteur courant avec `--record-current` : c’est une garde de non-régression, pas un témoin indépendant.

Le 2026-12-28, le partage de la ST-RAM du Falcon suit la loi relevée sur la machine (`docs/BUS_FALCON_MESURES.md`, § Loi du retard).
Les trajectoires Falcon ont été réenregistrées : CPU et état changent, l’image finale est la même. ST, STE et TT n’ont pas bougé.
Le binaire d’avant ce changement passe les cas Falcon de l’ancien enregistrement.
Le même jour, le recouvrement des instructions du 68030 (`src/core/Overlap030.hpp`) change la date des instructions du TT et du
Falcon : CPU et état réenregistrés, image finale inchangée. ST et STE n’ont pas bougé.
Le format 103 ajoute l'anti-rebond des manettes : seul l'état complet change dans les vingt cas, CPU et image sont identiques.

Le format 104 ajoute la synchronisation et les CRC du SCC. Les vingt reprises ont été comparées au binaire de
`d9319cac2` (format 103) avant de réenregistrer les empreintes. Seules les empreintes d'état complet ont changé.
Le CPU aux trois points de contrôle et l'image finale concordent pour chaque reprise.

Le format 105 conserve les deux banques du DMA en écriture. Avant de mettre à jour
`migration-current.json`, les vingt reprises du lecteur 104 ont reproduit les anciens
témoins. Les lecteurs 104 et 105 donnent les mêmes empreintes CPU aux trois points de
contrôle et la même image finale dans les vingt cas. Seules les empreintes d’état complet changent.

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
