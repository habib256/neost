# Oracle différentiel : deux points de Super Sprint sans trame identique (2026-09)

Ce que couvre cette archive : le détail d'une séance de mesure de `tools/drive_oracle.py` (NeoST contre Hatari, graine 1,
Super Sprint), soit les deux points où aucune trame identique n'a été trouvée au-delà d'un chargement disque.
Texte d'origine de la ligne 554 de [`docs/SERVER.md`](../SERVER.md), sorti de ce document lors du nettoyage du 2027-01-01.
Le document vivant [SERVER.md § Oracle différentiel](../SERVER.md#9-oracle-différentiel--toolsdrive_oraclepy) y renvoie ;
il garde la règle, le tableau des décalages et ses deux réserves.

## Règle gardée par le document vivant

Le décalage NeoST↔Hatari saute à chaque chargement disque, et une comparaison n'est fiable que si l'ancre et la cible ne
sont pas séparées par un chargement. Oracle utilisé : clone Hatari **non épinglé** (`981f291`), voir les réserves du
document d'origine.

## Les deux points sans trame identique

**Deux points de mesure qu'il faut lire pour ce qu'ils sont — des mesures, pas des verdicts d'émulation :**

- trame 2500, sans entrée : aucune trame identique sur **901 images** (±450) ; la plus proche à **305 px** (0,27 % de la
  zone comparée), et l'écart est *localisé* — 22 scanlines de 16 px, soit un petit élément animé déphasé, pas un défaut
  de rendu réparti. Soit le décalage a dépassé la fenêtre, soit les deux programmes ne sont plus dans le même état après
  avoir chargé à des vitesses différentes. Ce n'est **pas** une divergence d'émulation établie ;
- même chose en pleine course (trame 3400, script de conduite, ±300 soit 601 images) : aucune identique, la plus proche à
  587 px, et **au centre de la fenêtre** — un simple décalage de numérotation ferait chuter l'écart autour d'une trame
  précise. Entre l'ancre (au titre) et la cible il y a un chargement de piste : les entrées de conduite tombent donc à
  des instants-programme différents, ce qui suffit à expliquer deux courses différentes.

## Ce qui trancherait : réancrer après le chargement

Pour aller au-delà, il faudrait **réancrer après le chargement** (feu au titre, puis réalignement sur l'écran d'attente,
puis conduite) : l'outil ne sait aujourd'hui aligner que sur une trame sans entrée (item du [TODO](../../TODO.md)
« Oracle différentiel : réancrer après un chargement »).
