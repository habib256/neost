# SCI du DSP56001 sur Falcon030

Le [banc du DSP](../tests/dsp56001_logic.cpp) relie TXD à RXD uniquement pour
les essais. Sur le Falcon, ces deux broches et SCLK ne sont pas raccordées
[B] (Atari, *Falcon030 Service Guide* C303062-001, § 2.3.11.1, p. PDF 62).
Le *Falcon030 Toolkit* v1.1, Hardware.26 [B], déconseille même de compter
sur les registres du SCI. NeoST modélise le DSP56001 équipé du SCI interne.
Le connecteur externe expose le SSI, une autre interface.

Ce document donne les dix règles du manuel Motorola contrôlées par le banc,
les limites du modèle avec les mesures qui les trancheraient, la sonde
`SCIPROBE.PRG` à lancer sur un Falcon de série et l’écart du SCI avec Hatari.

## Trames et états du SCI : dix règles du manuel vérifiées par testSciFrames et testSciIdleLine

Contrôle du 29 décembre 2026.

[B] Motorola, *DSP56000/DSP56001 Digital Signal Processor User’s Manual*,
1990, chapitre 11, fichier local `extern/datasheets/DSP56000_DSP56001_UM_1990.pdf`,
SHA-256 `036102ba475711350483c544d4f6cee05cfb711ee0c13683a50e859b218ae36a`.
Les renvois ci-dessous désignent la pagination imprimée et les figures de cette édition.
Les essais vérifient le modèle sans constituer des mesures sur silicium.

| Passe | Règle et source | Contrôle dans le banc |
|---|---|---|
| 1 | § 11.2.7.2, p. 11-41, fig. 11-26. TE peut précéder l’activation du port par PCC. | Le préambule asynchrone précède le premier octet. |
| 2 | § 11.2.6, fig. 11-18 et 11-20, § 11.2.2.2.2. Le maître synchrone émet huit coups par mot, sans préambule. | TDRE monte au milieu du deuxième bit. Le mot suivant peut partir sans pause. |
| 3 | § 11.2.2.1.7, p. 11-16, fig. 11-23. RE peut retomber après le départ. | La réception engagée va jusqu’à l’interruption. Réactiver RE après le départ suivant ne récupère pas cet octet. |
| 4 | § 11.2.2.1.2 et .4–5, p. 11-12 et 11-15. Réveil sur le dernier bit de donnée. | D7 ou D0 selon SSFTD, en dix bits et avec les deux parités. |
| 5 | § 11.2.2.2.8, p. 11-20. En multipoint, le neuvième bit porte l’adresse. | STXA réveille le récepteur. R8 survit à la lecture SSR puis SRX. |
| 6 | § 11.2.2.5, p. 11-25. Priorité au préambule, puis au BREAK, puis à STX. | Une impulsion SBK pendant le préambule reste en attente, y compris après restauration. |
| 7 | § 11.2.2.1.3, fig. 11-28. SBK maintenu produit des trames entières de zéros. | Un bit haut sépare le dernier BREAK du départ de la donnée retenue. |
| 8 | § 11.2.2.2.5–7, p. 11-19 et 11-20. Erreurs en réception. | BREAK lève FE et, en parité impaire, PE. Si SRX est plein, OR prime. |
| 9 | § 11.2.2.2.4, § 11.2.5 et fig. 11-33. Dix ou onze bits hauts suffisent au repos. | Réveil avant un départ contigu. La demande SRIINT masquée par ILIE est livrée une seule fois après démasquage. |
| 10 | § 11.2.2.2.2 et fig. 11-13. Le transfert dépend de l’horloge sélectionnée. | Sans front externe, STX reste en attente. Le retour à l’horloge interne livre le mot. |

## Limites du modèle et mesures à faire sur Falcon et sur DSP

Ces mesures sont suivies au [TODO](../TODO.md) § 10, item « DSP56001 et
Crossbar », sous-item « SCI du DSP ».

- [F] Vérifier sur Falcon le niveau de RXD et l’absence de fronts SCLK parasites.
  Sur plusieurs démarrages, relever SSR au repos, puis TDRE après écriture de STX
  sous horloge externe. Comparer avec le même essai sous horloge interne.
- [F] Vérifier sur DSP le premier IDLE après reset et l’effet de RE en comptant les
  interruptions avant et après le premier caractère. Lire SSR juste avant et juste
  après activation de RE sur une ligne déjà au repos.
- [F] Le démarrage synchrone retient la borne basse des deux à quatre périodes
  annoncées, puis aligne le départ. Mesurer sur un DSP à broches accessibles le
  délai STX–SCLK selon la phase. Décaler aussi la réécriture de CD entre deux
  interruptions pour déterminer la phase de rechargement du compteur.
- [F] Mesurer sur le même montage la longueur des mots pour WDS 001, 011 et 111
  (réservés, modélisés sur dix bits). Lire STXA après des motifs différents sur le
  bus pour éprouver la valeur zéro renvoyée par NeoST.

## Rejouer les contrôles

Pour reproduire les contrôles, compiler avec `cmake --build build`, puis lancer
`SDL_AUDIODRIVER=dummy SDL_AUDIO_DRIVER=dummy ./build/neost-selftest`.
Les fonctions `testSciFrames` et `testSciIdleLine` exercent le [SCI](../src/io/Dsp56001Sci.cpp).
Le banc TOS 4.04 de `tools/run_falcon_dsp.py` contrôle séparément le port hôte.

## Sonde sur Falcon de série

Avec les outils GNU m68k-elf installés, lancer
`python3 tools/make_falcon_sci_probe.py`. Le PRG et la disquette AUTO sont
dans `tests/out/falcon_sci/`. L’option `--check` démarre une copie de la
disquette avec le TOS 4.04 local. Le programme charge son propre code DSP
par Dsp_ExecBoot. Lancer à froid sans autre client DSP et sans extension
sur les broches du SCI. Photographier l’écran avant de presser une touche.
Noter la révision de carte mère, le marquage du DSP, la version de TOS et
répéter après plusieurs mises sous tension. Un tiret double signale un délai
dépassé sur le port hôte.

| Colonne | Octet de poids faible lu | NeoST |
|---|---|---|
| RE off | SSR après 1 024 NOP avec RE à zéro | 03 |
| on | SSR immédiatement après validation de RE | 0B |
| late | SSR après 1 024 NOP supplémentaires | 0B |
| TX ext | SSR après reset individuel, horloge TX externe, STX = 55 et 1 024 NOP | 00 |
| int | SSR après retour à l’horloge interne et 1 024 NOP | 03 |
| STXA | STXA après écriture de A5 puis chargement de 3C dans X0 | 00 |

Les valeurs sont hexadécimales. Le bit 3 de SSR indique IDLE, le bit 1
TDRE et le bit 0 TRNE. Un TDRE à zéro sur cette fenêtre borne le nombre
de fronts utiles, sans prouver leur absence. L’essai STXA ne lit qu’un
motif. Aucun des six résultats de NeoST ne constitue un relevé matériel.
Ils ont été notés avec l’état sauvegardé v110 (`kStateVersion`, trame SCI et BREAK en attente).
`python3 tools/make_falcon_sci_probe.py --check` rejoue la sonde et échoue si
NeoST ne rend plus ces six octets.

## Comparaison différentielle

Le banc `tools/dsp_lockstep`, sa commande et le compte du modèle actuel contre Hatari `36a8acf0`
sont dans [Contrôle différentiel](DSP56001_HI.md#contrôle-différentiel). Propre au SCI : le rapport
du 29 décembre, antérieur aux changements du port hôte, relève 2 703 instructions divergentes
sur 37 749 (`--seeds 150 --insns 5000`). Il est identique à celui du cœur NeoST `5dc51117b`
compilé avec le même script de liaison
([CHANGELOG](archive/CHANGELOG_0.8.md#falcon-port-hôte-du-dsp--sonde-hiprobe-contrôle-différentiel-et-banc-dsp_lockstep-2026-12-29)).
Son premier écart concerne le bit 13 du masque des interruptions mémorisées.
[D] Hatari `36a8acf0`, `src/falcon/dsp_core.h:176` et `dsp_core.c:619`
initialisent le masque à $8004C00E. NeoST retient $8004E00E pour mémoriser
IDLE (passe 9). Cette différence explique le premier écart uniquement.
Le banc ne remplace ni les essais de trames ni une mesure sur Falcon.
