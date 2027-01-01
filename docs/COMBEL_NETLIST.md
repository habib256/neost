# COMBEL du Falcon : ce que dit la netlist

Le COMBEL (Atari C302995) réunit la MMU, le décodage, les horloges, les interruptions et le blitter du Falcon030.
Ijor en a publié la netlist, transistor par transistor, d'après des photos de la puce
([Atari-Forum p504492](https://www.atari-forum.com/viewtopic.php?p=504492#p504492), C302995 v0.1, novembre 2026).
Le code la cite « @ v0.1 ». `tools/combel_sim.cpp` la simule avec les GAL de la carte et un 68030 réduit à son cycle de bus.

[D] Reconstruction d'ijor : `CombelSpiceNetlist.sp:1-178`, archive SHA-256
`108664663eede03769fa3662a2f2531af98592bb97727a086502cf9d6ddb386d`. Le relevé local compte 41 406 transistors dans le fichier.
Les dimensions et modèles SPICE sont génériques.

La netlist reste hors Git, dans `extern/datasheets/atari-forum/10-Falcon-VIDEL-Combel/p504492/`.
`combel-brochage.tsv` (dans `extern/datasheets/atari-forum/15-Falcon-bus/`) associe les 208 broches aux 150 ports du
sous-circuit, alimentations regroupées ; [repères de broches pour les captures](ATARI_FORUM_MESURES.md#accès-ram).

```sh
c++ -O2 -std=c++17 tools/combel_sim.cpp -o /tmp/combel_sim
/tmp/combel_sim CombelSpiceNetlist.sp timing 25      # aussi : berr, regs, watchdog, blitter, keyclock
```

## Grade

**[D]**, comme toute reconstruction. Elle passe avant Hatari, car elle vient de la puce elle-même. Quatre relevés sur de vrais Falcon la
contrôlent :

| Relevé [A] | Netlist |
|---|---|
| Carte des erreurs de bus en lecture, `fal_n_b.txt` et `fal_c_b.txt` (archive de Hatari) | Identique dans les deux modes de bus, pour ce que le COMBEL décode seul |
| ST-RAM à 4 horloges, redpixel ([p484120](ATARI_FORUM_MESURES.md#accès-ram)) | 4 |
| ROM à 5 horloges d'origine : [E] faute de page rouverte : exxos, « Falcon ROM Wait States », 2018, Falcon de série sous TOS 4.04, GEMBench 5 (8,235 s avec l'attente, 6,935 s sans, [cycles de bus du 68030](FALCON_BRINGUP.md#cycles-de-bus-du-68030) ; la page d'exxos n'est pas archivée sous `extern/`, chiffres repris du commentaire de `bus030Clocks`) ; durée sur le bus, redpixel, capture ID 7, relecture consignée dans le même commentaire (`Cpu68k.cpp`, `bus030Clocks`) | 5 |
| Blitter : 5 horloges de BGACK↓ au premier AS↓, redpixel, captures ID 16 et 17 ([prise et restitution du bus](BUS_FALCON_MESURES.md#prise-et-restitution-du-bus)) | 5 |

Le relevé ne confirme pas tout : redpixel mesure **5 horloges par accès du blitter**, la simulation en donne 4. Elle compte un
pas par étage de transistors, sans temps réel. Un retard proche d'une demi-horloge peut donc décaler un résultat
d'une horloge. NeoST garde la mesure. Le temps réel des portes séparerait 4 et 5 horloges : voir l'item « Blitter du Falcon :
départ et 8 MHz » du [TODO](../TODO.md).

## Durée d'un cycle de bus

En horloges du 68030, d'un AS↓ au plus proche suivant, `$FF8006` = `$16`.

| Adresse | 16 MHz | 8 MHz |
|---|---|---|
| ST-RAM | 4 | 4 ou 6 |
| ROM | 5 | 4 |
| Cartouche `$FA0000` | 6 | 4 |
| COMBEL, VIDEL, manettes, IDE, blitter | 4 | 4 |
| PSG, horloge `$FF8960`, SCC | **10** | 6 |
| ACIA, lecture / écriture | 7 à 14 / 6 à 13 | selon la phase |
| MFP | 10 à 13 | 6 ou 7, une de plus en écriture |

L'attente du PSG vaut pour **chaque cycle**, en lecture comme en écriture. Le MFP n'est pas dans la netlist : son temps de réponse vient de la
trace de Dio sur un STFM ([A], [Attente du MFP sur STFM](ATARI_FORUM_MESURES.md#attente-du-mfp-sur-stfm)).

## Erreurs de bus

- Une adresse que le COMBEL sait vide répond en 6 horloges. [D] Netlist @ v0.1, mode `timing` du simulateur (`Cpu68k.cpp`, `faultOrHalt`).
- Une adresse du SDMA sans réponse attend le chien de garde : 256 horloges, soit 16 µs. Le bit 7 de `$FF8007` double ce délai.
  [D] Netlist @ v0.1, mode `watchdog`. [A] rapporté, czietz, sur son Falcon : le bit 7 fixe la durée de ce délai, sans valeur donnée
  ([p484249](https://www.atari-forum.com/viewtopic.php?p=484249#p484249)).
  [B] Atari, `F03021.TXT` (18 septembre 1992), § 2.1.5.3 : « 16 micro seconds (programmable to 32usec) ».
- Les écritures suivent le même décodage que les lectures, sauf l'**octet impair des ACIA** (`$FFFC01`, `03`, `05`, `07`), qui faute. La GAL U62
  ne baisse `/LDS` et `/UDS` ensemble qu'en lecture. [D] Équations de U62 relevées par L. Amsdon (`U62.LCI` dans `F030_GALs_Amsdon.zip`,
  SHA-256 `45f563b9…`) : `/UDS` = `/DS030` avec `A0` à 0 ou en lecture, donc seul `/LDS` tombe pour un octet impair écrit.
  [D] Le COMBEL ne sélectionne les 6850 que sur `/UDS` : commentaire de `busFaultNSlow` (`Bus.cpp`), qui cite la netlist @ v0.1.
  [F] Aucun mode de `tools/combel_sim.cpp` n'écrit un octet impair : tranché par un essai `bus($FFFC01, écriture, voie impaire)` ajouté au simulateur.
- Bit 5 de `$FF8007` à 0 (mode de bus STE) : plus aucune erreur immédiate. Écrire en ROM, au-delà de la RAM ou sous `$800` en mode
  utilisateur est acquitté sans effet. [A] czietz observe la même chose
  ([p484168](https://www.atari-forum.com/viewtopic.php?p=484168#p484168)).

## Registres

- **`$FF8007`** : `/RESET` n'en garde que le bit 6, la mise sous tension efface tout. Le Falcon part donc à 8 MHz et en mode de
  bus STE. [D] Netlist @ v0.1, mode `regs` : `$40` après `/RESET`, `$00` après `/POR`
  (`Bus.cpp`, `resetFalconIo`). [C] TOS 4.04 pose `$25` aussitôt (`$E0008E`, `ori.b #$25,$FFFF8007.w`, octets `00 38 00 25 80 07`). Le bit 3 coupe le blitter, qui ne
  répond plus : [D] netlist @ v0.1 ; [A] czietz ([p484169](https://www.atari-forum.com/viewtopic.php?p=484169#p484169)).
- **Ponts de `$FF8006`** : le COMBEL les copie au passage de chaque lecture du registre. Bit 0 : une attente en RAM. Bits 3-2 : `01`
  donne 5 horloges en ROM, `10` en donne 6, `00` et `11` 4. C'est la liaison que le schéma ne montre pas.
  [D] Netlist @ v0.1, mode `timing` (`Bus.cpp`, `rdFalconCfg`).
- **`$FF8001`** relit 4 bits. **`$FF800C`** a un bit inconnu de la documentation, effacé par `/RESET`, d'effet non trouvé.
  [D] Netlist @ v0.1, mode `regs` pour les bits présents ; aucun commentaire du code ne porte ces deux relevés, et ce mode
  n'imprime pas `$FF800C` après `/RESET` : à rejouer avant de s'y appuyer. [E] « La documentation » n'est pas nommée : à remplacer par le titre et le § consultés.
- **`$FF8210`** a 10 bits et `$FF820E` 9. Les adresses vidéo : bit 0 de la base et bits 1-0 du compteur toujours à 0.
  [D] Netlist @ v0.1, mode `regs` (`Videl.cpp`, `write8` : dix bascules pour `$FF8210`, octets de la base et du compteur ;
  aucun commentaire du code ne porte les 9 bits de `$FF820E`).
- `/RESET` efface la base vidéo, l'offset et la largeur, pas les registres du blitter. [D] Commentaire de `Videl::reset` (`Videl.cpp`), qui cite
  la netlist @ v0.1 pour `$FF8200-$FF8203` et `$FF820D-$FF8211`. Blitter : aucun commentaire du code. [F] Le mode `regs` ne relit que
  `$FF8006` après `/RESET` : tranché par une relecture de ces registres vidéo et de ceux du blitter après `/RESET`, ajoutée à ce mode.

## Base vidéo et interruptions

- **La base est prise à la première rafale de la trame**, au premier VREQ qui suit VINT. Une base écrite n'importe quand avant la première
  ligne affichée vaut pour cette image. Un compteur écrit dans cet intervalle est écrasé. [D] Commentaire de `beforeFirstFetch`
  (`Videl.cpp`), qui cite la netlist @ v0.1. [F] Aucun mode de `tools/combel_sim.cpp` ne pilote VINT ni VREQ : tranché par un mode qui
  écrit la base entre VINT et le premier VREQ, puis relit le compteur. Falcon_MiSTer la prend au repli du compteur vertical
  ([D] `rtl/falcon/falcon_videl.sv:119`, `:763-764` et `:906-908` @ 55f6a48f, extrait archivé dans
  `extern/datasheets/atari-forum/20-VIDEL/` ; le code cite la révision 03d7ec28, absente de `extern/`), Hatari à la VBL
  ([D] Hatari `src/video.c:4674-4675` et `:5084`, `src/falcon/videl.c:691-696` @ 36a8acf0).
- **Chaque ligne se lit par mots longs entiers.** `$24454` et `$24456` lisent les mêmes adresses, en même nombre. Le bit 1 ne sert
  qu'au cumul d'une ligne à l'autre, quand la largeur est impaire. [F] Reste le VIDEL, absent de cette netlist : il voit aussi
  l'écriture de la base et pourrait jeter le premier mot.
- **VBL et HBL partent du front descendant** de VINT et de HINT. L'acquittement les efface, même si la broche reste basse.

## Horloge du clavier

`KHZ500W`, l'horloge de l'ACIA du clavier, s'arrête à l'état haut quand `TOK` et `TXD` sont tous deux à 0. Le bit de départ d'un octet
attend donc que le clavier lève `TOK`. NeoST ne le modélise pas : voir l'item « ACIA clavier du Falcon : horloge retenue (TOK,
KHZ500W) » du [TODO](../TODO.md).
