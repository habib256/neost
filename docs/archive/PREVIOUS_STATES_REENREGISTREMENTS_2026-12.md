# Réenregistrements des reprises d’états, du 2026-12-26 au 2027-01-01 (archive)

Ce que couvre cette archive : le journal des réenregistrements du banc `previous-states` — jour par jour et format par format
(101 à 116), ce qui a changé dans les empreintes CPU, d’état complet et d’image, et le binaire qui a servi de contre-épreuve.
Archive. Extrait de [`tests/previous_states/README.md`](../../tests/previous_states/README.md) (lignes 12 et 101 du texte
d’origine) lors du nettoyage du 2027-01-01 ; le banc et la table des grandeurs en vigueur y restent.
Le document vivant [`tests/previous_states/README.md` § Grandeurs réenregistrées](../../tests/previous_states/README.md#grandeurs-réenregistrées)
y renvoie ; la liste des formats est dans le commentaire de `kStateVersion` (`src/core/Machine.cpp`).

## Réenregistrements des reprises d’états, du 2026-12-26 au 2027-01-01

### Corrections matérielles du 2026-12-26 et du 2026-12-27

Depuis le 2026-12-26, six corrections matérielles séparent NeoST de ce témoin : lignes de VBLANK noires (image
ST et STE), attente d’un cycle par accès au YM2149 (CPU et état des ST et STE), bit de parité du 5380 (CPU du Falcon),
formats d’état 101 à 104, départ du générateur de bauds du SCC (état complet du TT et du Falcon), et cadence du bus du 68030
avec ses durées de 68882 (CPU du TT et du Falcon). Le 2026-12-27, les durées du 68030 suivent le tableau du manuel
([`extern/moira/NEOST_VENDOR.md`](../../extern/moira/NEOST_VENDOR.md)) : les huit
trajectoires TT et Falcon ont été réenregistrées (CPU et état ; image inchangée). Le binaire d’avant ce changement passe les
seize cas de l’ancien enregistrement, et les huit cas ST et STE n’ont pas bougé. Avec l’ancienne attente
du YM, les seize trajectoires redeviennent celles d’avant. `CHANGED`, dans le script (`tools/run_previous_states.py`), nomme
ces grandeurs ; toutes les autres restent comparées
au lecteur 0.7.7 ou au démarrage neuf. La comparaison à `migration-current.json` (garde de non-régression) est décrite dans
[`tests/previous_states/README.md` § Ce que le banc compare](../../tests/previous_states/README.md#ce-que-le-banc-compare).

### Corrections du 2026-12-28 : ST-RAM du Falcon, recouvrement du 68030, format 103

Le 2026-12-28, le partage de la ST-RAM du Falcon suit la loi relevée sur la machine
([`docs/BUS_FALCON_MESURES.md`, § Loi du retard](../BUS_FALCON_MESURES.md#loi-du-retard)).
Les trajectoires Falcon ont été réenregistrées : CPU et état changent, l’image finale est la même. ST, STE et TT n’ont pas bougé.
Le binaire d’avant ce changement passe les cas Falcon de l’ancien enregistrement.
Le même jour, le recouvrement des instructions du 68030 (`src/core/Overlap030.hpp`) change la date des instructions du TT et du
Falcon : CPU et état réenregistrés, image finale inchangée. ST et STE n’ont pas bougé.
Le format 103 ajoute l'anti-rebond des manettes : seul l'état complet change dans les vingt cas, CPU et image sont identiques.

### Formats 104 à 113

Le format 104 ajoute la synchronisation et les CRC du SCC. Les vingt reprises ont été comparées au binaire de
`d9319cac2` (format 103) avant de réenregistrer les empreintes. Seules les empreintes d'état complet ont changé.
Le CPU aux trois points de contrôle et l'image finale concordent pour chaque reprise.

Le format 105 conserve les deux banques du DMA en écriture. Avant de mettre à jour
`migration-current.json`, les vingt reprises du lecteur 104 ont reproduit les anciens
témoins. Les lecteurs 104 et 105 donnent les mêmes empreintes CPU aux trois points de
contrôle et la même image finale dans les vingt cas. Seules les empreintes d’état complet changent.

Le format 106 distingue le caractère de synchronisation émis automatiquement
par le MFP d’un octet chargé par le logiciel. Le lecteur 105 a reproduit les
vingt témoins précédents. Avec le lecteur 106, les 60 empreintes CPU et les
20 images finales restent identiques. Les 60 empreintes d’état complet changent.

Le format 107 conserve les registres de contrôle de RAM et de minuterie du HD6301.
Les vingt images finales et les soixante empreintes CPU restent celles du lecteur
106. Les empreintes complètes changent avec la version, même sans ROM du clavier.
La reprise d'un état 106 avec ROM de clavier se contrôle séparément en local.

Le format 108 conserve le transfert du MC146818A annulé par SET sur TT.
Les 60 empreintes CPU et les 20 images correspondent au lecteur 107.
À format 108 constant, le passage de 64 à 65 tics ne change que les
empreintes complètes des cinq cas TT, dont l’échéance RTC est sérialisée.

Le format 109 ajoute neuf octets au bloc fixe de la NE2000 (FIFO et position).
Dans les états antérieurs, la FIFO est vide. Les 60 empreintes CPU et les 20
images restent celles du lecteur 108. Les empreintes complètes incluent le
numéro de format, même en l’absence de carte réseau.

Le format 110 conserve la demande BREAK, la réception engagée et la date
du prochain départ SCI du DSP. Pour les formats antérieurs, aucune impulsion
n’est en attente et le banc de bouclage déduit la réception du mode courant.
Les 20 anciens états gardent les mêmes traces CPU et les mêmes images qu’en v109.

Le format 111 remplace l’ancien témoin de lecture de SR MIDI par deux bits du
même octet, la parité fautive de RDR et le D7 initial du TSR. Pour les formats
antérieurs, PE est déduit de l’octet brut et du format sauvegardé. Si TSR était
déjà passé en sept bits, le D7 initial manque. Une reprogrammation en huit bits
avant son émission réutilise alors le bit présent dans le TSR sauvegardé.

Le format 112 ajoute un booléen au bloc CPU du Falcon 68030 pour la demi-horloge
restant à déduire du prochain transfert admissible vers le DSP. Le reste vaut
zéro pour les formats précédents. Le mot attendu au milieu d’une paire, présent
depuis le format 92, demeure indépendant de cette fraction. Le recouvrement
fractionnaire a été retiré avant publication : l'octet reste écrit à zéro et
sa valeur est ignorée à la lecture.

Le format 113 ajoute au bloc IDE du Falcon le mode de chaque unité, le code
du délai de veille et la date de la dernière activité. Un ancien état est
relu avec les unités actives et le délai désactivé. Les 20 trajectoires
conservent leurs empreintes CPU et écran du format 112 aux mêmes points
de contrôle. L'empreinte complète inclut la version du fichier.

### Corrections du 2026-12-29 et du 2026-12-30 : attente du MFP, mot relu par le MMU, COMBEL

Le 2026-12-29, deux corrections réenregistrent les cas ST et STE. L'attente du MFP dépend de la phase de son horloge à 4 MHz : EmuTOS y accède
depuis la ROM, sa cadence change. Un mot réécrit après sa lecture par le MMU garde l'ancienne valeur dans la ligne capturée : un seul
octet de l'état du STE diffère à la trame 60. Les vingt images finales sont identiques et les cas TT et Falcon n'ont pas bougé.

Le 2026-12-30, les attentes de bus et la VBL à VSS, tirées de la netlist du COMBEL, réenregistrent les cinq cas Falcon : les empreintes CPU
et d'état complet changent, les cinq images finales sont identiques. Les cas ST, STE et TT n'ont pas bougé.

### Formats 114 à 116 (2026-12-31 et 2027-01-01)

Le format 114 (2026-12-31) ajoute la queue d'écriture reportée du 68030 et le
nombre de mots lus par le DE du VIDEL. Trajectoires relevées de nouveau : sur ST
et STE, processeur et image sont identiques, seul le format change l'empreinte
complète ; sur TT et Falcon, l'image est identique et le processeur avance, par
le recouvrement des copies ([`docs/PERFORMANCE.md`](../PERFORMANCE.md)).

Le format 115 (2026-12-31) met FC0 à FC2 dans l'étiquette du cache de données du 68030. Trajectoires relevées de nouveau :
dans les vingt cas, le processeur aux trois points de contrôle et l'image finale sont identiques ; seul le format change l'empreinte complète.

Le format 116 (2027-01-01) ajoute le filtre du casque du Falcon. Trajectoires relevées de nouveau : dans les vingt cas, le processeur
aux trois points de contrôle et l'image finale sont identiques ; seule l'empreinte complète change.
