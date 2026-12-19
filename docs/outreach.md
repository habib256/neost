# Visibilité et contacts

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

**Ce qui aiderait plus qu'une annonce** : la recette de cours ; l'installation de la Workstation sans terminal ; un essai sur
un vrai téléphone et sous Safari ; des pochettes dans la bibliothèque ; pour les archivistes, une option qui garde les
écritures à part des images `.st` et `.msa`.

## Ce qu'une annonce peut affirmer aujourd'hui

| À dire | À ne pas dire encore |
|---|---|
| Cœur 68000 Moira, exact au cycle ; ST, Mega ST, STE, Mega STE, TT030, Falcon030 | TT et Falcon « exacts au cycle » : leur 68030 ne l'est pas. Une date pour un JIT 68030/040 : il n'existe pas |
| Décodeurs IPF et STX intégrés, sans `libcapsimage` | |
| EmuTOS inclus, démarrage sans ROM | « TOS intégré » : aucun TOS d'Atari n'est livré |
| Ports MIDI, synthé General MIDI intégré, MT-32 avec les ROM de l'utilisateur | |
| Symboles DRI, GST et `nm`, points d'arrêt par nom, carte de chaleur, `--server` ; à partir de la 0.7.9, débogage au tuyau et pont MCP par stdio (`tools/neost_mcp.py`) | Symboles DWARF : NeoST n'en fournit pas. Le pont MCP avant la publication de la 0.8.0 |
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

**Fiche de presse à écrire.** Les sites reprennent les versions d'eux-mêmes, et complètent quand un texte leur manque. Une
page courte en anglais et en français, dans le dépôt : ce que fait NeoST, ses limites, sa licence, l'aide de l'IA, trois
images, une vidéo de 20 à 30 secondes. Rien d'absolu : ni « fidélité parfaite », ni « sans bug ».

## D. NeoST Megademo

Aucun canal retenu. D'abord un petit nombre de volontaires, intéressés par la création assistée par IA. Leur donner
une fiche qui dit :

- **les rôles** : ce que l'auteur a décidé, écrit ou réglé ; ce que l'IA a produit (code, images) ;
- **les crédits** : [sources](https://github.com/habib256/neostgames/blob/main/demos/neostmegademo/README.md) et remerciements. Dire qu'un groupe est remercié, jamais
  qu'il a participé ;
- **les limites** : ce qui a été vu sur le fer, et ce qui ne l'a été que dans NeoST ([bilan](https://github.com/habib256/neostgames/blob/main/demos/neostmegademo/BILAN.md)).

Demander ce qu'ils en retiennent, pas de la défendre ailleurs.

## Règles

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

## Vidéos NeoST 0.7.6 — premier montage du 12 décembre 2026

Trois MP4 déposés sur le Bureau de l’auteur, sans publication sur YouTube.
Cette première série sert de référence pour le prochain montage. Les minutages
ci-dessous sont ceux des vidéos livrées, en secondes.

| Fichier | Déroulé | Message |
|---|---|---|
| `The Demo.mp4` · 23 s | 0–3 dégradés de *Closure* (Sync), 3–7 logo Sync, 7–11 textes superposés, 11–16 *The Overscan Demos* (Paulo Simoes), 16–23 retour aux effets de palette | Montrer la précision du 68000. Les deux démos tournent en profil ST. |
| `The Music.mp4` · 21 s | 0–2 ouverture de `JAMMER.ALL`, 2–6 lecture dans Cubase Lite, 6–10 cinq pistes, 10–14 transport à 114 BPM, 14–21 arrangement complet | Faire entendre le synthétiseur General MIDI intégré sur Mega STE à 16 MHz. |
| `The Falcon.mp4` · 25 s | 0–2 chargement de FreeMiNT 1.19, 2–7 XaAES puis TeraDesk, 7–11 menu de Doom shareware avec BadMooD, 11–25 exploration du premier niveau | Montrer deux sessions web distinctes. FreeMiNT utilise le Falcon 68040, Doom le profil DFB1 à 50 MHz. |

### Méthode de capture et de montage

1. Servir le répertoire local `wasm/` en HTTP sur `127.0.0.1`. Ouvrir Chrome
   sans interface avec un profil temporaire. Le pilote Node.js reprend le serveur
   et le pilotage de Chrome de [`tools/check_web_jspi.mjs`](../tools/check_web_jspi.mjs).
   Charger `index.html?demo=` avec `closure`, `overscan`, `cubase`, `freemint` ou `doom`.
2. Attendre que le cœur et le son soient prêts. Piloter le clavier et la souris
   émulés depuis la page. Pour l’overscan, passer les deux écrans avec Espace.
   Dans Cubase Lite, ouvrir `A:\SONGS\JAMMER.ALL` par *File → Open*, puis
   appuyer sur Entrée du pavé numérique. Dans Doom, ouvrir le menu avec Échap,
   lancer une partie et enregistrer plusieurs déplacements dans *Hangar*.
3. Enregistrer directement le canevas avec `canvas.captureStream(50)` et la
   sortie Web Audio de NeoST avec `createMediaStreamDestination()`. Réunir les
   pistes dans `MediaRecorder` (WebM, VP8 à 5,5 Mbit/s demandés, Opus).
   Les prises obtenues avoisinaient 30 images/s malgré les 50 demandées.
4. Repérer les plans sur des planches de vignettes FFmpeg. Couper les attentes,
   agrandir l’image au plus proche voisin dans une zone de 1280 × 800 et recadrer
   les détails de Cubase. Composer les titres anglais avec Python et Pillow.
   FFmpeg ajoute la forme d’onde, la progression et les fondus. Chaque volet
   garde sa couleur, le crédit du logiciel et l’adresse du [site jouable](https://habib256.github.io/neost/).
5. Utiliser une piste continue par montage. Le son de *Closure* accompagne
   aussi l’overscan, celui de Cubase commence dès le sélecteur de fichier et
   celui de Doom couvre le démarrage silencieux de FreeMiNT. Ajuster le gain
   par vidéo, limiter les crêtes et contrôler le niveau avec `ebur128`.
6. Exporter en MP4 16:9, 1920 × 1080 à 30 images/s, H.264 (`libx264`, CRF 16,
   `yuv420p`, `+faststart`) et AAC stéréo à 224 kbit/s. Vérifier les pistes et
   les durées avec `ffprobe`, examiner les vignettes puis décoder chaque MP4 du
   Bureau jusqu’au bout avec `ffmpeg -v error -xerror -i "The Demo.mp4" -f null -`.

### À reprendre pour la deuxième série

- **Reproductibilité.** Les rushes ont été supprimés faute de place. Les scripts
  provisoires de `/tmp/neoClips/` (`take.mjs`, `edit.py`, `demo.py`, `render`) ne
  sont pas versionnés. Avant la prochaine prise, conserver le pilote, les actions
  envoyées à chaque démo, les minutages et les rushes hors du répertoire temporaire.
- **Fluidité et lisibilité.** Tester une capture PAL à 50 images/s effectives
  sur les défilements de *Closure*. Comparer sur téléphone le cadre actuel avec
  une version où l’émulation occupe davantage d’espace et les titres sont plus courts.
- **Son et transitions.** Faire coïncider la première note avec le lancement de
  la lecture dans Cubase. Montrer le changement de profil dans le menu web entre
  FreeMiNT et Doom et faire entrer le son de Doom à ce moment-là.
