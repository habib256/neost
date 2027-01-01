# Discipline de release — NeoST

(c) 2026 VERHILLE Arnaud. **Ce qu'il faut faire, dans l'ordre, pour poser une version.**

À ouvrir avant de changer le numéro de version, de taguer ou de publier. Le document donne la procédure en
huit étapes, le renvoi aux dossiers des versions passées, l'état de la signature des paquets avec la recette de
notarisation, et la table des contrôles automatiques. `tools/check_release.py` (palier `fast`) garde ce qui est vérifiable par une machine ;
le reste est ci-dessous.

## Vérification locale

Lancer `python3 tools/check_release.py --verbose` sur le dépôt et
`python3 tools/check_release_cases.py` pour tester le contrôle lui-même.
Les 100 cas de `tools/check_version_cases.py` créent des dépôts temporaires.
Ils vérifient notamment les dates, les annonces contradictoires, les déclarations Android
commentées et les titres d’archives. Le README et les notes doivent annoncer le même
format de sauvegarde. Lorsque la section « Après la x.y.z » est ouverte, le code
peut déjà écrire un format plus récent.

## La procédure

1. **Décider le numéro.** `MAJOR.MINOR.PATCH`. Un correctif de paquet qui ne change pas
   l'émulation → PATCH ; une fonctionnalité → MINOR. Ne pas sauter de numéro ; si un
   numéro est brûlé malgré tout, l'écrire au § *Numéros de version sautés* du
   `CHANGELOG.md` — le contrôle échoue tant que ce n'est pas fait.
2. **Synchroniser les versions** : `project(NeoST VERSION x.y.z)` dans
   `CMakeLists.txt` et « Version courante : **x.y.z** » en tête du `CHANGELOG.md`.
   Mettre aussi à jour `versionName` et `versionCode` dans `packaging/android/app/build.gradle`.
   Le code vaut majeur × 10 000 + mineur × 100 + correctif. Reporter la version dans
   `display_version` de `src/libretro/neost_libretro.info` et lancer `python3 tools/check_libretro_info.py`.
   `check_release.py` exige que les numéros de CMake et du CHANGELOG soient égaux **et** égaux à la dernière en-tête
   `## x.y.z — …`.
3. ⚠ **Reconfigurer, puis contrôler `--version`.** `NEOST_VERSION_STR` est une variable de
   **cache** CMake. `CMakeLists.txt` la ré-ensemence tout seul quand
   `project(VERSION)` change (`NEOST_VERSION_SEED`, message « version ré-ensemencée ») —
   **sauf** si une valeur a été forcée par `-DNEOST_VERSION_STR=…` dans ce dossier de build :
   elle est alors préservée et il faut repasser `-DNEOST_VERSION_STR=x.y.z`, sinon
   `--version` **ment**. Le `(commit …, built …)` qui suit la version, lui, ne ment pas :
   il est regénéré à chaque build par `cmake/BuildInfo.cmake` — un `+xxxxxxxx` derrière le
   hash signale un arbre de travail modifié, donc un binaire qui n'est PAS celui du tag.
4. **Écrire l'entrée de release** dans le `CHANGELOG.md` : ce que l'utilisateur gagne,
   pas la liste des commits.
   `CHANGELOG.md` ne garde que « Après la x.y.z » et la version courante, rangées par domaine (sous-titres `###`).
   Les versions closes sont archivées telles quelles, une série par fichier, sous `docs/archive/CHANGELOG_*.md`
   (0.8, 0.7, 0.6, 0.5 et avant, depuis le 2027-01-01). En ouvrant une nouvelle version : renommer « Après la x.y.z »
   en son en-tête `## x.y.z — … (date)`, rouvrir une section « Après la x.y.z » au-dessus, déplacer sans la récrire
   la version précédente à la tête de l'archive de sa série (fichier à créer quand la série commence,
   liens recalés : `docs/X.md` devient `../X.md`, le reste `../../…`) et ajouter sa ligne au tableau « Versions archivées » du `CHANGELOG.md`.
   Écrire aussi `docs/release-notes/x.y.z.md` (anglais, le texte de la Release GitHub) et
   mettre à jour le bandeau du `README.md` (« Latest release **x.y.z** (date) », lien vers
   ces notes, ligne « x.y.z writes **vNNN save states** »). `check_release.py` échoue tant
   que le bandeau ne nomme pas la dernière release du CHANGELOG ou que les notes manquent.
5. **`python3 tools/run_all.py --tier full`** — vert, sur un poste au repos. Le palier
   `full` porte les étalons pixel : c'est le seul qui interdit de publier une régression
   de rendu. **Les tests BLiTTER de Cyprian doivent y être verts, pas « NON
   EXÉCUTÉS »** : ils bloquent la publication. Liste, passes et références :
   [Tests BLiTTER de Cyprian](TEST_SOFTWARE.md#tests-blitter-de-cyprian-2026-12-10).
   **Les états de la version précédente se chargent encore**, si les notes le promettent : en
   produire avec le paquet publié (`neost-headless --save-state`, un par famille de machines)
   et les relire. Le banc [previous-states](../tests/previous_states/README.md)
   compare les reprises automatisées du palier `full`.
6. **La CI de `main` est verte — les DEUX workflows.** `Tests` ne suffit pas :
   `Artefacts (release)` construit et smoke-lance les huit paquets à chaque push de
   `main`. Avant de taguer :

   ```sh
   gh run list --workflow release.yml --branch main -L1   # le commit à taguer : success
   gh run list --workflow tests.yml   --branch main -L1
   ```

   Le job Debug ASan/UBSan dispose de 90 minutes pour compiler et exécuter
   le palier rapide. Une annulation sur délai laisse la publication bloquée.
   Le run doit porter sur le commit qu'on tague et conclure `success` (un run
   `cancelled` a été chassé par un push suivant : regarder le suivant). Un rouge de
   paquet se corrige avant le tag, car c'est le même workflow qui publiera : un aléa de
   runner se relance (`gh run rerun <id> --failed`), une casse se corrige. Un job resté
   sans runner (« not acquired by Runner ») est relancé seul par `rerun-runners.yml`,
   deux fois au plus, cinq minutes après l'échec ; tout autre échec attend la main. Rappel
   automatique : le job `release-watch` de `tests.yml` annote chaque push de `main`
   (avertissement + résumé du run, sans échec) quand le dernier run conclu de
   `release.yml` sur `main` est rouge.
7. **Taguer** : un tag annoté par release, `git tag -a x.y.z -m "…"`. Un seul par jour,
   sauf raison écrite. ⚠ **Le message du tag s'écrit en ANGLAIS**, comme l'interface et
   les journaux — c'est une publication, elle s'adresse au public, pas au mainteneur.
   Le job `publish` attend aussi les trois builds libretro. Leurs archives restent
   dans les artefacts du workflow. Pour une nouvelle Release GitHub, le job utilise
   les notes anglaises de `docs/release-notes/x.y.z.md` au commit testé. Une relance
   sur une publication existante remplace les fichiers et conserve le texte.
8. **Publier** : la CI construit les paquets. Vérifier que chacun porte ses licences
   (`GPL-3.0.txt`, `GPL-2.0.txt`, `THIRD-PARTY.txt` — huit jobs le vérifient) et que
   `check_licenses.py` est vert : tout composant livré doit être nommé avec sa licence.
   Les paquets sont 100 % libres par défaut (`packaging/stage_free_data.sh`) ; `NEOST_PACKAGE_NO_ATARI_TOS=0`
   ré-embarque des copies locales, pour un usage personnel seulement.

## Dossiers des versions passées

Les dossiers des versions 0.6.1 à 0.7.2 figurent dans [l’archive des publications](archive/RELEASES_PASSEES.md),
avec le retrait des releases 0.5.2 et 0.5.4, qui embarquaient des ROM Atari (clos le 2026-09-02). L'audit du
2026-08-27 qui a fait écrire cette procédure (chantier A37) et la mesure du `.dmg` 0.6 non scellé sont dans
[l'archive du CHANGELOG 0.6](archive/CHANGELOG_0.6.md).

## Signature et notarisation : état et recette

Rien ici ne bloque une publication. Le palier 1 attend une décision : item « Notarisation macOS » du
[TODO](../TODO.md).

- **Palier 0, fait.** `packaging/macos/package_macos.sh` scelle le bundle par une **signature ad-hoc** (binaire
  secondaire d'abord, bundle ensuite, garde `--verify --deep --strict`). Gatekeeper
  refuse toujours — il n'y a pas de Developer ID, aucune signature gratuite n'y change
  rien — mais le refus est « développeur non identifié », qui a une sortie : clic
  droit → Ouvrir. Un bundle non scellé donnait « NeoST est endommagé, placez-le dans la corbeille »,
  un **cul-de-sac** pour l'utilisateur.
- **Palier 1, ouvert** : Developer ID + notarisation, **99 $/an** (Apple Developer
  Program). Recette : `codesign --options runtime --timestamp` sur les deux binaires
  puis le `.app`, signer aussi le `.dmg`, `xcrun notarytool submit --wait` (clé API App
  Store Connect), `xcrun stapler staple` sur les deux — l'agrafe est ce qui fait que le
  premier lancement marche hors ligne. En CI : 4 secrets et un trousseau temporaire.
  Risque technique faible ici : Moira est un interpréteur, donc **pas de JIT**, l'écueil
  habituel du hardened runtime.
- **Windows** : le `.zip` reste non signé. Depuis juin 2023 la clé doit vivre sur un
  token FIPS ou un HSM, donc signer en CI impose un service de signature cloud ; un
  certificat OV (~200-400 €/an) n'éteint même pas l'avertissement SmartScreen tant que la
  réputation n'est pas bâtie. Et SmartScreen, lui, est un clic — pas un cul-de-sac.
  Mauvais rapport, à faire en dernier.

## Ce que la machine vérifie déjà

| Contrôle | Ce qu'il garde |
|---|---|
| `tools/check_release.py` | les trois numéros de version disent la même chose ; aucun numéro sauté en silence ; le bandeau du README et `docs/release-notes/` suivent la dernière release |
| `tools/check_licenses.py` | tout composant livré est nommé avec sa licence, README **et** `THIRD-PARTY.txt` |
| `tools/check_doc_claims.py` | les chiffres cités dans la doc se recomptent |
| `tools/check_doc_anchors.py` | les symboles cités existent encore |
| 8 jobs de CI | les fichiers de licence accompagnent chaque paquet |
| job `release-watch` (`tests.yml`) | un `Artefacts (release)` rouge sur `main` se voit dans les Tests (avertissement, pas un échec) |

### Contrôles et archives du CHANGELOG

- `tools/check_release.py` lit les en-têtes `## x.y.z` de `CHANGELOG.md` **et** de `docs/archive/CHANGELOG_*.md` :
  la dernière release se lit dans `CHANGELOG.md` seul, le compte des releases et les numéros sautés sur l'ensemble.
  Il échoue si l'index « Versions archivées » et les en-têtes des archives ne nomment pas les mêmes versions dans
  les mêmes fichiers, ou si une version a son en-tête à deux endroits. La section « Numéros de version sautés »
  reste dans `CHANGELOG.md`.
- `tools/check_doc_claims.py` suit la phrase « pack **165 → 12 Mio** » dans `docs/archive/CHANGELOG_0.6.md`
  (entrée de la 0.6).
