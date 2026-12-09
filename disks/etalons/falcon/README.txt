Démos Falcon030 de la page web — 10 décembre 2026

Quatre productions de la scène, freeware, choisies parmi les démos Falcon les mieux
notées sur pouet.net et validées à l'œil par l'auteur dans NeoST le 2026-12-09/10.
Archives ORIGINALES, octets inchangés : la page web les sert à côté de index.html
(wasm/demos/) et les charge en C: (GEMDOS) seulement quand on lance la démo ; le
programme démarre par le bureau d'EmuTOS (autostart).

Configuration jouée : Falcon030 16 MHz, moniteur RGB, EmuTOS 512 Ko (etos512us.img).

| Archive          | Démo                 | Groupe, année         | RAM    | Programme      |
|------------------|----------------------|-----------------------|--------|----------------|
| sono1_2.zip      | Sonolumineszenz 1.2  | Avena, 1997           | 4 Mio  | SL1_2.PRG      |
| Lockup_v13.zip   | Lockup 1.3           | Mystic Bytes, 2018    | 14 Mio | DEMO.TOS       |
| BEAMS_V01.ZIP    | Beams                | tSCc, 2005            | 4 Mio  | BEAMS.PRG      |
| ELECTRIC.ZIP     | Electric Night       | Dune, 2016            | 4 Mio  | ELECTRIC.PRG   |

Lockup exige 14 Mio sous EmuTOS : avec 4 Mio, EmuTOS (plus gourmand que TOS 4.04) ne
lui laisse pas assez de mémoire et la démo rend la main sur un écran blanc.
Sonolumineszenz attend Espace sur son écran-titre.

Sources et SHA-256 (les mêmes que docs/TEST_SOFTWARE.md § Démos Falcon et TT) :
sono1_2.zip     http://no-fragments.atari.org/no_fragments_04/archive/demos/avena/sono1_2.zip
                46553d544df743be2bb6b5cd471a03c6bb5ba270888d11f4e1ea3dab0480b4f8
Lockup_v13.zip  http://files.dhs.nu/files_demo/Lockup_v13.zip
                27fb4a54c12f33eadef553ce146574358ec847bbe7bb0823af7e171c56b3fe58
BEAMS_V01.ZIP   https://ftp.untergrund.net/users/ltk_tscc/fujiology/FALCON/TSCC/BEAMS_V01.ZIP
                80b7a9c063b06f11bc4a21bc1e7b97f2f6ee9136a57b42831bf567bd90e857f8
ELECTRIC.ZIP    https://ftp.untergrund.net/users/ltk_tscc/fujiology/FALCON/DUNE/ELECTRIC.ZIP
                e74a0daaafb7abc4df1d0fe2c2cf7d9f2b56649fc0ebf6e0d7560e9820274b1a

Défauts corrigés pour elles le 2026-12-09 (CHANGELOG.md, docs/CASE_STUDIES.md) : aspect des
modes à lignes doublées (Sonolumineszenz), VBL du VIDEL au VBB (Sonolumineszenz, Electric
Night), attente du blitter par le 68030 (Beams).

La validation est visuelle et de non-régression ; elle ne prouve pas le rendu matériel.
