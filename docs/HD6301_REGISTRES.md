# HD6301V1 du clavier Atari

Ces dix vérifications concernent le mode **Real keyboard processor** du
[clavier](LLE_HLE.md) et les programmes que le ST charge dans sa RAM.
Elles complètent « Vrai processeur du clavier, suites » dans le
[suivi IKBD](../TODO.md#36-clavier--ikbd-hd6301-acia-6850-midi).

## Source et méthode

[B] Hitachi, *HD6301/HD6303 Series Handbook*, 1989, chapitre HD6301V1.
Exemplaire local `extern/datasheets/HD6301_HD6303_Handbook_1989.pdf`,
SHA-256 `dbee534e751ccb9a84f91d59c9eb86547d0cd3a521dbfb681cacb0f930cb69a6`.
Les numéros ci-dessous sont ceux des pages imprimées. Les tableaux de
questions et réponses des pages 237, 238 et 246 précisent le texte principal.

Les programmes de [tests/hd6301_logic.cpp](../tests/hd6301_logic.cpp)
sont autonomes. Ils exécutent les instructions du 6301, puis vérifient les
octets déposés en RAM, les dates de transmission ou le vecteur atteint.
Ce sont des contrôles du modèle dérivés du manuel. Le grade A demanderait
des relevés sur un clavier identifié.

## Dix vérifications

| N° | Question | Conclusion du manuel [B] | Contrôle dans NeoST |
|---|---|---|---|
| 1 | RAM accessible avec RAME à zéro ? | Non. Le bit 6 de $14 coupe les accès à la RAM interne, p. 162-163 et 246. | Relire une sentinelle après une tentative d'écriture puis réactivation. |
| 2 | $14 est-il constant ? | Non. STBY est lisible et modifiable. Il tombe si l'alimentation est perdue. RES remet RAME à un, p. 162-163. | Écrire les deux bits séparément et faire un reset sous tension. |
| 3 | Que charge STD $09 ? | L'écriture haute précharge $FFF8. L'écriture basse de la paire engage les deux octets, fig. 2-5-2 p. 147 et p. 238. | Reprendre $5AF3 de la figure et vérifier les modes direct, indexé et étendu. |
| 4 | Comment lire à cheval sur une retenue ? | La lecture haute mémorise le bas, p. 237. TOF se pose au passage à zéro et s'efface par TCSR puis $09, p. 150. | LDD lit $F7FF même si le compteur passe à $F800. Une lecture de $0A seule laisse TOF posé. |
| 5 | Quand la comparaison est-elle suspendue ? | Pendant l’écriture haute du registre de comparaison ou du compteur et le cycle suivant, p. 148. | Viser les deux cycles de STD et leur successeur. Vérifier la reprise immédiate de la comparaison. |
| 6 | P21 est-elle une sortie générale ? | Non. C’est une entrée ou la sortie du timer. L’égalité transfère OLVL à P21, p. 142-143, 147 et 149. | Une écriture du port et un changement d’OLVL après le transfert conservent le niveau mémorisé. |
| 7 | Un mauvais stop écrase-t-il le dernier octet reçu ? | Le V1 conserve RDR et signale ORFE. Le HD6303R1 est différent, p. 127 et 156. | Provoquer la faute avec RDR plein, puis avec RDR déjà lu. |
| 8 | Une lecture de statut acquitte-t-elle une erreur ultérieure ? | Le couple TRCSR puis RDR acquitte les drapeaux vus à la lecture de TRCSR, p. 152-153 et 156. | Provoquer un débordement entre les lectures et vérifier que ORFE reste à acquitter. |
| 9 | L’émetteur est-il toujours à E/128 ? | Les deux modes internes offrent E/16, E/128, E/1024 et E/4096. Le mode externe attend huit fronts par bit, tables 2-6-1 et 2-6-2 p. 153-155. | Mesurer le préambule puis deux octets successifs dans les huit combinaisons internes. Sans horloge, aucun départ. |
| 10 | Quand le récepteur sort-il de WU ? | Après dix bits consécutifs à un, p. 152. | Vérifier le seuil à chaque débit et introduire un zéro avant la fin. |

[B] Les chronogrammes des instructions, p. 176-178, incluent la lecture de
l'opcode suivant. Par exemple, STD direct écrit aux cycles 2 et 3 de ses
quatre cycles. Le LDD direct qui suit échantillonne l’octet haut trois fronts
après l’écriture basse. Le contrôle de $5AF3 attend donc $5AF6.

## Limites à mesurer sur le clavier

- [F] Bits inutilisés de $14 et lecture sans RAM externe en mode 7. Un
  programme en ROM doit conserver en accumulateur la valeur lue à $80 avec
  RAME à zéro, réactiver la RAM, puis la transmettre avec les lectures de $14.
  Une routine exécutée dans la RAM qu’elle désactive ne convient pas.
- [F] La paire d’écritures consécutives est documentée. Pour connaître la
  durée de conservation de l’octet haut, séparer STAA $09 et STAB $0A par
  un nombre croissant de NOP, puis lire le compteur. NeoST garde l’octet
  haut jusqu’à validation ou reset.
- [F] Le débit interne règle la durée des mots. La liaison avec l’ACIA
  transporte encore des octets dans le sens clavier vers ST. Pour établir
  les erreurs de réception à débits différents et la phase initiale,
  relever P24 et l’horloge de réception du 6850 ensemble. Le modèle ne
  fournit pas de train d’horloge externe sur P22.

## Rejouer

```sh
SDL_AUDIODRIVER=dummy SDL_AUDIO_DRIVER=dummy python3 tools/run_all.py --tier fast --step selftest
SDL_AUDIODRIVER=dummy SDL_AUDIO_DRIVER=dummy python3 tools/run_all.py --tier full --step ikbd-menus
SDL_AUDIODRIVER=dummy SDL_AUDIO_DRIVER=dummy python3 tools/run_all.py --tier full --step previous-states
```

Le deuxième banc utilise les fichiers privés locaux et monte des copies.
Le format 107 ajoute au bloc optionnel du clavier le contrôle de RAM,
la valeur haute en attente, son indicateur de validité et l’inhibition du
comparateur. À la reprise d'un ancien format, la RAM est activée sans
écriture ni inhibition en attente.
