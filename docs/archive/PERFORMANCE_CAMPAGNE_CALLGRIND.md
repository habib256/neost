# Campagne callgrind d'avant la 0.7.0 : profil de départ et fausses pistes

Ce que couvre ce fichier : le profil callgrind de départ, le récit des essais sur l'ordonnanceur et sur le bus, et le
profil final de la campagne d'optimisation menée avant la 0.7.0 (dossier clos).
D'où vient le texte : `docs/PERFORMANCE.md` §§ 2, 3.1, 3.2 et 6, retiré lors du nettoyage du 2027-01-01.
Document vivant qui y renvoie : [docs/PERFORMANCE.md](../PERFORMANCE.md), §§ 2 et 6.

> Archivé depuis `docs/PERFORMANCE.md` §§ 2, 3.1, 3.2 et 6. Campagne menée avant la 0.7.0, sur le cœur 68000 que Moira
> officiel a remplacé depuis. Les optimisations et leurs invariants restent dans
> [PERFORMANCE § 3](../PERFORMANCE.md#3-les-optimisations-et-ce-quelles-paient), le gain cumulé dans
> [§ 4](../PERFORMANCE.md#4-gain-cumulé-du--3-st-avant-la-070).

Les numéros de section sont ceux du document d'origine.

## 2. Le profil de départ (boot TOS 1.62, 300 trames)

| Poste | % des instructions | Cause |
|-------|--------------------|-------|
| `Scheduler::runTo` + `scanNextDue` | **17,7 %** | deux balayages linéaires des 19 sources pour trouver le minimum |
| `Bus::read16` / `read8` + `mmuTranslate` | **20 %** | décodage MMU **refait à chaque octet** |
| `Shifter::decodeLineIndices` | 6,6 % | dé-entrelacement des bitplanes **bit à bit** |
| `Bus::busFaultN` | 5,5 % | testé à chaque accès CPU, presque toujours pour rien |
| `Shifter::renderLine` | 4,8 % | conversion `$0RGB → ARGB` **par pixel** |
| `NeostMoira::sync` | 7,4 % | appelé à chaque groupe de cycles |

Total : **6 665 M** instructions.

## 3.1 Ordonnanceur — du balayage linéaire au minimum tenu à jour

Ce que fait `Scheduler` et les deux balayages de départ : [PERFORMANCE § 3.1](../PERFORMANCE.md#31-ordonnanceur--du-balayage-linéaire-au-minimum-tenu-à-jour).

Trois changements successifs, dont **le deuxième a été une fausse piste
instructive** :

1. **Masque `armed_`** — un bit par source armée, parcouru par `__builtin_ctz`.
   Gain réel mais limité : en régime établi **~14 des 19 sources sont armées**,
   le masque ne retire qu'un quart des tours. − 9,7 % au total.

2. **Minimum sans branche** (essayé puis **abandonné**) — un miroir du tableau où
   « inactif » vaut `INT64_MAX`, balayé sans aucun test. Séduisant sur le papier
   (vectorisable, zéro mauvaise prédiction), mais **+1,4 % d'instructions** :
   parcourir systématiquement 19 entrées coûte plus que d'en sauter 5. Retiré.

3. **Le vrai coupable** — le balayage chaud n'était pas celui qu'on croyait. Le
   profil l'attribuait à `Machine::runFrame`, parce que l'appelant chaud est
   `sched.nextDue()` **dans la boucle de trame**, une fois par bloc CPU. La
   correction n'est donc pas d'accélérer le balayage mais de **ne plus le faire** : `runTo` calcule le minimum
   pendant sa passe de dispatch, `schedule()` tient `nextDue_` exact et `nextDue()` répond en O(1). Le montage
   retenu et sa garde `assert` sont décrits dans [PERFORMANCE § 3.1](../PERFORMANCE.md#31-ordonnanceur--du-balayage-linéaire-au-minimum-tenu-à-jour).

## 3.2 Bus — le piège de la fenêtre ROM

> **Piège rencontré** : la première version ne traitait que la RAM et ne rendait
> que −4,4 %. Le profil montrait `read8Slow` toujours chaud — parce que **le code
> du TOS s'exécute depuis la ROM** : chaque mot d'opcode passait par le chemin
> lent. Ajouter la fenêtre ROM au chemin rapide a fait passer le gain à −20 %.

## 6. Ce qui restait sur la table (profil final de la campagne)

> **Mesuré avant la 0.7.0** : trois de ces quatre postes sont dans Moira ou dans son
> enveloppe, que le cœur officiel a remplacés. Refaire le profil
> ([PERFORMANCE § 1](../PERFORMANCE.md#1-refaire-le-profil)) sur ce cœur
> ([`TODO.md`](../../TODO.md) § 9) avant d'optimiser quoi que ce soit ici.

Par ordre de poids dans le profil final, avec la raison de ne pas y avoir touché :

| Poste | Part | Pourquoi c'est resté |
|-------|------|----------------------|
| `NeostMoira::sync` | 12 % | appelé à chaque groupe de cycles ; le réduire demande de toucher la granularité SYNC de Moira, c'est-à-dire le cœur du modèle cycle-exact |
| `Scheduler::runTo` (dispatch) | 10 % | ~2 passes par appel, l'une pour déclencher l'autre pour constater qu'il n'y a plus rien ; supprimer la seconde suppose de savoir qu'un callback n'a pas touché l'ordonnanceur |
| `NeostMoira::read16` | 9 % | déjà réduit à l'essentiel (fenêtre blitter, bus error, créneau bus, latch) ; chaque test correspond à un comportement matériel |
| `Moira::read<>` | 8 % | code tiers vendorisé |
