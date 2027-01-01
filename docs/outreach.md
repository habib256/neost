# Visibilité et contacts

**Quand l'ouvrir** : avant d'annoncer NeoST, de répondre en public au nom du projet ou de proposer un lieu où en parler.
**Ce qu'il contient** : publics et ordre des démarches, ce qu'une annonce peut affirmer, fiche à remplir avant de proposer
un lieu, lieux, règles de prise de parole publique, lecture des retours. Les tâches sont au [`TODO.md`](../TODO.md), item « Visibilité ».

Plan noté le 2026-12-12, revu le 2026-12-17 : le public d'abord, le canal ensuite. C'est l'auteur qui publie et
prend contact. Liens ouverts le 2026-12-12 ; Atari-Forum, AtariAge et Demozoo refusent les accès automatiques (403),
à ouvrir dans un navigateur.

Ce fichier est public. Il ne nomme ni ne cite aucun particulier, et ne reprend rien d'un groupe privé.

## Trois sujets, trois publics

Une fonction réussie ne dit pas qui veut la voir. L'émulateur, le poste de travail et la démo se présentent
séparément, chacun à ceux qui en ont l'usage.

| Sujet | Public | Ce qu'il vient chercher | Ce qui l'atteste |
|---|---|---|---|
| **NeoST, l'émulateur** | Joueurs et utilisateurs d'Atari | Lancer ses disquettes sans réglage, sur son ordinateur ou dans le navigateur | Un retour public sur la lisibilité en 4K, corrigé en 0.7.7 ([#47](https://github.com/habib256/neost/issues/47)) |
| **NeoST, l'outil** | Enseignants et développeurs 68000 | Un poste sans installation, un débogueur, des essais reproductibles | Un cours d'assembleur passé sur la version web ([#45](https://github.com/habib256/neost/issues/45)) |
| **NeoST Megademo** | Curieux de la création assistée par IA | Voir ce que ces outils produisent sur une machine de 1985, et comment | Aucune mesure à ce jour : à essayer auprès de volontaires |

**La Megademo ne s'adresse pas à la scène démo**, même hors concours (décision de l'auteur, sans échéance). Dans ce
milieu, la façon de produire le code, l'image et le son fait partie de l'œuvre jugée :

- [Revision 2026](https://2026.revision-party.net/competitions/general-rules) refuse tout contenu d'IA générative,
  dans tous ses concours.
- [Assembly Summer 2026](https://assembly.org/en/events/summer26/info-en/demo-competition-rules) le refuse aussi, sauf
  là où un concours l'autorise, comme *AI Coding (Vibe Demo)*. Les **outils** restent admis, même développés avec une
  IA : un émulateur n'est pas jugé comme une œuvre.

Règlements lus le 2026-12-17 ; les relire avant de s'y appuyer.

Une annonce de l'émulateur ne prend donc pas la Megademo pour vitrine : elle montre un logiciel que son public
connaît déjà.

## Par où commencer

Classement du 2026-12-17, selon ce que NeoST apporte déjà à chacun et non selon la taille du public. Une seule
démarche à la fois ; passer à la suivante quand on sait si la précédente a servi.

| | Public | Ce que NeoST lui apporte | Premier pas | Continuer si |
|---|---|---|---|---|
| 1 | Développeurs 68000, enseignants | Un ST dans le navigateur avec C: et D:, un débogueur symbolique, une carte de chaleur, le pilotage par `--server` | Publier une recette de cours en anglais, tirée de [#45](https://github.com/habib256/neost/issues/45), puis un message dans *Coding* d'Atari-Forum | Quelqu'un l'essaie et nomme son programme |
| 2 | Musiciens MIDI | Clés Steinberg et C-Lab émulées, ports MIDI réels, synthé intégré | **Demander un essai**, sans annoncer : aucune clé n'a été confrontée à un logiciel original ([extensions](EXTENSIONS.md)) | Un possesseur essaie sa copie d'origine |
| 3 | TT, Falcon, FreeMiNT | FreeMiNT et Linux, réseau intégré, SCSI, IDE | Attendre la Workstation installable depuis l'application ([TODO](../TODO.md)), puis la montrer | Des questions sur l'usage, pas seulement sur la vitesse |
| 4 | Possesseurs de vrais Atari | Leur mesure, créditée et gradée [A] dans le code | Une demande précise et courte : un signal, une machine | Une mesure arrive |
| 5 | Joueurs | Jouer dans le navigateur, sans ROM ni installation | Le fil officiel d'Atari-Forum, puis AtariAge | Des essais avec la machine et le jeu nommés |
| 6 | RetroArch, consoles portables | Le cœur libretro | Le proposer à l'équipe libretro ; aucune annonce aux joueurs avant | Le cœur est accepté |

Plusieurs émulateurs ST sont actifs : dire ce que NeoST permet de faire, pas qu'il est plus précis. Ne comparer qu'avec
une mesure publiée, et sans dénigrer.

**Ce qui aiderait plus qu'une annonce** : liste tenue par l'item « Visibilité » du [`TODO.md`](../TODO.md).

## Ce qu'une annonce peut affirmer aujourd'hui

Tableau au 2027-01-01 : la 0.8.0 est publiée (2026-12-30), seule la ligne du débogueur a été revue ce jour.

| À dire | À ne pas dire encore |
|---|---|
| Cœur 68000 Moira, exact au cycle ; ST, Mega ST, STE, Mega STE, TT030, Falcon030 | TT et Falcon « exacts au cycle » : leur 68030 ne l'est pas. Une date pour un JIT 68030/040 : il n'existe pas |
| Décodeurs IPF et STX intégrés, sans `libcapsimage` | |
| EmuTOS inclus, démarrage sans ROM | « TOS intégré » : aucun TOS d'Atari n'est livré |
| Ports MIDI, synthé General MIDI intégré, MT-32 avec les ROM de l'utilisateur | |
| Symboles DRI, GST et `nm`, points d'arrêt par nom, carte de chaleur, `--server` ; à partir de la 0.7.9, débogage au tuyau et pont MCP par stdio (`tools/neost_mcp.py`) | Symboles DWARF : NeoST n'en fournit pas |
| Version jouable dans le navigateur, environ 1,5 Mo avant le premier écran, commandes tactiles | « Testée sur téléphone » ou « sur Safari » : essais faits sur ordinateur, tailles d'écran simulées |
| Cœur libretro présent dans le dépôt | « Disponible dans RetroArch » : il n'a pas encore été proposé à l'équipe libretro |
| Megademo : faite avec l'aide d'une IA ; des extraits filmés sur un 1040 STE réel de 1 Mo | « Testée sur un vrai ST » : aucun ST sans E, ni la démo entière, n'a été vu sur le fer |

## Avant de proposer un lieu

Remplir cette fiche. S'il manque de quoi répondre, observer le lieu et ne rien proposer.

1. **Qui parle**, et qui lit sans parler ? Ne pas conclure d'après les plus bruyants.
2. **Que protège ce public** : le fait main, la préservation, le jeu, l'outil, l'entraide ?
3. **Quelles règles** écrites, lues à leur source et datées ? Quelle pratique constatée ? Exemple :
   [Applefritter](https://www.applefritter.com/aup) (Apple II) interdit de publier un texte généré par un modèle de
   langage ; cette règle vise les messages, pas les logiciels.
4. **Comment ont été reçus des sujets proches** : un cas favorable, un critique, un resté sans réponse.
5. **Que coûte une réponse**, à l'auteur comme à ceux qui répondraient ?
6. **De quoi parle-t-on** : l'œuvre, le code, l'outil ou le texte de l'annonce ? L'aide d'une IA se dit pour chacun.
7. **Quand s'arrêter** : la condition est fixée avant de publier.

Noter le lien exact, la date et le degré de confiance.

## A. Wikis techniques

Sujet : l'émulateur. Des pages de référence, sans fil à animer : à faire en premier.

- **[Emulation General Wiki](https://emulation.gametechwiki.com/index.php/Atari_ST_emulators)**, page *Atari ST
  emulators* : NeoST n'y figure pas (2026-12-12). L'ajouter à la section *Emulators*, à côté de Hatari et de
  Steem SSE, avec les points du tableau ci-dessus.
- **[Atari-Wiki](https://atari-wiki.co.uk)**, section *Emulators* : créer une fiche avec les liens macOS, Windows,
  Linux et web.

Suivi de ces deux ajouts : item « Visibilité » du [`TODO.md`](../TODO.md).

## B. Forums

Sujet : l'émulateur ou l'outil, jamais la Megademo. Fiche à remplir pour chacun avant le premier message.

- **[Atari-Forum](https://www.atari-forum.com)**, *Emulation → Other emulators & tools* : un seul fil officiel,
  *[Release] NeoST - Cycle-accurate ST/STE emulator, with TT030 and Falcon030*, mis à jour aux versions majeures.
  Un message distinct seulement si le sujet l'est : *Coding* pour le débogueur, *MIDI Software and Hardware* pour les clés.
  Le forum a une catégorie *AI Related* ; demander à la modération si un émulateur développé avec une IA doit y aller.
  [Règles](https://www.atari-forum.com/app.php/rules) : pas le même message dans plusieurs sections.
- **[AtariAge](https://forums.atariage.com/forum/20-atari-sttt-falcon-computers/)**, *Atari ST/TT/Falcon Computers* :
  un fil pour les joueurs. EmuTOS inclus, IPF et STX sans greffon, son MIDI sans configuration.
- **[Atari-Home.de](https://forum.atari-home.de/index.php?board=12.0)**, section *Emulatoren* : un message en
  anglais. Communauté active sur TT030 et Falcon030, pour la musique et FreeMiNT.
- **[Forum d'exxos](https://www.exxoshost.co.uk/forum/)** : entraide matérielle, le lieu d'une demande de mesure sur le fer.
  Ses [règles](https://www.exxoshost.co.uk/forum/app.php/rules) demandent de déclarer l'IA dans tout travail publié, et
  admettent l'IA comme outil. Premiers messages validés par un modérateur.
- **[yAronet](https://www.yaronet.com/forums/9)**, *Forum Atari* : francophone, pour l'outil et l'enseignement. Règles à lire.
- **[r/atarist](https://www.reddit.com/r/atarist/)** : vidéo de 20 secondes (jeu, MIDI ou Falcon), avec le lien web
  jouable.

## C. Blogs, chaînes et bases de données

- **AtariCrypt** ([blog](https://ataricrypt.blogspot.com), [YouTube](https://www.youtube.com/@AtariCrypt)) :
  proposer un essai de l'émulateur par les commentaires du blog ou le Discord ; montrer le rendu CRT et le lancement
  des jeux STE.
- **[Indie Retro News](https://www.indieretronews.com)** : proposer l'annonce d'une version majeure, vidéo à l'appui.
- **[Demozoo](https://demozoo.org)** : **en veille**. C'est un lieu de la scène démo. Répondre à une question sur
  l'émulateur reste possible ; n'y inscrire ni n'y annoncer la Megademo.

**Fiche de presse.** Les sites reprennent les versions d'eux-mêmes, et complètent quand un texte leur manque. À écrire :
contenu et suivi dans l'item « Visibilité » du [`TODO.md`](../TODO.md).

## D. NeoST Megademo

Aucun canal retenu. D'abord un petit nombre de volontaires, intéressés par la création assistée par IA. Leur donner
une fiche qui dit :

- **les rôles** : ce que l'auteur a décidé, écrit ou réglé ; ce que l'IA a produit (code, images) ;
- **les crédits** : [sources](https://github.com/habib256/neostgames/blob/main/demos/neostmegademo/README.md) et remerciements. Dire qu'un groupe est remercié, jamais
  qu'il a participé ;
- **les limites** : ce qui a été vu sur le fer, et ce qui ne l'a été que dans NeoST ([bilan](https://github.com/habib256/neostgames/blob/main/demos/neostmegademo/BILAN.md)).

Demander ce qu'ils en retiennent, pas de la défendre ailleurs.

## Règles de prise de parole publique

1. **Un seul sujet par forum** : répondre dans le fil d'origine plutôt qu'en ouvrir un par version.
2. **Montrer avant de décrire** : chaque annonce porte une courte vidéo ou le lien web.
3. **Parler aux créateurs d'outils** : présenter `--server` et le débogage symbolique dans les sections
   *Coding*. Un développeur recommande ensuite l'émulateur à ses joueurs.
4. **Dire l'aide de l'IA dès le premier message**, en une phrase. Cela ne supprime pas le désaccord, mais personne ne la
   découvre après coup.
5. **L'auteur écrit ses messages lui-même** là où le lieu l'exige. Pas de texte généré sur un forum qui l'interdit,
   même retouché.
6. **Ne rien promettre** : ni date ni fonction à venir. Annoncer ce qui est livré.
7. **Ne pas solliciter de soutien public**, ni relancer un fil resté sans réponse.

## Lire les retours

- **Trois jugements distincts** : le résultat, la méthode et l'utilité de l'émulateur. On peut aimer une démo et
  préférer des pixels faits main, ou refuser la méthode et vouloir essayer l'émulateur.
- **Un silence ne dit rien** : ni rejet, ni accord. Le noter, sans lui prêter de motif.
- **Les téléchargements ne comptent pas des personnes** : une part vient de robots.
- **Quelques commentaires ne mesurent pas un public.** Relever à part les questions utiles, les essais (machine, mémoire,
  TOS), les corrections et les attaques.
- **Critiquer l'IA n'est pas une attaque.** Le travail, la rémunération et le contrôle créatif des artistes sont de
  vrais sujets ([étude de l'OIT](https://www.ilo.org/publications/generative-ai-and-media-and-culture-industry)).
  Répondre sur les faits, une fois.
- **Si l'échange devient personnel**, ne pas argumenter. Garder les faits ; l'auteur décide de saisir la modération.
- **Ce qui est dit en privé y reste** : ni nom, ni citation, ni capture sans accord.

Les retours techniques entrent dans [`TODO.md`](../TODO.md), sans nom s'ils viennent d'un lieu privé.

## Vidéos

Première série (trois MP4, NeoST 0.7.6, 2026-12-12), minutages et méthode de capture :
[archive](archive/videos-0.7.6.md). Suite : item « Visibilité » du [`TODO.md`](../TODO.md).
