# Audit des annotations E au 2026-12-15 (0.7.7 → 0.7.8) — dossier clos

Instantané du 15 décembre 2026 : relecture des 41 annotations E de NeoST 0.7.7 pour la 0.7.8,
avec la décision prise sur huit d'entre elles et l'essai proposé pour les trente-trois autres.
Le code n'en porte plus aucune (`python3 tools/grade_census.py`, relancé le 2027-01-01 : E = 0,
écart de −41 depuis la 0.7.7 ; `--json FICHIER` pour le détail par fichier). À ouvrir pour retrouver un essai proposé à l'époque, pas pour
l'état courant des grades : [Recensement des grades](REFERENCE_LADDER.md#recensement-des-grades).

L'unité est le marqueur dans un commentaire, pas le nombre de circuits concernés. Le point de
départ reste `tools/grade_baseline.json`. Aucune mesure sur Atari n'a été ajoutée.

## Huit annotations traitées

| Fichier | Décision |
| --- | --- |
| Machine.cpp | [D] Hatari src/m68000.c:1422-1429 @ 36a8acf0 décrit le partage du GSTMCU à 8 MHz. [F] La phase après reset du STF reste à mesurer sur /AS et LOAD. |
| Aspect.cpp | [D-RTL] MiSTery gstmcu/hdl/gstshifter.v:190-195,252-255 et shifter_video.v:56-66 @ 4a6db7cc donnent les diviseurs et la taille de l'indice de palette. |
| neost_libretro.cpp | [F] La diode virtuelle reste une approximation. Comparer diode, MOTOR et SELECT, avec et sans disquette. |
| MidiInHost.cpp | Le rappel du statut est une politique de récupération de NeoST. Suppression de la généralisation sur les émetteurs. |
| HeatMapView.cpp | La carte indique un droit d'accès. Retrait de l'affirmation sur l'affectation de la zone par le TOS. |
| Cpu68k.cpp | Retrait des fréquences prêtées à une carte hors du profil générique. |
| MachinePresets.cpp (2) | Les choix du moniteur et du mode VGA sont des réglages de NeoST. Retrait des affirmations sur la popularité du VGA et le mode natif. |

## Trente-trois annotations E maintenues

État au 2027-01-01 : plus aucun de ces commentaires n'est gradé E. Le tableau garde les essais
proposés le 15 décembre 2026 ; la colonne « Nombre » compte les marqueurs E restants à la
dernière mise à jour du tableau (2026-12-26 : 21). Les essais encore ouverts sont portés par
les commentaires actuels du code — en F quand le commentaire garde l'hypothèse ; `CartridgeKey.cpp`
et `HayesModem.hpp` n'ont plus de marqueur F, relire leur commentaire avant de conclure — et par
l'item « Sources manquantes » du [TODO § 5.4](../TODO.md#54-instruments-du-harnais).

Les vérifications suivantes étaient à faire avant de changer le grade. Les lignes sont celles
du point de départ (`tools/grade_baseline.json`), pas du code actuel. Elles servent à retrouver
la question, même si plusieurs commentaires parlent du même signal.

| Fichier et lignes | Nombre | Question et pièce à obtenir |
| --- | ---: | --- |
| ~~Videl.cpp, HDB/HDE~~ | 0 | Fait le 2026-12-26 : [B] VIDEL.A05, COMBO.A07 et VTG Cook Book (techpubs Sparrow, préliminaires). |
| Videl.cpp, coût des rafales | 1 | Longueur trouvée ([B] Sparrow Specification) ; reste à mesurer le coût des rafales sur Falcon. |
| Videl.cpp 977 | 1 | Relever la polarité mono sur le connecteur avec une mire noire puis blanche. |
| Crossbar.cpp 817 | 1 | Comparer les registres avant et après reset sur Falcon, avant que le TOS ne les initialise. |
| ~~Cpu68k.cpp, JB01B~~ | 0 | Fait le 2026-12-26 : [B] schéma Atari TT030/32 C301762-001 (cartouche du 7 mai 1990, sha256 e9c28f0e…), f. 11, connecteur JB01B de la carte « TT FAST RAM » : CLK16G en broche 54 (XCBRQ en 51, XCBACK en 52), le numéro étant imprimé au-dessus de son trait. |
| ~~Machine.hpp~~ | 0 | Fait le 2026-12-26 : schémas ST, Mega ST et STE. [B] Port cartouche sans ligne /RESET : Atari ST Engineering Hardware Specification, 7 janv. 1986 (sha256 93b1670a…), § 7, p. PDF 26 (impr. 24), 40 broches. Écart : le commentaire de `Machine.hpp` cite cette spécification, le schéma 520ST C070231 rév. M et le schéma Mega STE rév. 2, pas de schéma Mega ST ni STE ; ces schémas et la source du niveau BUSY n'ont pas été rouverts ici. |
| YM2149.hpp 249 | 1 | Mesurer la sortie au repos et pour trois codes fixes du convertisseur. Distinguer polarité et réseau de résistances. |
| CartridgeKey.cpp 61 | 1 | Retrouver le relevé TPH et contrôler la séquence FEEDB1 sur la cartouche. |
| MachinePresets.cpp | 3 | Capacités et kits FPU sourcés le 2026-12-26 : [B] Mega STE Owner's Manual rév. B, 1991 (sha256 85eceba6…), p. PDF 4 (impr. 1-1) et 77 (impr. E-1), 2 ou 4 Mo et 68881/2 en option ; [B] Coprocessor Installation Kit for the Atari Mega STE, 1991 (sha256 5a47ef93…), p. PDF 3 (impr. 1), PAL C301903-001 ; [B] feuille Atari SFP004, 1988 (sha256 7101419d…), p. PDF 9, 68881 à 16 MHz posé par un revendeur sur le connecteur interne du Mega. Capacités du ST, du TT et du Falcon : sources de l'en-tête de `MachinePresets.cpp`, non rouvertes ici. Restent TOS 1.00, TOS 4.0x et l'absence de support FPU sur ST et STE. |
| Osk.cpp, caractères $80-$FF | 1 | Largeurs du clavier : dessin du Mega STE Owner's Manual rév. B, p. PDF 16. [B] Même manuel, 1991 (sha256 85eceba6…), p. PDF 16 (impr. 2-8) : le dessin donne l'ordre et la position des touches. Écart : il n'est pas coté ; les largeurs restent [F] dans `Osk.cpp`, à trancher par une photo cotée du clavier. Reste à confronter les glyphes hors Keytbl à la fonte du TOS. |
| Aspect.cpp 11 | 1 | Relever les fréquences et zones actives dans les éditions pertinentes des normes vidéo. |
| MidiAcia.hpp 92 | 1 | Retrouver le paragraphe électrique de la spécification MIDI et mesurer un octet complet sur le câble. |
| CdImage.cpp 5 | 1 | Vérifier la syntaxe des pistes et index sur le manuel CDRWIN daté et un couple BIN/CUE produit par cette version. |
| EscpPrinter.cpp 222, 445 | 2 | Identifier modèle, table italique et format des caractères téléchargés dans un manuel ESC/P. Imprimer une planche de contrôle. |
| HayesModem.cpp 7, 118, 249, 397, 428, 439 et HayesModem.hpp 118 | 7 | Fixer le modèle de référence, vérifier A/S0, prise de ligne, DTR, annulation de D et garde de l'échappement sur manuel et traces série. Mesurer la cadence de sonnerie séparément pour le réseau choisi. |
