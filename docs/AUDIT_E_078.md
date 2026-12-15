# Audit des 41 annotations E de NeoST 0.7.7

Relecture du 15 décembre 2026 pour la 0.7.8. L'unité est le marqueur dans un commentaire,
pas le nombre de circuits concernés. Pour reproduire le décompte courant, lancer
`python3 tools/grade_census.py --json /tmp/grades.json`. Le point de départ reste
`tools/grade_baseline.json`. Aucune mesure sur Atari n'a été ajoutée.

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

Les vérifications suivantes sont à faire avant de changer le grade. Les lignes sont celles
du point de départ. Elles servent à retrouver la question, même si plusieurs commentaires
parlent du même signal.

| Fichier et lignes | Nombre | Question et pièce à obtenir |
| --- | ---: | --- |
| Videl.cpp 22, 248, 257, 261, 279 | 5 | Retrouver la description des bits et unités de HDB/HDE. Balayer les valeurs sur Falcon en modes compatibles et natifs, enregistrer les fronts et le début du premier pixel. Distinguer nom du bit et effet observé. |
| Videl.cpp 118 | 1 | Retrouver la version originale de RAM_DEBI.TXT et mesurer longueur et coût des rafales sur Falcon. |
| Videl.cpp 977 | 1 | Relever la polarité mono sur le connecteur avec une mire noire puis blanche. |
| Crossbar.cpp 817 | 1 | Comparer les registres avant et après reset sur Falcon, avant que le TOS ne les initialise. |
| Cpu68k.cpp 1386 | 1 | Recouper les numéros de broches JB01B du redessin avec un schéma Atari lisible ou une mesure de continuité. |
| Machine.hpp 200, 959 | 2 | Vérifier le brochage du port cartouche sur schéma Atari et le niveau BUSY au repos dans le manuel de l'imprimante. |
| YM2149.hpp 249 | 1 | Mesurer la sortie au repos et pour trois codes fixes du convertisseur. Distinguer polarité et réseau de résistances. |
| CartridgeKey.cpp 61 | 1 | Retrouver le relevé TPH et contrôler la séquence FEEDB1 sur la cartouche. |
| MachinePresets.cpp 5, 9, 18, 21, 97 | 5 | Catalogues Atari datés pour les capacités ST et TT, notices de montage des FPU Mega STE et SFP004, ROM identifiées par famille et marché pour les TOS livrés. |
| StKeyboardLayout.cpp 23, Osk.cpp 9, 162 | 3 | Mesurer les deux représentations sur une photo cotée du clavier. Pour les caractères hors Keytbl, confronter les glyphes à la fonte du TOS identifiée par version et adresse. |
| Aspect.cpp 11 | 1 | Relever les fréquences et zones actives dans les éditions pertinentes des normes vidéo. |
| MidiAcia.hpp 92 | 1 | Retrouver le paragraphe électrique de la spécification MIDI et mesurer un octet complet sur le câble. |
| CdImage.cpp 5 | 1 | Vérifier la syntaxe des pistes et index sur le manuel CDRWIN daté et un couple BIN/CUE produit par cette version. |
| EscpPrinter.cpp 222, 445 | 2 | Identifier modèle, table italique et format des caractères téléchargés dans un manuel ESC/P. Imprimer une planche de contrôle. |
| HayesModem.cpp 7, 118, 249, 397, 428, 439 et HayesModem.hpp 118 | 7 | Fixer le modèle de référence, vérifier A/S0, prise de ligne, DTR, annulation de D et garde de l'échappement sur manuel et traces série. Mesurer la cadence de sonnerie séparément pour le réseau choisi. |
