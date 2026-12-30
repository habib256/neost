# COMBEL du Falcon : ce que dit la netlist

Le COMBEL (Atari C302995) réunit la MMU, le décodage, les horloges, les interruptions et le blitter du Falcon030.
Ijor en a publié la netlist, transistor par transistor, d'après des photos de la puce
([Atari-Forum p504492](https://www.atari-forum.com/viewtopic.php?p=504492#p504492), v0.1, SHA-256 `108664663eede037…`).
Le code la cite « @ v0.1 ». `tools/combel_sim.cpp` la simule avec les GAL de la carte et un 68030 réduit à son cycle de bus.

La netlist reste hors Git, dans `extern/datasheets/atari-forum/10-Falcon-VIDEL-Combel/p504492/`.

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
| ROM à 5 horloges d'origine, exxos | 5 |
| Blitter : 5 horloges de BGACK↓ au premier AS↓, redpixel ([mesures](BUS_FALCON_MESURES.md)) | 5 |

Le relevé ne confirme pas tout : redpixel mesure **5 horloges par accès du blitter**, la simulation en donne 4. Elle compte un
pas par étage de transistors, sans temps réel. Un retard proche d'une demi-horloge peut donc décaler un résultat
d'une horloge. NeoST garde la mesure.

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
trace de Dio sur un STFM ([A], `docs/ATARI_FORUM_MESURES.md`).

## Erreurs de bus

- Une adresse que le COMBEL sait vide répond en 6 horloges.
- Une adresse du SDMA sans réponse attend le chien de garde : 256 horloges, soit 16 µs. Le bit 7 de `$FF8007` double ce délai.
  [B] Atari, `F03021.TXT` (18 septembre 1992), § 2.1.5.3 : « 16 micro seconds (programmable to 32usec) ».
- Les écritures suivent le même décodage que les lectures, sauf l'**octet impair des ACIA** (`$FFFC01`, `03`, `05`, `07`), qui faute. La GAL U62
  ne baisse `/LDS` et `/UDS` ensemble qu'en lecture.
- Bit 5 de `$FF8007` à 0 (mode de bus STE) : plus aucune erreur immédiate. Écrire en ROM, au-delà de la RAM ou sous `$800` en mode
  utilisateur est acquitté sans effet. [A] czietz observe la même chose
  ([p484168](https://www.atari-forum.com/viewtopic.php?p=484168#p484168)).

## Registres

- **`$FF8007`** : `/RESET` n'en garde que le bit 6, la mise sous tension efface tout. Le Falcon part donc à 8 MHz et en mode de
  bus STE. TOS 4.04 pose `$25` aussitôt (`$E0008E`). Le bit 3 coupe le blitter, qui ne répond plus.
- **Ponts de `$FF8006`** : le COMBEL les copie au passage de chaque lecture du registre. Bit 0 : une attente en RAM. Bits 3-2 : `01`
  donne 5 horloges en ROM, `10` en donne 6, `00` et `11` 4. C'est la liaison que le schéma ne montre pas.
- **`$FF8001`** relit 4 bits. **`$FF800C`** a un bit inconnu de la documentation, effacé par `/RESET`, d'effet non trouvé.
- **`$FF8210`** a 10 bits et `$FF820E` 9. Les adresses vidéo : bit 0 de la base et bits 1-0 du compteur toujours à 0.
- `/RESET` efface la base vidéo, l'offset et la largeur, pas les registres du blitter.

## Base vidéo et interruptions

- **La base est prise à la première rafale de la trame**, au premier VREQ qui suit VINT. Une base écrite n'importe quand avant la première
  ligne affichée vaut pour cette image. Un compteur écrit dans cet intervalle est écrasé. Falcon_MiSTer la prend au repli du compteur
  vertical, Hatari à la VBL.
- **Chaque ligne se lit par mots longs entiers.** `$24454` et `$24456` lisent les mêmes adresses, en même nombre. Le bit 1 ne sert
  qu'au cumul d'une ligne à l'autre, quand la largeur est impaire. [F] Reste le VIDEL, absent de cette netlist : il voit aussi
  l'écriture de la base et pourrait jeter le premier mot.
- **VBL et HBL partent du front descendant** de VINT et de HINT. L'acquittement les efface, même si la broche reste basse.

## Horloge du clavier

`KHZ500W`, l'horloge de l'ACIA du clavier, s'arrête à l'état haut quand `TOK` et `TXD` sont tous deux à 0. Le bit de départ d'un octet
attend donc que le clavier lève `TOK`. NeoST ne le modélise pas : l'état de `KROK` au connecteur du clavier reste à relever.

## Ce qui reste ouvert

- La phase de CLK4 et d'ECLK face au processeur, à la mise sous tension.
- Le temps réel des portes, qui séparerait 4 et 5 horloges pour le blitter.
