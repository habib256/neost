# Recherches Atari-Forum : pistes sans résultat, versions et hypothèses écartées (archive)

> **Archive.** Ce document couvre ce que la collecte Atari-Forum de décembre 2026 a cherché sans le trouver, les versions
> de programmes restées incertaines et une hypothèse essayée puis écartée.
> Le texte vient de [`../ATARI_FORUM_MESURES.md`](../ATARI_FORUM_MESURES.md), d’où il a été retiré lors du nettoyage du 2027-01-01.
> Le document vivant qui y renvoie est [`../ATARI_FORUM_MESURES.md`](../ATARI_FORUM_MESURES.md), où restent les mesures et les résultats.

Les grades suivent [CLAUDE.md](../../CLAUDE.md#grades). Les pièces restent hors Git dans `extern/datasheets/atari-forum/` :
les chemins numérotés ci-dessous (`22-MFP/`, `23-HWTST/`, `26-Saleae/`, `34-Recherches/`) partent de ce dossier.

## Collecte Atari-Forum de décembre 2026 : pistes suivies sans résultat

Collecte locale du 27 décembre 2026, complétée du 28 au 30. Après vérification des 26 fichiers Saleae et des 263 entrées
décompressées, l’attribut de quarantaine a été retiré sur demande des seules copies de travail. Les SHA-256 sont
inchangés. Le rapport `26-Saleae/verification.txt` précise la portée des contrôles et le libellé ambigu de OneDrive.
Les chronogrammes RGB ont été dépouillés directement depuis les fichiers Saleae.

Les sections suivantes détaillent chaque piste. Résultats retenus :
[mesures Atari-Forum](../ATARI_FORUM_MESURES.md).

## Timer B : ce que le fil d’ijor ne contient pas

Résultats retenus : [Timer B et diagnostic Atari](../ATARI_FORUM_MESURES.md#timer-b-et-diagnostic-atari).

[E] Le rectificatif d'ijor de 2020 est résumé dans le document vivant (délai de INTR à IPL dans GLUE jugé faible, latence
attribuée au MFP). Ce que le fil ne contient pas : le message ne fournit ni chronogramme ni
distribution de la gigue. En 2016, ijor envisage une explication dans un autre fil.
Il n’annonce pas de fichier de mesures. Les [traces demandées en décembre](https://www.atari-forum.com/viewtopic.php?p=306553#p306553)
concernent le diagnostic d’une carte accélératrice. La note locale est dans `22-MFP/t37990-lecture.txt`.

## Netlist du VIDEL : recherche d’octobre 2025 à décembre 2026

Résultats retenus : [VIDEL et jeux de registres](../ATARI_FORUM_MESURES.md#videl-et-jeux-de-registres).

[D] La comparaison d'ijor du 7 octobre 2025 (ligne VGA réelle contre simulation de sa netlist), le décompte du tracé et
la conclusion sont dans le document vivant. Détails de la recherche : pour les quatre blocs de RAM des angles, l'auteur
du [tracé du 8 octobre](https://www.atari-forum.com/viewtopic.php?p=486812#p486812) décrit le décodage de l'interface et
laisse de côté le tracé individuel des cellules répétées.
Le [7 décembre 2025](https://github.com/mikrosk/mikrosk.github.io/blob/6ae26feedbe7805dc1ae2b20a58953fb14039430/decap/index.md#L257-L259),
MiKRO signale une vérification encore à faire avant diffusion.

Après la confirmation du 18 octobre 2026 que le relevé s'arrête aux portes, l'[offre d'ijor à apolkosnik](https://www.atari-forum.com/viewtopic.php?p=502563#p502563)
porte sur des netlists du chipset sans désigner les puces. La [réponse du 21 octobre](https://www.atari-forum.com/viewtopic.php?p=502612#p502612)
ne confirme aucune remise de fichier. La [netlist SPICE publiée le 8 novembre](https://www.atari-forum.com/viewtopic.php?p=504492#p504492)
concerne le COMBEL.

## HWTST : versions du PRG

Résultats retenus : [Mega STE et HWTST](../ATARI_FORUM_MESURES.md#mega-ste-et-hwtst).

Les six binaires de `23-HWTST/versions-prg.tsv`, les huit résultats d'`avant-02A.tsv`, le correctif 02A et l'image de
Steem SSE sont décrits dans le document vivant, avec leurs grades. Reste propre à cette recherche : les copies du
[29 juillet](https://web.archive.org/web/20130729121557/http://atari-forum.com/viewtopic.php?f=15&t=24862)
et du [26 septembre 2013](https://web.archive.org/web/20130926034104/http://www.atari-forum.com/viewtopic.php?f=15&p=229120)
indiquent déjà six éditions du premier message, la dernière le 4 avril. Les pièces jointes
y sont masquées.

## YM du STE : hypothèse d’un rapport SCLK/bus, écartée

Résultats retenus : [Intervalles doubles du STE](../ATARI_FORUM_MESURES.md#intervalles-doubles-du-ste).

[F] Hypothèse testée à part. La boucle de 1 939 unités de quatre cycles du
source de Tattersall vaut 242,375 pas quand les horloges sont synchrones.
Si deux pas de dérive produisent un intervalle double, les 16 écarts observés
donnent un rapport SCLK/bus de `(242 + 32/505) / 242,375`. À bus nominal,
cela équivaudrait à environ 8 010 934 Hz. Cet essai donne 501, 500 et 501
inversions à `$F2`, mais 255 aux trois fenêtres à `$F1` contre 252 mesurées.
NeoST conserve donc la fréquence nominale. Le relevé qui trancherait est décrit dans le document vivant, même section.
