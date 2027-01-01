# MC6850 MIDI du ST, changements de format

[B] Motorola, *MC6850 Asynchronous Communications Interface Adapter*,
DS9493R4, 1985, p. 7–9, `extern/datasheets/MC6850.pdf`,
SHA-256 `294a8b9f557d03a2a7f4d736d060244f39216dad2d5479d2e47954feb4f34655`.

Le registre de contrôle à $FFFC04 choisit la longueur, la parité et les
stops par CR2–4. La fiche précise p. 8 que ces trois réglages prennent effet
immédiatement. Elle ne donne pas de chronogramme lors d’une écriture en
plein caractère. NeoST applique la nouvelle sélection aux fronts à venir.
Le pont MIDI hôte livre un octet à la date du dernier stop.

## Dix règles du MC6850 vérifiées par le banc : format, parité reçue, débordement

| Passe | Règle ou limite de la fiche | Contrôle du modèle |
|---|---|---|
| 1 | *Word Select Bits*, p. 8 | Les huit formats donnent 10 ou 11 bits avec le départ. Le banc couvre les trois diviseurs. |
| 2 | *Word Select Bits*, p. 8 et *Parity Error*, p. 9 | Avant le huitième bit utile du câble, 8N1 vers 7E1 remplace D7 par la parité paire des sept premiers bits. |
| 3 | Même sélection, sens inverse | Le passage de 7E2 à 8N2 récupère D7 du caractère engagé même si TDR contient déjà le suivant. |
| 4 | Ordre des bits, tableau 1 p. 7 | Après le huitième bit, une nouvelle sélection ne réécrit plus le bit sorti. La convention au front exact est précisée ci-dessous. |
| 5 | Nombre de stops, p. 8 | Passer de 8N1 à 8N2 avant le premier stop ajoute un temps de bit sans déplacer les fronts précédents. |
| 6 | Nombre de stops, p. 8 | Revenir à un stop avant le premier stop retire une période. Entre les deux stops, le choix de date reste à mesurer. |
| 7 | Diviseur et format, p. 8 | En passant de /16 8N1 à /64 7E2 au cycle 300 après le départ au cycle 256, il reste dix fronts. La fin tombe au cycle 10 540, puis le mot suivant au cycle 21 804. |
| 8 | *Receive Data Register*, tableau 1 p. 7 | RDR garde les sept données reçues. Une lecture ultérieure en huit bits ne transforme pas la parité en donnée. |
| 9 | *Parity Error*, p. 9 | PE appartient au caractère présent dans RDR. Un changement de parité ou la perte du caractère suivant ne recalcule plus PE. |
| 10 | *Receiver Overrun*, p. 8–9 | La lecture du caractère fautif retire PE et rend visible le débordement en attente. Le reset efface les erreurs. Une relecture à vide conserve la dernière donnée. |

Le [banc de formats](../tests/midi_tx_format_logic.cpp) croise les huit
formats initiaux, huit formats finaux, trois diviseurs et trois dates
(avant, sur et après le front de D7). À chaque fois, il vérifie l’octet, la
date et l’unicité de la livraison. Les sauvegardes v111 conservent aussi le
D7 initial et PE. Pour les anciennes versions, voir la [migration](../tests/previous_states/README.md).
Les tests de NeoST n’exigent pas de périphérique MIDI physique.

## Ce que le banc ne mesure pas

Item du [TODO](../TODO.md) : « ACIA MIDI ».

- [F] Quand écriture et front coïncident, NeoST sert le front avant le registre.
  Mesurer sur ST les transitions de MIDI OUT et le signal E du 6850, en décalant
  l’écriture de CR autour du neuvième front, départ inclus.
- [F] De 8N2 à 8N1 entre les deux stops, le modèle livre l’octet à l’écriture
  de CR. Vérifier sur ST la date du prochain départ avec TDR préchargé.
- [F] Le pont reçoit des octets 8N1 complets. Il ne voit ni la ligne basse d’un
  BREAK externe ni la position du prochain départ. Pour vérifier FE, envoyer
  deux caractères 8N1 contigus au récepteur configuré en 8E1 puis en 8O1,
  puis répéter en ajoutant une période de repos entre les caractères.
- [F] Pour contrôler la lecture de PE après suppression de la parité,
  provoquer une parité fausse en 7E1, passer en 8N1 et relever SR avant RDR.
  Le modèle conserve PE jusqu’à la lecture de RDR ou au reset.

## Comparaison avec Hatari

Le traitement du format par Hatari est décrit dans les
[écarts de l’ACIA, du clavier et du MIDI](HATARI_DIVERGENCES.md#6-acia-6850-ikbd-hd6301-midi--ikbdcpp-midiaciacpp--aciac-ikbdc-midic).
