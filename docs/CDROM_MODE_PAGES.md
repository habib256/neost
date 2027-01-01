# CD-ROM du Falcon et du TT — dix contrôles des pages de mode

Règles de MODE SENSE, MODE SELECT et READ CD du lecteur ATAPI et SCSI, avec
les pages de norme qui les fondent. À ouvrir avant de toucher `src/io/CdRom*`
ou `tests/cdrom_logic.cpp`. Le banc réinjecte les paramètres annoncés par
MODE SENSE dans MODE SELECT, puis relit les réglages : voir
[Rejouer](#rejouer).

Le code de sense est donné sous la forme clé, ASC, ASCQ. Par exemple,
`05 1A 00` indique une liste de paramètres tronquée. Le statut CHK du
port ATAPI et le registre Error précèdent cette réponse de REQUEST SENSE.

| Passe | Cas exercé | Décision et preuve |
| --- | --- | --- |
| 1 | Sauvegarde absente | SP dans SELECT donne `05 24 00`, PC=3 dans SENSE donne `05 39 00`. Une liste vide sans SP réussit. [B] SFF p. 103 et 106. |
| 2 | En-tête ou page tronqués | `05 1A 00` dès qu’il manque un octet, y compris si seul le code de page est arrivé. [B] SFF p. 103. |
| 3 | Longueur déclarée différente | Une page complète dont la taille diffère de celle annoncée par SENSE donne `05 26 00`. Contrôle des pages 01h, 0Dh et 0Eh. [B] SFF p. 104 et 109. |
| 4 | Champs fixes | Les relectures, les rapports MSF, Immed et les 75 blocs par seconde doivent correspondre à la page courante. [B] SFF p. 103–104, 111–114. |
| 5 | Bits réservés | Le lecteur ATAPI les ignore. Le test modifie PS, un octet réservé et les bits hauts de sélection de voie. [B] SFF § 10.1.1 p. 87. |
| 6 | Pages interdites | 3Fh ne vaut que pour SENSE. La page des capacités 2Ah est en lecture seule. [B] SFF table 56 p. 108, § 10.8.6.4 p. 118 et MMC § 5.2.3.4 p. 79. |
| 7 | Modification du volume puis erreur | Une seconde page invalide laisse intacts le volume et SOTC. Contrôle direct et sur le port IDE, en blocs de huit octets, avec lecture du sense après erreur. [B] SFF p. 103–104. |
| 8 | Tiroir ATAPI | Le type de support passe de 01h à 71h puis 01h après ouverture et chargement de l’ISO. À vide, 70h fermé et 71h ouvert. [B] SFF table 59 p. 109–110. |
| 9 | Descripteur SCSI | SELECT(6) et SELECT(10) acceptent zéro ou huit octets de descripteur. Un descripteur de huit octets dont seuls quatre arrivent donne `05 1A 00`. Une taille de quatre dans une liste complète donne `05 26 00`. [B] Pioneer § 2.5–2.6 p. 25, 27, 29 et SCSI-2 § 8.2.8. |
| 10 | Limite de transfert de un octet | INQUIRY peut rendre un dernier octet. Pour deux octets demandés, l’arrondi de la limite donne zéro. NeoST applique ABRT avant tout DRQ de données. [B] SFF § 5.4 p. 22–23 et ATA/ATAPI-4 § 8.21.4 p. 119. |

[F] Le refus du dixième cas est une déduction des deux règles : aucune ne
décrit ce que fait le lecteur quand l’arrondi donne zéro. [B] Le pilote
enfreint la contrainte de parité (ATA/ATAPI-4 § 8.21.4 p. 119, point 2 :
limite paire dès que la longueur demandée la dépasse). La comparaison à un lecteur PIO, qui trancherait ce refus, est au
[TODO § 10](../TODO.md#10-falcon030-6804068060-et-travaux-communs-tt-falcon), item « Stockage Falcon ». [F] Les réglages du modèle,
dont les cinq tentatives de relecture, ne sont pas des mesures de lecteur :
un MODE SENSE de la page 01h par défaut, octet 3, sur un lecteur d’époque
trancherait ce nombre (`src/io/CdRom.cpp`, `kRecoveryPage`).
La tolérance des pages constructeur inconnues en SCSI reste [F].

## Lecture de secteurs

Le banc utilise les deux transports. Il relit aussi la même adresse avec
des sélections différentes. Le cache contient le résultat formaté, donc
sa validité prend fin à chaque nouvelle commande, même à taille égale.

- [B] INQUIRY et READ CAPACITY en ATAPI ignorent les octets réservés
  (SFF § 10.1.1 p. 87, tables 38 p. 93 et 90 p. 141). En SCSI, READ
  CAPACITY exige RelAdr, LBA et PMI à zéro (MMC table 47 p. 45 et
  Pioneer p. 87). READ CD interdit aussi RelAdr (MMC table 34 p. 36).
  Le bit correspondant est réservé en ATAPI et en MSF (SFF table 93
  p. 143 et MMC table 45 p. 44). NeoST traduit les options interdites
  par `05 24 00`, déduit des tables MMC 6 p. 18 et A.1 p. 136.
- [B] READ CD avec l’adresse `FFFFFFFFh` et le seul sous-canal Q
  interroge la position pendant PLAY AUDIO (MMC § 5.1.8 p. 38 et SFF
  § 10.8.18.4 p. 168). Deux requêtes successives doivent montrer
  l’avancement du son, sans relancer la lecture.
- [B] Le banc vérifie les 32 sélections de champs sur une piste audio
  et sur une piste MODE1/2352 (MMC table 39 p. 39). Même en audio,
  `08h`, `80h` et `88h` donnent `05 24 00` sans transfert.
- [B] Une incompatibilité de type arrête READ CD au premier bloc
  concerné avec `05 64 00` (MMC tables 31 p. 34, 34 p. 36 et A.3
  p. 144). Les blocs compatibles précédents restent disponibles.
  [F] Pour READ CD, NeoST traite MODE2/2336 et MODE2/2352 comme des
  secteurs sans forme. Une demande explicite XA forme 1 ou 2 échoue
  donc sans livrer 2 336 octets. La détection des formes XA reste
  ouverte : l’essai qui la trancherait est au
  [TODO § 10](../TODO.md#10-falcon030-6804068060-et-travaux-communs-tt-falcon),
  item « Stockage Falcon ».

## Références locales

Les numéros de page sont ceux imprimés. Les empreintes SHA-256 portent sur
les PDF de `extern/datasheets/`.

- SFF-8020i rév. 2.6, `SFF-8020i_r2.6.pdf`, `2f3133574e7f9150510a8cd5a09a4ed440b7020a2f3fa95084a3149fc3d448e4`.
- MMC X3T10/1048D rév. 10A, `MMC_X3T10_1048D_r10a.pdf`, `d93ab0a2c93c22f448c2e4a725598db5dd469be6a839511e9bb19210b45b6540`.
- Pioneer SCSI-2 v3.1, `Pioneer_CDROM_SCSI2_V3.1_1997.pdf`, `5aafd815c01087a14f7e99540d6bfd01f0431f275fe3e43a6fa8bd2f492f991e`.
- ATA/ATAPI-4 T13/1153D rév. 18, `ATA_ATAPI4_T13_1153D_r18.pdf`, `7511f308566f5a4b5aa350186390e2ac978490b5f88bb37a03c2a455b0b13e6b`.

## Rejouer

Après compilation, `python3 tools/run_all.py --tier fast --step selftest`
exerce les pages et le port. `python3 tools/run_cdrom.py` contrôle les
lecteurs dans la machine, avec des images temporaires et une sortie sonore
vers des fichiers. Les tests de démarrage du disque IDE se rejouent avec
`python3 tools/run_falcon_ide.py`.
