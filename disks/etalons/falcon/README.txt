Démos Falcon030 de référence — 10 décembre 2026, Enraged ajoutée le 30

Cinq productions de la scène, freeware, choisies parmi les démos Falcon les mieux
notées sur pouet.net. Les quatre premières ont été validées à l'œil par l'auteur dans
NeoST le 2026-12-09/10, le plasma d'Enraged comparé à la vidéo d'un vrai Falcon
(https://www.youtube.com/watch?v=Jes9K8n7sYs) le 2026-12-30.
La page web propose Sonolumineszenz, Lockup, Electric Night et Enraged. Elle charge leur
archive originale en C: (GEMDOS) au lancement. Beams reste dans le corpus natif.

Configuration jouée : Falcon030 16 MHz, moniteur RGB, EmuTOS 512 Ko (etos512us.img).

| Archive          | Démo                 | Groupe, année         | RAM    | Programme      |
|------------------|----------------------|-----------------------|--------|----------------|
| sono1_2.zip      | Sonolumineszenz 1.2  | Avena, 1997           | 4 Mio  | SL1_2.PRG      |
| Lockup_v13.zip   | Lockup 1.3           | Mystic Bytes, 2018    | 14 Mio | DEMO.TOS       |
| BEAMS_V01.ZIP    | Beams                | tSCc, 2005            | 4 Mio  | BEAMS.PRG      |
| ELECTRIC.ZIP     | Electric Night       | Dune, 2016            | 4 Mio  | ELECTRIC.PRG   |
| ENRAGE.ZIP       | Enraged              | Avena & Digital Chaos, 1995 | 4 Mio | AVENA_DC.PRG |

Lockup exige 14 Mio sous EmuTOS : avec 4 Mio, EmuTOS (plus gourmand que TOS 4.04) ne
lui laisse pas assez de mémoire et la démo rend la main sur un écran blanc.
Sonolumineszenz attend Espace sur son écran-titre, Enraged sur son écran de texte.

Sources et SHA-256 (les mêmes que docs/TEST_SOFTWARE.md § Démos Falcon et TT) :
sono1_2.zip     http://no-fragments.atari.org/no_fragments_04/archive/demos/avena/sono1_2.zip
                46553d544df743be2bb6b5cd471a03c6bb5ba270888d11f4e1ea3dab0480b4f8
Lockup_v13.zip  http://files.dhs.nu/files_demo/Lockup_v13.zip
                27fb4a54c12f33eadef553ce146574358ec847bbe7bb0823af7e171c56b3fe58
BEAMS_V01.ZIP   https://ftp.untergrund.net/users/ltk_tscc/fujiology/FALCON/TSCC/BEAMS_V01.ZIP
                80b7a9c063b06f11bc4a21bc1e7b97f2f6ee9136a57b42831bf567bd90e857f8
ELECTRIC.ZIP    https://ftp.untergrund.net/users/ltk_tscc/fujiology/FALCON/DUNE/ELECTRIC.ZIP
                e74a0daaafb7abc4df1d0fe2c2cf7d9f2b56649fc0ebf6e0d7560e9820274b1a
ENRAGE.ZIP      https://ftp.untergrund.net/users/ltk_tscc/fujiology/FALCON/AVENA/ENRAGE.ZIP
                8e8f556e43e6cb0b1486021fd442cd9fcce58117a51b634fe69064c976be4967

Défauts corrigés pour elles le 2026-12-09 (docs/archive/CHANGELOG_0.7.md, docs/CASE_STUDIES.md) : aspect des
modes à lignes doublées (Sonolumineszenz), VBL du VIDEL au VBB (Sonolumineszenz, Electric
Night), attente du blitter par le 68030 (Beams).

La validation est visuelle et de non-régression ; elle ne prouve pas le rendu matériel.

Doom shareware 1.9 dans BadMooD 2.01 — profil DFB1 à 50 MHz, VGA, EmuTOS
512 Ko, 14 Mio de ST-RAM et 64 Mio locaux. Le lien ?demo=doom démarre le
Falcon à froid. EmuTOS lance C:\BADMOOD.TOS, qui affiche son illustration
d’origine. Échap ouvre le menu de Doom shareware.
Le disque contient le DOOM1.WAD original et sa notice, le moteur DFB1 adapté,
les ressources de titre, d’intermission (INT1 à INT9 en 320 et 384, fin de niveau) et de
musique de BadMooD extraites de BM102U.WAD, les
tables de couleur et le cache de Hangar (dossier BMC/0202E329 : le nom suit
les lumps des deux WAD, voir BMC_HASH dans l’outil). Les pistes MIDI préconverties (NKT
et BNK) du titre et du premier épisode viennent du cache de BM201_base.zip.
Le port MIDI du Falcon envoie la musique au synthé General MIDI du lecteur
web. Pour réutiliser le cache des textures, exporter C: après le lancement
et passer l’archive à --drive-export lors de la reconstruction.

Reconstruction avec tools/make_badmood_shareware.py, dans l'ordre des arguments :
- BM201_base.zip et BM201_accel.zip de https://www.leonik.net/dml/sec_bm.py
- doom1.wad de doom-wad-shareware_1.9.fixed.orig.tar.gz
  https://deb.debian.org/debian/pool/non-free/d/doom-wad-shareware/
- notice de Doom (id Software) et autorisation de redistribution du WAD :
  https://metadata.ftp-master.debian.org/changelogs/non-free/d/doom-wad-shareware/doom-wad-shareware_1.9.fixed-5_copyright
- chemin de sortie : disks/etalons/falcon/doom-shareware.zip.

FreeMiNT 1.19 sur Falcon 68040 — ?demo=freemint. EmuTOS 512 Ko démarre le
disque IDE maître (48 Mio, FAT16) ; le chargeur AUTO lance MiNT, XaAES puis
TeraDesk. La démo utilise 32 MHz, 14 Mio de ST-RAM et 64 Mio de RAM rapide.
Pour reproduire le disque, décompresser l’archive tt_falcon_clones de la
révision 816d5f70 (URL et SHA-256 dans docs/TEST_SOFTWARE.md), puis lancer
python3 tools/make_hd_image.py DOSSIER FreeMiNT.ide --size-mb 48 --label FREEMINT --no-driver
et comprimer l’image avec gzip dans freemint-040.ide.gz.
