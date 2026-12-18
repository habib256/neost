# NeoST Megademo · Iron Dawn

Édition graphique de la première NeoST Megademo, en hommage aux Bitmap Brothers. La musique YM2149, la chronologie de 10 min 20 et les routines animées de la première démo sont conservées.

## Lancement

Sur ST ou STE couleur, PAL, 1 Mo, monter une copie de la disquette dans le lecteur A et redémarrer. Laisser la disquette en place, le programme lit les illustrations sur des pistes fixes. Espace revient au bureau GEM. La lecture reprend en boucle après le générique.

## Les images

La pilote ouvre le cycle du bélier. Le cube des sommets, l’aigle du lac et la voiture de la corniche précèdent la forteresse volcanique. Le guerrier, le Manta et le micro en orbite conduisent à la forge et au casque du couchant. Ces illustrations ont été générées avec ImageGen. La disquette ne contient ni capture des jeux de référence ni ROM.

La pilote et les textures du cube utilisent une palette commune de seize couleurs. Les neuf interludes sont convertis en Spectrum 512. Les billes, le vortex et le ruban du bas ont aussi de nouvelles palettes. Le texte défilant présente l’hommage.

## Reconstruction dans le dépôt NeoST

Lancer `./build.sh` depuis neostmegademo-belier avec les dépendances de neostmegademo, ImageMagick 7 et patch. Le script applique edition.patch à une copie des sources dans build-belier et place la disquette dans out. Le banc de la copie se lance avec `cd ../build-belier && sh verify.sh ..`. Les contrôles de couleurs et de position du moniteur sont adaptés aux nouvelles illustrations. La comparaison de chaque pixel avec le décodage Spectrum 512 reste active.
