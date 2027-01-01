# Réception synchrone du 68901 sur ST et STE

Sonde vérifiée sous EmuTOS dans NeoST. Aucune mesure sur carte pour le moment :
reste à faire dans l’item « USART synchrone du 68901 : relevé sur carte » du
[TODO § 3.2 MFP 68901](../TODO.md#32-mfp-68901).

## Ce que les manuels permettent de décider

- [B] Motorola MC68901, janvier 1984, § 6.1.2 et fig. 6-2, p. 6-2 et 6-3
  (`extern/datasheets/MC68901_Jan84.pdf`, SHA-256 `5441a092562cc5b55bb167298030647622132e0061c0be8d976e25fb60ba959c`).
  UCR=$80 sélectionne huit bits synchrones, sans parité, horloge divisée par 16.
  La fig. 6-4 p. 6-7 décrit le bouclage H=L=1 de l’horloge et des données.
- [B] SGS-Thomson MK68901, décembre 1988, p. 15-16
  (`extern/datasheets/MK68901.pdf`, SHA-256 `8a032fa12da2d0e15fb9f4ca8747d96fffb3d07321d55099464f8a00086a8c9b`).
  La première correspondance en recherche pose F/S et déclenche Sync Found sans
  remplir UDR. Le bit M désigne une correspondance dans le tampon de réception.
- [B] Mostek MK68901, décembre 1982, p. 12-13, la fiche du concepteur
  (`extern/datasheets/Mostek_MK68901_1982-12.pdf`, SHA-256 `3598c321d8530bcbbac26843dadeb308711463ce63e5130d576b226439b9ab15`).

Cette dernière fiche tranche deux points :

1. **Quel niveau de SS élimine les répétitions ?** Un. « If this bit is set to a one,
   data words that match the sync character will not be loaded into the receive
   buffer » (p. 13). SGS-Thomson dit de même dans ses deux fiches : [B] MK68901,
   décembre 1988, p. 15, déjà citée, et [B] TS68HC901, septembre 1992, p. 26/42
   (`extern/datasheets/TS68HC901_SGS-Thomson.pdf`, SHA-256
   `a093254c4c850aa05462bd8195244b76c4739d117813c487bbacb4da221b4d62`). La fig. 6-3
   p. 6-5 de Motorola, qui indique zéro, reste seule.
2. **Une donnée différente remet-elle le récepteur en recherche ?** Non. F/S ne retombe
   que par écriture ou par RE=0. M est remis à zéro « each time the word transferred to
   the receive buffer does not match the sync character » (p. 12), ce qui suppose que
   ces mots continuent d’arriver alignés. Écart entre fiches : [B] Motorola, fig. 6-3
   p. 6-5, et [B] TS68HC901, p. 26/42, rangent « Incoming word does not match
   synchronous character » parmi les causes de remise à zéro de F/S. Seul le relevé
   sur carte départagera.

Le relevé ci-dessous reste utile pour passer de [B] à [A]. NeoST suit déjà ces deux règles.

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
