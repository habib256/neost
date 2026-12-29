# Réception synchrone du 68901 sur ST et STE

**État du 29 décembre 2026**. Sonde vérifiée sous EmuTOS dans NeoST.
Aucune mesure sur carte pour le moment.

## Ce que les manuels permettent de décider

- [B] Motorola MC68901, janvier 1984, § 6.1.2 et fig. 6-2, p. 6-2 et 6-3
  (`MC68901_Jan84.pdf`, SHA-256 `5441a092562cc5b55bb167298030647622132e0061c0be8d976e25fb60ba959c`).
  UCR=$80 sélectionne huit bits synchrones, sans parité, horloge divisée par 16.
  La fig. 6-4 p. 6-7 décrit le bouclage H=L=1 de l’horloge et des données.
- [B] SGS-Thomson MK68901, décembre 1988, p. 15-16
  (`MK68901.pdf`, SHA-256 `8a032fa12da2d0e15fb9f4ca8747d96fffb3d07321d55099464f8a00086a8c9b`).
  La première correspondance en recherche pose F/S et déclenche Sync Found sans
  remplir UDR. Le bit M désigne une correspondance dans le tampon de réception.

Deux questions restent au grade [F].

1. **Quel niveau de SS élimine les répétitions ?** La fig. 6-3 p. 6-5 de Motorola
   indique zéro, SGS indique un. Examiner BF et l’interruption au deuxième $16.
2. **Une donnée différente remet-elle le récepteur en recherche ?** La même figure
   cite une différence comme cause d’effacement de F/S. La description du
   compteur de longueur au § 6.1.2 et chez SGS laisse penser que le récepteur
   reste aligné. Lire F/S après $42 et vérifier si $43 arrive dans UDR.

## Relever les registres

Avec les outils GNU `m68k-elf-as`, `m68k-elf-objdump` et `m68k-elf-objcopy` installés,
exécuter `python3 tools/make_mfp_sync_probe.py`. Le dossier
`tests/out/mfp_sync_probe/` contient `MFPSYNC.PRG` et une image FAT12 de 720 Kio
`MFPSYNC.ST` avec le même programme dans AUTO.

Sur ST ou STE, démarrer à froid sans accessoire ni pilote série, Timer D configuré
pour 9 600 bauds. Débrancher le périphérique série. La boucle est interne.
La sonde prend temporairement la main sur l’USART, efface les interruptions
série pendantes et ne préserve pas les octets en transit. Elle ne modifie pas
le Timer D. Photographier les deux lignes, noter modèle, révision de carte,
marquage du MFP et version du TOS, puis appuyer sur une touche et redémarrer.

Pour chaque valeur de SS, le programme remet RE à zéro, écrit SCR=$16,
arme les deux canaux RX et commence en recherche. Il charge $16, $16, $42, $43
à la suite. BE marque le passage du mot suivant dans le registre à décalage.
TE est coupé après le chargement du dernier mot, dont la fin est repérée par END.
Le programme lit RSR, puis IPRA masqué par $18, puis UDR si BF est levé,
et efface les deux requêtes RX avant le mot suivant.

## Contrôle dans NeoST

EmuTOS 192 UK sur ST et 256 UK sur STE, configuration 512 Kio, 68000 Moira.
Chaque colonne donne RSR, IPRA et UDR en hexadécimal. FF dans la troisième
position indique une lecture omise. Un groupe FF FF FF indique un délai dépassé.

| SS | Premier $16 | Deuxième $16 | $42 | $43 |
|---|---|---|---|---|
| 0 | 09 08 FF | 8D 10 16 | 89 10 42 | 89 10 43 |
| 1 | 0B 08 FF | 0B 00 FF | 8B 10 42 | 8B 10 43 |

Si la première colonne ne montre pas Sync Found, vérifier l’horloge et
l’acquisition avant d’interpréter les trois autres. Cette expérience ne mesure
ni le décalage initial en bits ni la réception avec erreur de parité.
