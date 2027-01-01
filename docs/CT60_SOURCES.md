# CT60 et CT63 du Falcon030

Mesures, schémas, guides et routines du micrologiciel pour modéliser l’accélérateur CT60/CT63, que NeoST n’émule pas encore.
À ouvrir avant tout travail sur l’item du [TODO](../TODO.md) § 10, « Falcon à 68060 : socle
Moira puis CT60/CT63 ». Six parties : identifier la carte et ses révisions ; démarrage, plan
d’adresses, flash, SDRAM et horloge ; arbitrage du bus, chronogrammes de Czuba, blitter et
tampons de la VDI ; contrôleurs ABE-60 et SDR-60 ; tests du 68060 et du système ; cartes filles (CTPCI, SuperVidel, EtherNat).

Pour une première intégration, partir d’une **CT60 à oscillateur fixe, sans carte fille**.
Le démarrage du 68060, la lecture de la flash et la détection de la SDRAM se vérifient alors
séparément. C'est une proposition de banc [F].
L’[étude r9](archive/ETUDE_ACCELERATEURS_FALCON_040_060.md) décrit le travail sur le cœur 68060.

Collecte locale du 27 décembre 2026 dans `extern/datasheets/ct60/`, hors Git. Trois racines
de chemins :

| Racine | Contenu | Écrit ici |
|---|---|---|
| `ct60/` | Guides et schémas de Czuba (`CTHG.pdf`, `chg.pdf`, `chg_2010.pdf`, `CT63_schematics.pdf`) | nom de fichier nu des guides |
| `ct60/complements/` | Tout le reste. Ouvrir `index.html`. `sources.tsv` donne les URL, membres d’archives, transformations et empreintes SHA-256 entières. | **chemin sans préfixe** (`Czuba/…`, `CT60TOS/…`, `fronts.tsv`) |
| `ct60/controleurs/` | Matrices JEDEC d’ABE et de SDR. Ouvrir `index.html`. | préfixe `controleurs/` |

Certaines pages anciennes sont conservées sous forme de
texte avec leurs liens. Les répertoires de sources sont des sélections pour lecture.
Ils ne forment pas une distribution à compiler. Aucune ROM Atari n’est fournie.
Sept photos de Guillaume Tello ont des métadonnées EXIF tronquées. Les images se
décodent entièrement et les fichiers sont conservés en l’état.

Sauf mention contraire, les références à `sdram.S`, `xbios2.S`, `blitter2.S` et `ct60.h`
désignent [CT60TOS à la révision 8e23f74e](https://github.com/mikrosk/ct60tos/tree/8e23f74e74af9e2f4b4bf83533d247dcdaf10187/flash.tos),
copie locale `CT60TOS/flash.tos/` (`src/ct60tos/` pour les `.S`, `include/` pour les `.h`).

## Identifier la carte

| Pièce | Ce qu’elle permet de vérifier |
|---|---|
| [B] Czuba, [CT60, feuille 1](https://web.archive.org/web/20040625180227id_/http://www.czuba-tech.com:80/ct60/sheet1_HR.jpg), [feuille 2](https://web.archive.org/web/20040625184851id_/http://www.czuba-tech.com:80/ct60/sheet2_HR.jpg), [feuille 3](https://web.archive.org/web/20040626043934id_/http://www.czuba-tech.com:80/ct60/sheet3_HR.jpg), `Czuba-2002/sheet*_HR.jpg`, `b55b90cc…`, `f31c2ca2…`, `f54cfc07…` | Le 68060, SDR-60 et la barrette sur la première. ABE-60, 29F800 et interface Falcon sur la deuxième. Accélération de la carte mère sur la troisième. Empreintes des trois images recoupées avec le catalogue CDX. |
| [B] Czuba, [schéma CT63](https://mikrosk.github.io/ct60tos/ct60/CT63_schematics.pdf), 17 mars 2006, f. 1–3, `bc7431d8…` | Comparer les liaisons au connecteur et l’horloge avec la CT60. Le nom de fichier de CAO `CT60_3.sch` dans le PDF ne suffit pas à identifier la carte. |
| [B] [Guide CT60 et CTPCI](https://mikrosk.github.io/ct60tos/ctpci/CTHG.pdf) de Rodolphe Czuba, rév. 8.0, janvier 2012, `CTHG.pdf`, `1e935c0b…` | Référence des pages suivantes. Comparer les anciens CHG 1.6 (janvier 2002, `Czuba-2002/`), 5.2 (`chg.pdf`) et 6.3 (`chg_2010.pdf`) avant de reprendre une adresse. |
| [B] [CTCM](https://mikrosk.github.io/ct60tos/ct60/english/CTCM.htm) et CTHG p. 4, 10 | Le générateur programmable remplace l’oscillateur sur CT60. Le guide décrit une CT63 avec générateur intégré et sans port de mesure thermique CT60. |
| [B] [CT63 rév. 2022 de Centuriontech](https://centuriontech.eu/product/ct63-rev-2022/), page du fabricant, copie texte de la collecte `Centuriontech/CT63-2022.txt`, `a528a2f1…` | Le fabricant propose aussi une version à quartz fixe de 66 MHz, à côté du CTCM 66–110 MHz. Il signale l’omission de la mesure de température sur le lot décrit. Vérifier la population de la carte. |

Conserver aussi le type de 68060, la valeur du PCR, les versions ABE et SDR, la fréquence
du bus Falcon et le montage de son horloge. Les essais CT60e, les reconstructions CT63,
les cartes avec CTCM et les Falcon accélérés à 25 MHz demandent chacun une identification.
L’étiquette CT60e seule ne permet pas de choisir le décodage ou les temps d’attente.

## Démarrage et adresses

| Contrôle | Attendu et source |
|---|---|
| Sélection 030 ou 060 | [B] CTHG p. 3. En 030, la ROM du Falcon démarre et la flash est accessible dans l’espace 3. En 060 la flash remplace le TOS aux adresses de démarrage. La programmation passe par l’espace alternatif 3. Vérifier séparément les lectures et la programmation sur une copie de travail. |
| Carte mère | [B] CTHG p. 3. ST-RAM dans les 14 premiers Mio au maximum, flash sur `$00E00000–$00EFFFFF` et `$FFE00000–$FFEFFFFF`. Vérifier les alias par région. Un masque 24 bits sur le 060 rendrait notamment la SDRAM inaccessible. |
| Flash | [B] AMD Am29F800B, août 2000, sections *Autoselect* et *Command Definitions*, `Flash/`, `55a56734…`. [C] Le programmeur de CT60TOS reconnaît entre autres AMD `$0001:22D6` en haut et Fujitsu `$0004:2258` en bas, `flash.tos/include/flash.h:66–124`. Vérifier la géométrie des petits secteurs et le mode mot. |
| Barrette | [B] CTHG p. 3–5. Base `$01000000`, dernier octet `$04FFFFFF`, `$08FFFFFF`, `$10FFFFFF` ou `$20FFFFFF` pour 64, 128, 256 ou 512 Mio. Tester le premier octet hors barrette. |
| Horloge et SPD | [B] CTHG p. 4. Écrire à `$F0000000` ou `$F0400000` pour SCL à 0 ou 1, à `$F0800000` ou `$F0C00000` pour SDA à 0 ou 1. Lire `$F0000000` pour SCL sur D1 et SDA sur D0. [C] Adresses I²C sur 7 bits, SPD `$50`, Dallas `$58`, Cypress `$68/$69`. |
| Carte et extensions | [B] CTHG p. 4–5. La sélection du port IDE principal écrit à `$F3000000` ou `$F3800000`. L’arrêt ATX par `$FA800000` ne doit agir que sur la machine invitée. Les registres CTPCI à partir de `$E0000000` appartiennent à la carte fille. |

Attention à la liste générale `Registres/F30_REGS.txt`, v2.1, mars 2009, lignes
977–979, `ab71a66f…`. Elle place les registres de la carte dans `$FFF00000–$FFFBFFFF` [E] :
liste de seconde main, qui renvoie elle-même au guide (« SEE CHG for details »).
Pour le décodage, suivre les adresses détaillées du CTHG et les instructions de
CT60TOS : [B] CTHG p. 3–4, registres CT60/63 en `$F0000000–$FBFFFFFF`, dont `SDCNF` à
`$F2000000` ; [C] `sdram.S:156`, `_sdcnf` = `0xf2000000` (CT60TOS @ `8e23f74e`).
Un essai en écriture à `$F2xx0000` permet de distinguer les deux descriptions.

### Un identifiant de flash refusé

[A] Le [1er octobre 2022, foft sur Exxos](https://www.exxosforum.co.uk/forum/viewtopic.php?p=91633#p91633)
montre le marquage **M29F800FT** et le rejet de `$000122D6` par Flash Tool CT60/CTPCI
2.01 de janvier 2011. Photos dans `../exxos/CT63-CTPCI/p91633/` depuis la racine
`ct60/`. [B] La [fiche Micron M29F800FT/B](https://media.digikey.com/pdf/Data%20Sheets/Micron%20Technology%20Inc%20PDFs/M29F%28200,400,800,160%29F%28T,B%29_Rev.C,5,2018.pdf),
rév. B, février 2014, p. 1, `fd738ebf…`, indique bien fabricant `$0001` et composant
`$22D6` pour FT, `$2258` pour FB. Le même identifiant peut donc correspondre à
plusieurs marques.

[C] Dans [la révision 2.01](https://github.com/mikrosk/ct60tos/blob/3a61ace2c3759b77a5028dcb75fad6ec4c0e88d0/flash.too/src/flash060/flash.s#L464),
`flash.too/src/flash060/flash.s:464–469` n’a aucune entrée `$22D6`. La routine de paramètres
[plus récente](https://github.com/mikrosk/ct60tos/blob/8e23f74e74af9e2f4b4bf83533d247dcdaf10187/flash.tos/src/ct60tos/xbios2.S#L704)
de CT60TOS, `xbios2.S:704–718,799–826`, compare seulement le mot de poids faible et
prévoit pour `$22D6` une zone haute de 32, 8, 8 et 16 Kio. Tester en lecture l’identifiant
de la puce avant d’exercer ces deux chemins sur une image jetable. Le rejet par l’ancien
utilitaire est un résultat à conserver.

### CT60e et variantes du logiciel

`CT60e-JIL/` : dix-sept images du montage, de 2015 à la [carte de mars 2017](https://web.archive.org/web/20210712003744id_/http://jil.guru/32bit/CT60e/images/CT60e/IMG_20170303_200528.jpg),
empreintes SHA-1 conformes au catalogue CDX d’Internet Archive, dont la capture de
l’utilitaire de JIL qui affiche les sondes. Le protocole de lecture de ces sondes reste à
retrouver ([TODO](../TODO.md) § 10, sous « Falcon à 68060 : socle Moira puis CT60/CT63 »).

[C] Les [références données par MiKRO sur Exxos](https://www.exxosforum.co.uk/forum/viewtopic.php?p=91644#p91644)
permettent de distinguer trois versions avant de tester la programmation.

| Version | Différence à reproduire |
|---|---|
| [Outil de Willy](https://github.com/mikrosk/ct60tos/blob/277009cff1bccf6b05339bb52cf3bcd5f344d3c3/flash.too/src/flash060/flash.s#L298) | `flash.s`, lignes 298 et 468–475. La comparaison porte sur un mot. La seule entrée active est `$2258`. La copie locale identique se trouve dans `1.05-insane/flash.too/src/flash060/`. |
| [Modification des paramètres du TOS](https://github.com/mikrosk/ct60tos/commit/ff75ace263291f32f3902f5ba281ed8737578952) | `CT60e-Willy/flash.tos/src/ct60tos/xbios2.S`, lignes 708–714 et 792–793. La comparaison du seul identifiant de composant ne suffit toujours pas pour reconnaître `$22D6`. |
| [1.03f](https://github.com/mikrosk/ct60tos/releases/tag/1.03f) puis [3.00](https://github.com/mikrosk/ct60tos/releases/tag/3.00) | Le journal du 18 septembre 2026 annonce les secteurs en haut de flash, la détection EC/LC et l’absence d’effacement SDRAM au démarrage si le délai est nul. La 3.00 fondée sur cette version ajoute le XBIOS SuperVidel. Conserver le numéro de branche dans chaque résultat. |

### Détecter la SDRAM

[C] Dans `CT60TOS/flash.tos/src/ct60tos/sdram.S` (`3b90301e…`, CT60TOS @ `8e23f74e`), voir les lignes 65–68,
132–159, 5142, 5344–5482 et 5842–5848. Le micrologiciel écrit un long nul à
`$F2xx0000`. **C’est l’adresse qui configure SDR-60.** Le même octet `xx` est sauvegardé
dans `memctrl+1`. Une simple variable qui mémoriserait la donnée écrite perdrait le réglage.

| Bits de xx | Origine |
|---|---|
| 7–6 | Les paires d’octets SPD 3 et 4, en décimal (12,9), (12,10), (13,9) et (13,10), donnent respectivement 0, 1, 2 et 3. |
| 4 | L’octet 5 indique un ou deux rangs. Le bit vaut 1 pour deux. |
| 3–2 | La capacité en Mio vaut quatre fois l’octet 31 multiplié par le nombre de rangs. Les quatre tailles acceptées donnent les codes 0 à 3. |
| 0 | Masquer le bit 7 de l’octet 12. Le code 2 sélectionne le rafraîchissement court. Les codes 1 et supérieurs à 5 sont refusés. |

Deux cas synthétiques utiles, déduits de la routine [C], avec les autres champs valides
(octet 2 = 4, 6 = 64, 7 = 0, 8 = 1 et 17 = 4) et des valeurs SPD en décimal.

| SPD 3, 4, 5, 12, 31 | Résultat attendu de la routine |
|---|---|
| 12, 9, 1, 0, 16 | 64 Mio, écriture à `$F2000000` |
| 13, 10, 2, 2, 64 | 512 Mio, écriture à `$F2DD0000` |
| Même deuxième cas avec l’octet 12 à 1 | Retour −9, sans écriture de configuration par cette routine |

Ces champs servent à tester le décodeur. Ils ne constituent pas une image SPD complète.
[B] La fiche Micron de la barrette 168 broches MT16LSDT6464A, rév. D, mars 2005
(`Composants/Micron_MT16LSDT6464A.pdf`, `680ec994…`, p. 6–7, schémas fonctionnels à un
et deux rangs ; les tables de broches sont p. 2–5) complète le brochage. [B] CTHG p. 5 :
les 15,360 ou 7,680 µs, choisis par le bit `rfrt` d’après l’octet SPD 12, concernent la SDRAM
de l’accélérateur. Le [rafraîchissement de la carte mère](BUS_FALCON_MESURES.md) suit une autre cadence.

### Horloge programmable et remise à zéro

[B] [Didier Méquignon, montage de l’horloge CT60](https://storage.atari-source.org/atari/mirrors/didier.mequignon.free.fr/ct60/pclock.htm),
sections sur le réglage et l’initialisation. Le CTCM à Dallas DS1085Z-50 et le module
à Cypress CY27EE16 sont deux options distinctes. Sur une carte à oscillateur fixe,
vérifier le chemin d’absence de réponse sur le bus I²C. Sur les cartes équipées,
séparer la valeur appliquée, le contenu de l’EEPROM du générateur et les consignes
que le logiciel peut réappliquer au démarrage.

| Action sur le DS1085 | Résultat à observer avant une nouvelle programmation |
|---|---|
| Écrire MUX, DAC et OFFSET avec WC à 1 | La fréquence active change. La valeur de démarrage reste inchangée. |
| Réinitialiser le processeur sans couper l’alimentation | La fréquence active est conservée. |
| Couper puis rétablir l’alimentation | Le générateur recharge les réglages mémorisés. |
| Envoyer la commande `$3F` avec WC à 1 | Mémoriser DAC, OFFSET, ADDR, DIV et MUX. |
| Écrire ADDR, y compris pour passer WC à 1 | Le composant mémorise les cinq registres, indépendamment de WC. |

[B] Dallas, [DS1085](https://static.chipdip.ru/lib/208/DOC012208512.pdf), édition 051506,
p. 1, 3, 9–11 et 14, `034ca852…`. Avec WC à 0, l’écriture des registres est persistante
par défaut. [C] `sdram.S:65–109,5058–5139` (CT60TOS @ `8e23f74e`) distingue les lectures à un octet (ADDR et
OFFSET) de celles à deux octets. L’[utilitaire de configuration](https://github.com/mikrosk/ct60tos/blob/41cba8744db6622ec841ad608dd97eeee4fc6b75/cpx/src/ct60conf.cpx/ct60ctcm.c#L149)
lit puis règle WC avant le reste (`ct60ctcm.c:149–205`).

Ne pas confondre le générateur et le distributeur d’horloge IC3. [B] Le schéma CT63
de Czuba, 17 mars 2006, f. 1, `bc7431d8…`, indique un **CY2309SC-1H**. [B] Voir [Cypress 38-07140 rév. I](https://media.digikey.com/pdf/Data%20Sheets/Cypress%20PDFs/CY2305%2C09.pdf),
18 septembre 2008, p. 5 et 10, `1d97b430…`. La fiche du CY2309NZ conservée à côté
concerne une variante différente.

## Arbitrage et chronogrammes

[A] Rodolphe Czuba, [mesures publiées avec les schémas](https://mikrosk.github.io/ct60tos/ct60/english/technical.htm),
dossier `Czuba/ct60/Chronograms/`. Les 13 GIF incluent les deux sens de transfert de maîtrise,
le démarrage, les deux resets, la ST-RAM, le SDMA, le blitter et les acquittements d’interruptions.
`F030_Boot` et `F030_Blitter` sont explicitement en mode 030. Le montage exact et les versions
logiques de chaque mesure ne sont pas tous précisés. Les chronogrammes JPEG ABE et SDR sont
des schémas de conception [B].

Les pixels se mesurent depuis la gauche de chaque GIF. Les valeurs sont arrondies
à partir de la grille de 50 ns. `fronts.tsv` et `lecture-chronos.txt` donnent les repères.
Une ligne de curseur peut masquer un front. Les originaux priment sur la lecture automatique.

| Image et préfixe SHA-256 | Fronts visibles | Durée lue sur cet exemple |
|---|---|---|
| `Stram16.gif` `ce6f1de6…` | TS↓ → TA↓, x 51 → 389 puis 444 → 1230, 45 px par division | ≈ 376 puis 873 ns. Deux impulsions AS par transaction, avec un premier AS nettement allongé sur la seconde. |
| `SDMA16RF08.gif` `e91548b7…` | AS↓ → AS↑, x 464 → 1068, 140 px | ≈ 216 ns |
| `Sdma25rf08.gif` `1e2812a7…` | AS↓ → AS↑, x 130 → 727, 221 px | ≈ 135 ns |
| `DSP32_INTVector.gif` `4ef7703b…` | TS↓ → TA↓, x 81 → 1182, 54 px | ≈ 1,02 µs pour cet acquittement |
| `MFP16_INTVector.gif` `b9910529…` | TS↓ → TA↓, x 126 → 1181, 44 px | ≈ 1,20 µs pour cet acquittement |

Les lectures des registres du SDMA ne mesurent pas la durée d’une rafale audio ou SCSI.
Les deux acquittements ne donnent pas la latence complète entre l’IRQ et la première
instruction du gestionnaire. Pour départager les maîtres, aligner `Arbit_Start`,
`Arbit_CT60-F30` et `Arbit_F30-CT60` sur BR, BG et BGK avant d’interpréter AS
([broches de ces signaux](#quel-maître-reçoit-bg)).

[B] CTHG p. 9, 15–16. Le connecteur dispose d’une fenêtre de six horloges pour répondre
à un accès Falcon. En SDRAM à cache en écriture différée, le guide donne pour une ligne
de 16 octets 6 horloges en écriture et 8 en lecture sur page ouverte, 10 et 12 sur changement
de page. Ne pas appliquer ces durées aux cycles verrouillés, aux parcours de tables MMU ni aux
accès ST-RAM. Vérifier la cohérence du cache lors d’un transfert par le DMA ou le blitter.

### Quel maître reçoit BG

Le [fil de foft sur Exxos](https://www.exxosforum.co.uk/forum/viewtopic.php?p=91642#p91642)
mène à une [reconstruction EAGLE de la CT63](https://github.com/smduncan/ct63/tree/1f573af813b809507bc9aad6bd7e4d50e6eb6648)
[D]. Dans `CT63-EAGLE/`, `signaux-CT63.tsv` donne les 1 364 références de broches de
`CT63_v1.0.sch` (`98ce5bcb…`). Pour chacune, le nom de la porte et de la broche permet
de retrouver la pastille dans les connexions du boîtier. `brochage-compare.tsv` juxtapose
les 288 broches des deux CPLD du CTHG p. 19 et les connexions de cette reconstruction.
Les noms de repères diffèrent selon le dessin.

[B] D’après les feuilles 1 et 2 du schéma Czuba de 2006 et le CTHG p. 19, garder trois
chemins distincts à l’interface d’ABE-60 (IC9).

| Côté | Demande | Accord ou retour |
|---|---|---|
| 68060, IC1 | BR0, T18 vers IC9.135 | BG0, IC9.23 vers T13 |
| Connecteur 060, X3 sur le dessin de Czuba | BR1, A4 vers IC9.138 | BG1, IC9.19 vers A6 |
| Connecteur Falcon, X2 sur le dessin de Czuba | BR2, A16 et IC9.106 | BG30, D22 et IC9.130. BGF, D20 et IC9.21. BGK, A3 et IC9.140. |

**Écart vérifié sur les deux dessins.** Dans le fichier EAGLE, T13 et A6 partagent
BG1 et la sortie BG0 n’aboutit à aucune autre broche. Retenir les deux accords séparés
du schéma Czuba pour le banc. Les signaux TS (IC9.22 et IC10.117), TA (IC9.7 et IC10.4)
et TEA (IC9.142) servent à dater la transaction sur le bus local. Le câblage ne donne
pas à lui seul l’ordre de priorité des demandes simultanées.

### Blitter et tampons de la VDI

Sur Exxos, MiKRO distingue [l’existence du blitter](https://www.exxosforum.co.uk/forum/viewtopic.php?p=121444#p121444)
et [son utilisation pour le logo](https://www.exxosforum.co.uk/forum/viewtopic.php?p=121455#p121455).
Garder trois tests indépendants dans NeoST.

1. [C] `ct60.h:33` et `sdram.S:346–355`. Le TOS lit le
   paramètre 1, `CT60_BLITTER_SPEED`. Si le bit 0 est à 1, il positionne le bit 2 de
   `$FFFF8007` pour 16 MHz. L’autre branche saute cette écriture. Elle ne désactive
   pas le périphérique.
2. [C] [Routine du logo](https://github.com/mikrosk/ct60tos/blob/8e23f74e74af9e2f4b4bf83533d247dcdaf10187/flash.tos/src/ct60tos/blitter2.S#L155),
   `blitter2.S:155–173`, `bf7d8eee…`. Si `sv_present` est positif, le pilote a déjà
   dessiné le logo. La routine reprend à `$E0066C`. Sinon elle restitue l’argument et
   reprend à `$E00666`. Un démarrage sans blit ne prouve donc pas l’absence du circuit.
3. [C] Même fichier, lignes 181–296. Pour les appels VDI 109, 110 et 121, le logiciel
   inspecte les pointeurs des descripteurs de bitmaps (MFDB). Pour une source hors
   écran à partir de `$00E00000`, il copie vers un tampon de ST-RAM aligné sur 16 octets.
   Une destination dans cette plage passe aussi par la ST-RAM avant recopie et
   restauration des pointeurs. Tester les mêmes opérations en ST-RAM puis en SDRAM.
   Une copie VDI réussie ne démontre pas que le blitter lit directement la SDRAM CT60.

## Contrôleurs ABE-60 et SDR-60 : versions, fichiers JEDEC, sources

### Révision des contrôleurs

[B] Le [journal de Czuba](https://mikrosk.github.io/ct60tos/ct60/english/update.htm),
`Czuba/ct60/english/update.htm.txt:12–37`, `1f63773f…`, signale
une modification de l’arbitre local pour la coexistence des cartes PCI, du SDMA et du blitter.
[B] CTHG p. 26 mentionne une limite de 64 µs pour le chien de garde qui émet TEA. [B] La note de
janvier 2012 du même journal (lignes 12–23) pour ABE 7F et SDR 7D
annonce 80 µs à 100 MHz et 120 µs à 66 MHz ; ses lignes 27–33 rattachent les 64 µs à la
mise à jour qui remplaçait ABE 5M et SDR 5E, pour les accès PCI MEM et IO de la CTPCI. Mesurer TEA sur une carte identifiée avant
de choisir un délai par défaut [F]. Ne pas attribuer automatiquement ces révisions aux GIF.

### Où en sont les sources ABE-60 et SDR-60

État au 27 décembre 2026 : aucun des deux projets de conception originaux (sources ABEL)
n’a été retrouvé en accès public dans les fonds vérifiés. Seuls les JEDEC ci-dessous et les
ABEL de la CTPCI sont disponibles. La demande aux auteurs est au [TODO](../TODO.md) § 5.3,
« Auteurs à solliciter ».

- **CTPCI, publiée** ([MiKRO, 20 février 2022](https://www.atari-forum.com/viewtopic.php?p=430363#p430363),
  avec l’accord de Rodolphe Czuba) : les 15 fichiers ABEL de [ctpci-dev.zip](https://github.com/mikrosk/ct60tos/blob/e7ce40ee7ed569b6c1c2d1390ee82b28a9bc4c02/ctpci/ctpci-dev.zip)
  (`94cf066d…`), dans `Options/CTPCI/Xilinx/`, ne portent que sur ce pont.
- **SDR, non publique** ([MiKRO, 16 novembre 2022](https://www.exxosforum.co.uk/forum/viewtopic.php?p=93961#p93961)) :
  source ABL reçue de Czuba pour déboguer un problème de SuperVidel, décrite comme hors du
  domaine public, version non précisée. **ABE** : la [question de foft](https://www.exxosforum.co.uk/forum/viewtopic.php?p=93973#p93973)
  reste sans réponse dans ce fil. Les [liens de MiKRO](https://www.exxosforum.co.uk/forum/viewtopic.php?p=98210#p98210)
  renvoient à des fichiers JEDEC.
- **Fabricant** ([exxos, 20 novembre 2026](https://www.exxosforum.co.uk/forum/viewtopic.php?p=148335#p148335)) :
  accord pour fabriquer dix CT63, modification éventuelle par Czuba si ses anciens outils
  redémarrent. Rien n’y confirme la remise des sources au fabricant.

### Identifier les fichiers de programmation

Ouvrir `extern/datasheets/ct60/controleurs/index.html`. La collection réunit 23 matrices
JEDEC différentes, 11 pour ABE et 12 pour SDR. Les anciens fichiers de `flash.too/`
proviennent de l’histoire de CT60TOS, avant le [retrait du dernier lot](https://github.com/mikrosk/ct60tos/commit/0d1cf7b1784ff936c0e0899d6977b21ed12d7548).
Le miroir PowerPhenix a fourni [ABE 7A](https://www.exxosforum.co.uk/atari/mirror/powerphenix/www.powerphenix.com/CT60/ABE_V7A.jed)
(`e103990c…`) et [SDR 7A](https://www.exxosforum.co.uk/atari/mirror/powerphenix/www.powerphenix.com/CT60/SDR_V7A.jed)
(`9bdd2238…`). Ses quatre autres fichiers contrôlés sont identiques à ceux conservés
dans `Czuba/ct60/` pour ABE 5M, SDR 5E, ABE 7F et SDR 7D.

| Étiquette SDR | Première extraction Xilinx et SHA-256 du fichier | Seconde extraction et SHA-256 | Positions différentes sur 93 312 |
|---|---|---|---:|
| 4D | [12 juin 2003](https://github.com/mikrosk/ct60tos/blob/cee1678be318ec935c9d43baf90268623f3887db/flash.too/sdr60v4d.jed) · `3df6ad00…` | [28 juin 2003](https://github.com/mikrosk/ct60tos/blob/1b542cc3a8930153f98c3d48cccf6fcbe4d96eed/flash.too/sdr60v4d.jed) · `deaa1fd8…` | 1 713 |
| 5E | [20 août 2003](https://github.com/mikrosk/ct60tos/blob/e37a3e4b1bcb944c418203661c8696b10f850b41/flash.too/new.jed/sdr60v5e.jed) · `b0e17bd0…` | [14 avril 2010](https://github.com/mikrosk/ct60tos/blob/6978e18c584b9edfc63d1f9fc0466aaa19bd8149/ct60/SD5E.jed) · `00bfd023…` | 4 276 |

Les dates viennent de l’en-tête du programmateur. La comparaison porte sur les positions
décrites par les enregistrements L, indépendamment du texte de l’en-tête. Les deux sommes
JEDEC sont valides pour chaque fichier. Une différence de placement peut changer la
matrice sans modifier le comportement [F] : le trancher en reconvertissant les deux matrices
en équations, ou par un essai des deux fichiers sur la même carte. Pour comparer deux essais, conserver l’empreinte
du fichier programmé avec le numéro de version. Les valeurs intégrales figurent dans
`controleurs/versions.tsv`, les objets Git dans `controleurs/historique.tsv`.

[B] Czuba, [CT60 Project Historical](https://mikrosk.github.io/ct60tos/ct60/english/Historical.htm),
entrées de juillet et août 2003, novembre 2003 et mars 2005,
`Czuba/ct60/english/Historical.htm.txt:4–60`, `2dd1d696…`. Les changements annoncés
donnent des cas à mesurer. Comparer UDS et LDS en lecture avec ABE 5K et 5L, vérifier
le passage de l’interruption de niveau 6 avec ABE 5M sur CT60 et carte fille, puis
chercher les interruptions parasites avec SDR 5E. L’auteur attribue la correction des
stroboscopes aux deux versions 5K et 5L. Conserver une version antérieure comme témoin.

## Tests du 68060 et du système

1. [B] Compléter le manuel Motorola déjà présent par [68060 Errata rév. 4.0](https://www.nxp.com/docs/en/errata/MC68060DE.pdf),
   p. 1, `8d396ab5…`, selon le masque du CPU. L’[addendum de mars 1998](https://www.nxp.com/docs/en/reference-manual/MC68060UMAD.pdf),
   p. 1, `7d43c762…`, traite du boîtier. La révision du document et celle du cœur sont distinctes.
2. Lire `Motorola/M68060SP/FreeMiNT/motorola/test.doc.txt` (`c1d6a2f6…`) puis
   [itest et ftest](https://github.com/freemint/freemint/tree/21a9991ce0a1c1c9e6e1cd6c04ecdcb79adc6141/sys/arch/060sp/motorola).
   Ils vérifient les paquets ISP et FPSP **après installation**. Ils ne couvrent pas à eux seuls
   les caches, la MMU ou l’exécution superscalaire. Comparer les sources Linux et NetBSD par empreinte.
3. [C] Au démarrage, relever la configuration SDRAM, `ramtop`, les cookies et les quatre
   appels XBIOS `$C60A–$C60D` (température, paramètres, cache, vidage), `flash.tos/xbios.txt`
   v1.01, `081eaa3f…`. Le [manuel XBIOS](https://freemint.github.io/tos.hyp/en/ct60.html) et les
   guides `CT60TOS/doc/french/ct60.u.utf8.txt` et `CTPCI-TOS-2.01/doc/ct60/french/ct60.u.utf8.txt`
   sont consultables sans visionneuse Atari.
4. [A] [Ektus, CT63 à 95 MHz sous MiNT](https://forum.atari-home.de/index.php?topic=15025.msg237763#msg237763).
   LINPACK double précision, saisie 200, donne 7 590,098 kFLOPS sur 64 répétitions
   en 12,51 s. Les cinq séries vont de 7 525,114 à 7 623,012. `Bancs/LINPACK/` contient
   les chiffres et les [sources de Christian Zietz](https://github.com/czietz/linpack-atari/tree/5887c2837609664c6c8e5eded91c8269e03bc0d4).
   Utiliser la version C pour la comparaison. Identifier le compilateur, les caches et
   le placement des données avant d’attribuer un écart au FPU.

### Débits séparés des deux mémoires

[A] [Didier Méquignon](https://storage.atari-source.org/atari/mirrors/didier.mequignon.free.fr/ct60/index.html),
six séries de neuf écrans Kronos 1.0 et quatre écrans zBench par série, sous
MagiC 6.10 et NVDI 5.1. Dans `Bancs/Mequignon/`, les fichiers Kronos finissant
par **8** donnent les débits, ceux finissant par **9** donnent le mode 896 × 608.
`Kronos.tsv` reprend les trois lignes du tableau matériel, y compris la colonne
vidéo, les fréquences annoncées et celles affichées, ainsi que les empreintes des GIF.
Les trois nombres de chaque case suivent les pictogrammes **lecture, écriture, copie**,
en Mo/s selon l’écran.

Les pages d’origine indiquent aussi les réglages du Falcon. La série 69,7 MHz porte
la mention Falcon 50 MHz, ABE 4H et SDR 4F. Celle à 100 MHz garde Falcon 50 MHz avec
ABE 4H et SDR 5D. Celle à 105 MHz indique Falcon 52 MHz, ABE 5L et SDR 5D.
Comparer les couleurs au sein de chaque paire. Ces machines accélérées ne donnent
pas directement le débit de la carte mère de série.

| CPU annoncé | MHz affichés | Couleurs | Mémoire de la CT60 (TTRam) | ST-RAM |
|---|---:|---:|---|---|
| [Rév. 1 à 69,7 MHz](https://storage.atari-source.org/atari/mirrors/didier.mequignon.free.fr/ct60/benchs.htm) | 69 | 16 | 75,6 / 73,2 / 27,1 | 7,5 / 10,1 / 4,3 |
| [Rév. 1 à 69,7 MHz](https://storage.atari-source.org/atari/mirrors/didier.mequignon.free.fr/ct60/benchs2.htm) | 69 | 256 | 74,6 / 72,4 / 31,6 | 5,5 / 7,4 / 3,1 |
| [Rév. 6 à 100 MHz](https://storage.atari-source.org/atari/mirrors/didier.mequignon.free.fr/ct60/benchs1.htm) | 101 | 16 | 102,2 / 99,9 / 43,8 | 8,2 / 11,3 / 4,7 |
| [Rév. 6 à 100 MHz](https://storage.atari-source.org/atari/mirrors/didier.mequignon.free.fr/ct60/benchs3.htm) | 100 | 256 | 100,3 / 98,6 / 40,2 | 6,0 / 8,2 / 3,4 |
| [Rév. 6 à 105 MHz](https://storage.atari-source.org/atari/mirrors/didier.mequignon.free.fr/ct60/benchs4.htm) | 102 | 16 | 103,7 / 101,8 / 42,8 | 7,1 / 12,4 / 4,5 |
| [Rév. 6 à 105 MHz](https://storage.atari-source.org/atari/mirrors/didier.mequignon.free.fr/ct60/benchs5.htm) | 105 | 256 | 103,5 / 103,0 / 47,6 | 5,3 / 9,3 / 3,4 |

Pour les trois paires, le rapport de lecture à 256 couleurs sur la lecture à 16 couleurs
est compris entre **0,732 et 0,747 en ST-RAM**, entre **0,981 et 0,998 en mémoire CT60**
après arrondi à trois décimales. [F] Vérifier qu’un changement du débit vidéo ne pénalise
pas de la même façon les deux bus. Il manque une mesure simultanée des horloges et la
configuration précise des caches pour convertir ces débits en cycles.

## Cartes filles

### Distinguer les versions CTPCI

Le [signalement de foft](https://www.exxosforum.co.uk/forum/viewtopic.php?p=101361#p101361)
conduit à plusieurs archives nommées 2.02 bêta 11. Le [tableau de MiKRO](https://github.com/mikrosk/ct60tos/blob/0c8a1bf4425b035b056dea173c4adf78e18a93fa/README.md)
précise que sources et images de démarrage n’ont pas toujours la même version. Identifier
chaque essai par la date et l’empreinte de l’image réellement utilisée. Les sources
de l’étiquette 2.01 ne suffisent pas à identifier le code exécuté.

Pour la branche de reconstitution `archive/ctpcitos-new`, comparer le
[11 novembre](https://github.com/mikrosk/ct60tos/tree/2247d6538afa951e0c970c89a31d9104638e7e6f/flash.tos/tos)
au [28 novembre 2012](https://github.com/mikrosk/ct60tos/tree/feab59dded1fd11d7d2d6e74099a3c51ff200d46/flash.tos/tos).
Dans `Versions/2.02-beta12/flash.tos/tos/`, deux changements donnent des tests
logiciels [C] à confirmer avec l’image correspondante.

- [Réinitialisation IDE](https://github.com/mikrosk/ct60tos/commit/0b8539d52b627173c6d210a8692cabbe5f9134ee).
  À la fin de `init_sdram`, `boot2.S:3536–3542` appelle désormais `ide_reset` sur CT60.
  Dans `ide_scsi.S:4204–4234` (`ab9bb19f…`), le bit 7 du port A du PSG passe à 1
  puis à 0. La boucle continue tant que le compteur 200 Hz n’a pas avancé de plus
  de deux unités. Selon la phase, les trois changements de compteur prennent environ
  10 à 15 ms. Les interruptions sont rétablies entre les deux écritures.
- [Verrou du DMA PCI](https://github.com/mikrosk/ct60tos/commit/7fd320408d4757352fc9ae090ebc720ffa9b054e).
  Dans `pci_bios.S:7206–7224` (`e538e851…`), sur le chemin CTPCI 1N, l’interrogation
  en mode −1 renvoie −1 pour signaler l’indisponibilité. Une réponse nulle amènerait
  certains pilotes à passer par cette fonction pour accéder aux registres PCI.
  Distinguer ce mécanisme logiciel de la prise du bus par le SDMA du Falcon.

### SuperVidel

[B] Pour la SuperVidel, comparer les [documents de Nature](https://nature.atari.org/ataristuff.html)
et les [révisions ultérieures archivées](https://github.com/JoeFloyd-on-Github/SuperVidel/tree/66e7b1a5ce2f16a8f6b905ce9a12c8677bca81c8/sources/web/docs.dev-docs.org/files)
dans `Options/Nature/SuperVidel/`.

- *Installation manual* rév. 5, p. 4, `c3c6742c…`. Les auteurs conseillaient ABE 7F,
  SDR 7D et TOS 1.03c. Cette configuration de référence précède la branche 3.00.
- *Memory Map* rév. 7, 13 juillet 2016, p. 2 et 15, `a45b4e33…`. Les bits 9–0 de
  `$8001007C` donnent la révision du micrologiciel. Dès la révision 9, le FIFO de
  `$80010080` reçoit les commandes par groupes de neuf longs. Tester les seuils
  8/9 et 499/500 longs. Le bit 0 indique moins de neuf longs, le bit 1 au moins 500.
  La rév. 1 du document (`ab567f6c…`) ne couvre pas ce port.

[D] Le projet [SV-Lite](https://github.com/JoeFloyd-on-Github/SuperVidel/tree/66e7b1a5ce2f16a8f6b905ce9a12c8677bca81c8/hdl/videl),
`Options/SuperVidel-JoeFloyd/hdl/videl/README.md:1–14`, reprend le décodage de Hatari
`36a8acf` et compare ses simulations à Hatari. Il ne fournit ni la logique originale de
Nature ni la netlist du VIDEL. Pour le pont CTPCI, consulter les fiches PLX 9054 dans
`Options/CTPCI/Datasheets/`.

### EtherNat

[B] [Nature](https://nature.atari.org/ethernat.html), copie texte `Notices/Nature-EtherNat.txt:8,11`,
`132399a0…`, utilise un LAN91C111 et un ISP1160.
La fiche [Microchip DS00002276A](https://ww1.microchip.com/downloads/aemDocuments/documents/OTH/ProductDocuments/DataSheets/00002276A.pdf),
2016, § 8.4 p. 41, `fcbbe864…`, et la [révision SMSC 1.92](https://ftpmirror.your.org/pub/misc/bitsavers/components/standardMicrosystems/_SMSC/_dataSheets/LAN91C111_201106.pdf),
27 juin 2011, p. 47, `f36e3f9a…`, indiquent que l’octet haut du registre de banque
du composant vaut toujours `$33`.

[C] Dans le [pilote de Nature 0.1](https://nature.atari.org/Self/EtherNatDriver_and_src_0.1.zip),
`Options/Nature/EtherNat/91c111.h:4–6` et `ethernat.c:17,48,84–89,685`, le 68060
lit un mot à `$8000000E` et vérifie **l’octet bas** contre `$33`. C’est un premier test
de l’ordre des octets vu depuis le Falcon. Vérifier séparément les autres registres.
Le pilote sélectionne `$80000023` pour l’octet de commande du CPLD, contre `$80000020`
dans l’ancienne branche conditionnelle. D’après `readme.txt:22–38`, les bits 1 et 2
autorisent les interruptions LAN et USB, désactivées au départ. Les vecteurs sont
respectivement `$C4` et `$C3`. Le pilote fournit ainsi une sonde qui précède le
premier transfert de paquet.
