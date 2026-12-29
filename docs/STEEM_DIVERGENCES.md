# Steem SSE, second témoin

Comparaison de NeoST avec **Steem SSE 4.2.1** (SVN `steemsse` r1514, branche « V4.2.1 Releases », GPL-3.0),
commencée le 2026-12-12. Steem est de grade D, comme Hatari : deux émulateurs d'accord ne font pas une
preuve. Son intérêt est d'être un code indépendant, et de nommer ses programmes témoins. Le juge reste le silicium
([règle](RUSTINES.md)).

Relevés de lecture complets, non vérifiés ligne à ligne : [vidéo](archive/steem-4.2.1/video.md),
[MFP, processeur et blitter](archive/steem-4.2.1/mfp_cpu_blitter.md),
[son, disquette et clavier](archive/steem-4.2.1/son_fdc_ikbd.md). Le tableau ci-dessous dit ce qui a été vérifié.

## Corrigé dans NeoST

| Sujet | Ce qui a tranché | Correction |
|---|---|---|
| Préchargement sur une ligne à retrait gauche long (STE) | [D-RTL] compteur lu sur fx68k et le GSTMCU du schéma ST-4081 ; Hatari et Steem d'accord | 2 octets, pas 8 ; 2 aussi en mode 336 px, où NeoST et Hatari en comptent 0 |
| Compteur vidéo sur ces lignes | [D-RTL] même banc, 90 lectures, 0 écart | DE ouvert au cycle 4 (0 avec préchargement), 40 cycles plus tôt pour le retrait court ; la règle « 2 octets de moins » d'Hatari disparaît |
| Plans et colonne de ces lignes (E605, Big Wobble et Tekila s'affichent) | [D-schéma] rechargement du Shifter tous les quatre mots, relevé par ijor sur la puce décapsulée ; [D-RTL] 20 cas identiques, image aléatoire (`run_stcpu_shifter.py`) ; Steem compte les mêmes « words lost in the Shifter » | un mot de plus avec préchargement ; un stabilisateur de fin de ligne tenu 16 cycles n'ouvre pas la bordure |
| Compteur vidéo écrit pendant l'affichage (Kryos, POV 136) | [B] STE Developer Addendum, 25 mai 1989 ; [D-RTL] 36 cas identiques au pixel (`run_stcpu_counter_write.py`) ; Steem change seulement l'octet bas | mots restants lus à la nouvelle adresse, relecture immédiate |
| Attentes du YM2149 sur `MOVEM` | [A] rapporté par Hatari `psg.c:118-142`, « measured on real STF » ; [B] ST-4081 f. 8 | un cycle par cycle de bus, réaligné par la RAM, comme Steem ; 15 instructions au cycle près |
| `WRITE TRACK` : CRC après `$F5` | [B] WD177X-00 p. 1-13 et 1-15 ; valeur $CDB4 de Steem, recalculée | préchargé à chaque `$F5` |
| Secteur réécrit relu dans la piste brute STX | [A] 18 300 marques de données de 21 images STX : premier octet $14, $C2 ou $E1, jamais $A1 | la fusion accepte la synchro réelle ; elle ne pouvait jamais s'appliquer |

## À instruire

Constats d'agents, vérifiés dans les deux codes seulement quand c'est dit. Ordre de rendement.

| Sujet | Steem | NeoST et Hatari | Ce qui trancherait |
|---|---|---|---|
| Timer B : TBI vue par l'horloge du MFP | 5ᵉ front du quartz (`mfp.cpp:758`), MiSTery aussi | date fixe, DE + 24 ; mire de timing : 153 px en ST et STE, Hatari @ 36a8acf0 identique (2026-12-15) | [B] MC68901 (4 tCLK au moins) ; gigue relevée sur une machine ; date de Steem au premier passage du workflow |
| VBL en monochrome | levée avec la HBL (`glue.cpp:2182`), RTL aussi | 64 ou 68 cycles plus tard | banc GSTMCU en 71 Hz, puis mesure |
| Phase du Shifter d'une trame à l'autre | gardée (`glue.cpp:1325`), RTL aussi | gardée sur STE (2026-12-12) et sur ST (2026-12-13) | réglé : Omega Demo filmée sur un ST ; reste le Shifter arrêté |
| Haute résolution tenue 16 cycles sur STF, de 0 à 16 | deux mots perdus | sort du modèle du Shifter (2026-12-13) | capture de *Death of the Left Border* |
| Lecture de `$FF8265` | change NOSCROLL (`ior.cpp:132`), RTL aussi | sans effet | [B] ST-4081 f. 10 ; lecture sur un STE |
| Base vidéo écrite aux cycles 0 à 64 de la ligne 0 | prise en compte, Hatari aussi | perdue pour la trame (NeoST seul) | banc GSTMCU |
| Vecteur MFP pendant l'IACK | lu à + 12 cycles | lu à + 0 | [B] MK68901 p. 9 ; [protocole IACK](MFP_IACK_MEASUREMENT.md) |
| `STOP` qui efface S : PC empilé | STOP + 4, Hatari aussi | STOP + 2 (Moira) | banc fx68k ; *Audio Sculpture* |
| ACIA : RDR lu seul | acquitte l'overrun | comme Steem depuis le 2026-12-26 (Hatari exige SR) | réglé : [B] HD6850, Hitachi U70, 1985, p. 514 |
| `WRITE TRACK` : `$F7` dans le CRC, octet suivant littéral | oui (`fdc.cpp:3684`) | comme Steem depuis le 2026-12-26 (Hatari non) | réglé : [A] rapporté, J. Louis-Guérin, pistes au KryoFlux |
| Commande `$FF` du WD1772 | ignorée, « Infestation » (vérifié) | WRITE TRACK | [B] décodage des commandes ; trace du jeu |
| Premier octet de synchro d'un `READ TRACK` sur image ST | $14 (vérifié) | $A1 | [A] sur STX, phase dépendante du flux |

## Écarté

- Mixage LMC1992 = 00 : Steem laisse passer le YM (« hardware bug ») d'après *Pacemaker*. NeoST le coupe depuis le
  2026-12-26 : [B] fiche du LMC1992 (« OPEN ») et schéma STE f. 5. *Pacemaker* envoie successivement
  `$401` (donnée `$0803`, masque `$0FFE`) puis **`$400`** (`$8000`, masque `$C1FF`).
  Les deux champs peuvent être séparés. Cette trace confirme les mots émis dans NeoST.
  Seul un relevé de la sortie du mélangeur sur STE permettrait de vérifier le signal analogique.
- Transfert Microwire de 144 cycles, « quite the hack, TODO ».

## Comparer les images

Le cœur libretro de Steem dépend de Windows et de DirectX (« TODO: Linux core », `libretro-core.cpp`). Le workflow
[Steem SSE](../.github/workflows/steem.yml) produit les mires NeoST sous Linux, puis les compare sous
Windows avec le [module officiel 4.2.1 R4 (R2 jusqu'au 2026-12-25, retiré de SourceForge)](https://sourceforge.net/projects/steemsse/files/Steem%20SSE%204.2/v4.2.1/).
Le SHA-256 de l’archive est contrôlé avant extraction. Chaque modèle a son propre processus.
Le module utilise son EmuTOS intégré, NeoST celui du dépôt. Les deux lancent le même programme libre
dans AUTO sur une disquette temporaire. Aucune ROM Atari nécessaire.

`python3 tools/run_steem.py st frames` produit le témoin NeoST. Sous Windows, ajouter
`--steem chemin/libretro_steemsse` pour comparer, puis répéter avec `ste`.
Le verdict porte sur les 16 couleurs et le pas du motif. Le blanc est normalisé avant comparaison
(tolérance de 8 sur 255 par composante). Le banc rejette une mire absente, tronquée ou incohérente
entre les lignes retenues. Il ne juge ni les bordures, ni la date du premier dessin.
Les captures sont conservées en cas d’écart. Premier passage Windows, 2026-12-15 : sans
périphérique audio, `retro_init` ouvre une boîte « Steem Engine DirectSound Error » et attend un
clic (run 49524982465). `run_steem.py` la ferme et l’inscrit au journal ; un chien de garde de
240 s dit l’étape bloquée et les fenêtres ouvertes.

### Mire de timing

[`tools/steem_timing.py`](../tools/steem_timing.py) date deux interruptions dans l'image. Le programme marque le
premier et le dernier pixel de chaque ligne d'affichage, puis bascule la couleur 0 à chaque ligne. Sur les lignes
0 à 99, la bascule vient du Timer B en comptage d'événements (rouge) ; sur les lignes suivantes, de la HBL (vert).
Chaque gestionnaire attend un nombre fixe de cycles : l'écriture tombe au milieu de la ligne suivante, à l'abri
du recadrage. Un pixel de basse résolution dure un cycle : la position, depuis le repère gauche et remise à
l'échelle par le repère droit, est une date en cycles à une constante près. Le processeur attend dans `STOP` ;
la gigue de l'horloge E reste, et le verdict porte sur l'ensemble des dates vues (une date vue moins de trois
fois, ligne de passage d'une zone à l'autre, est écartée).

| Mire, 2026-12-15 | Timer B | HBL |
|---|---|---|
| NeoST (ST et STE, EmuTOS 1 Mo) | 153 | 157, 161, 165 |
| Hatari @ 36a8acf0, `--cpu-exact --compatible` | 153 | 157, 161, 165 |
| Steem SSE 4.2.1 R2 | non mesurable : aucune bascule dans l'image | idem |

Grade [D] : deux émulateurs d'accord ne prouvent que leur accord.
`python3 tools/run_steem.py st frames --hatari` refait la comparaison avec Hatari en local.

Sous Steem, la mire montre ses repères mais aucune bascule, en ST comme en STE (runs 49541160961,
49542098956 et 49598299804, 2026-12-15). Le module n'expose pas sa RAM par `retro_get_memory_data` :
les compteurs d'interruptions servies du programme restent illisibles. La mire de timing est donc
retirée du workflow Steem le 2026-12-15 ; seules les barres de couleur y sont jugées. [F] Cause
inconnue, Timer B et HBL non servis ou couleur non rafraîchie dans la ligne : une capture dans
RetroArch, hors workflow, la trancherait.
