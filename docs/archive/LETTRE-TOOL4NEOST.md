# À l’équipe de tool4neost

19 décembre 2026 · Réponse à votre lettre sur le formatage en 800 Ko

Bonjour,

Merci pour le signalement et pour le script de TOS File Cmd. Nous avons reproduit la perte de `PAYLOAD.TXT` et corrigé NeoST. **Votre script affiche désormais `nothing lost` sous EmuTOS 192 Ko US et sous TOS 1.04 US.** La correction part de la révision `f988cb500` et sera disponible dans la branche `main` avant la prochaine version publiée.

Vous aviez identifié la cause. Après le passage de 9 à 10 secteurs par piste, NeoST conservait les pistes formatées et les écritures suivantes en mémoire. La vérification effectuée par TOS File Cmd relisait donc les bonnes données. À l’éjection, NeoST abandonnait ces pistes, et le remontage retrouvait l’ancienne disquette.

| Essai | Taille du fichier hôte | Contenu de B: après éjection et réinsertion |
| --- | ---: | --- |
| 720 Ko, témoin avant et après correction | 737 280 octets | `PAYLOAD.TXT` |
| 800 Ko, avant correction | 737 280 octets, inchangés | `HELLO.TXT` et `WORK` |
| 800 Ko, après correction | 819 200 octets | `PAYLOAD.TXT` |

NeoST attend que toutes les pistes des deux faces aient été réécrites au même format. Il vérifie les identifiants, les secteurs de 512 octets et les CRC, puis reconstruit l’image et remplace le fichier hôte en une seule opération. La piste zéro peut arriver en dernier. Les écritures suivantes rejoignent directement la nouvelle image.

Nous avons aussi vérifié le remontage des images `.st`, `.msa` et `.dim` complètes, le mode `--disk-ro` et le retour arrière sur le même montage. Par précaution, le chargement d’un état externe reste refusé si la taille de l’image a changé.

Une piste isolée portant les secteurs 10 à 18 reste lisible en mémoire. Le test F de STE_Test v1.9 passe toujours sur les lecteurs A et B. Le bureau demande confirmation avant de perdre des pistes en mémoire à l’éjection, au remplacement de l’image ou à la fermeture. Ce dialogue a été compilé et reste à vérifier en interaction. En mode serveur, le contrôle après remontage reste particulièrement utile. Il permet de déceler une perte que la seule relecture par l’Atari laisserait passer.

Nous avons rectifié la description de `WRITE TRACK` dans `IMPLEMENTED.md` et précisé le cadrage de `shot` dans `SERVER.md`. Pour vos contrôles en basse résolution ST/STE, la zone de 320 × 200 commence à **x = 48, y = hauteur − 247**, soit y = 38 à 50 Hz et y = 29 à 60 Hz. Nous avons vérifié les deux tailles de capture, 416 × 285 et 416 × 276.

Pour refaire l’essai avec les deux dépôts côte à côte, lancez ces commandes depuis le dossier de NeoST contenant la correction.

```sh
cmake --build build --target neost-headless -j3
cd ../tool4neost/tosFileCommander
make disk
python3 bench/repro/format_800k_lost.py
```

Merci d’avoir poussé le test jusqu’à l’éjection et d’avoir fourni le témoin à 720 Ko. Nous avons ajouté le changement de géométrie au banc de régression de NeoST.

Bien cordialement,

NeoST
