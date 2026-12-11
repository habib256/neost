NemBench 2.1 (Douglas Little) — versionné le 10 décembre 2026

Profileur CPU/FPU/mémoire de Douglas Little (« Doug @ BSS », Black Scorpion Software),
distribué dans le « MC68040 ToolKit » (Afterburner040, Titan Designs). Archive ORIGINALE,
octets inchangés.

Auteur et licence : « MC68040 ToolKit - copyright (c) 1996-7 Douglas Little », freeware offert
par l'auteur sur sa page « Doug's Downloadables » (1997), sans licence écrite. Règle du projet
NeoST (2026-12-10) : sans licence déclarée, redistribution SANS MODIFICATION et AVEC
ATTRIBUTION. Ne pas retoucher ni réempaqueter ; citer Douglas Little.

| Fichier   | Source | SHA-256 |
|-----------|--------|---------|
| TK505.ZIP | CD Fujiology Archive v1.0, !FALCON/!BONUS/UTILITY/TK505.ZIP, via https://discmaster.textfiles.com/file/12732/fujiology_archive_v1_0.iso/%21FALCON/%21BONUS/UTILITY/TK505.ZIP | 26728a6db0dc6412f676f428a3a4219dc348fc2a8b8e546cbbab18e3ea4e9913 |

Binaire de référence : TK505/UTILS/PROFILER/NEMBENCH.PRG, 10596 octets, 1996-12-21, CRC
fe66569a (le même que dans le ToolKit 4.09 du CD STraTOS 1). Doc : NEMBENCH.TXT. Il compare
« with a stock Falcon030 », en ST haute monochrome (640×400×2) : la référence d'un Falcon de
série est intégrée au binaire.

Relevés publiés sur le fer ([A] tiers, atari-forum) : Falcon de série de Xerus, p=212022, RGB 640 × 400 dans les deux modes
(ST-RAM 5,475 / 6,660 / 3,336 Mo/s en 2 couleurs, 4,113 / 4,983 / 2,501 en True Color) ; TT de
dexterslab (t=17970 p=155683), lp et Moulinaie (p=211597, p=211677) : ST-RAM 7,867 / 7,867 /
3,947 ; tableau de Cyprian, p=463169. Le « Falcon 030/16 5.345/6.488 » de ce tableau vient d'un
Falcon à carte Magnum (qq1975b, p=234074) : pas un Falcon de série.

Usage : python3 tools/run_nembench.py [--strict]
