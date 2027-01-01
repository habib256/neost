# libcmini — copie vendorisée (NeoST)

Copie **versionnée directement dans le dépôt NeoST** (« vendorisée », plus de
`.git`) de **libcmini**, une **libC minimaliste** pour Atari ST / m68k-atari-mint,
qui remplace la MiNTLib pour produire des exécutables **très petits** (évite
l'overhead POSIX sur 68000).

C'est la **fondation C commune** aux libs de jeu type **AGT** (`dev/agt`) et **SGDL**
(OrionSoft) : toutes deux se compilent avec GCC `m68k-atari-mint` + libcmini.

## Provenance (vérifiée)

| | |
|---|---|
| **Amont**   | `https://github.com/freemint/libcmini` (projet FreeMiNT, libre) |
| **Release** | **`v0.54`** — dernière **release officielle** (`releases/latest` GitHub) |
| **Commit**  | `be8f0a6` (tag `v0.54`) |
| **Date**    | 2020-05-15 |
| **Licence** | **GNU LGPL** (cf. `LICENSE.txt`) — libre, redistribuable |

> `master` amont est bien plus récent (dev 2026) mais **non tagué** ; on fige la
> dernière **release** stable `v0.54` (choix « à jour ET vérifié »). Pour passer au
> dev : `git clone … && rsync` depuis `master`, puis mettre à jour commit/date ici.

## Contenu

Suivis par Git (`git ls-files dev/libcmini`, 295 fichiers) : `sources/` (implémentations libc et startups
`crt0.S` et `minicrt0.S`), `include/` (headers), `tests/`, `libcmini.*` (config du projet), `.travis/` et
`.travis.yml` (intégration continue de l'amont, inutilisée ici), `LICENSE.txt`, `README.md` (celui de l'amont),
`.gitignore` et cette note. Le `Makefile` de l'amont et `Make.config.local` n'en font pas partie : Git les ignore,
le premier est à reprendre de l’amont et le second à recréer avant de compiler. Une fois compilée : `libcmini.a` + startup (`crt0.o`), à lier
avec `-nostdlib`.

## Compiler

Chaîne GCC `m68k-atari-mint` et ses versions, commande `make`, fichiers ignorés à recréer et piège GCC 13 :
[chaîne m68k-atari-mint](../TOOLCHAIN_M68K_MINT.md) (§ « Piège GCC 13 ↔ libcmini v0.54 » et
[« Construire libcmini »](../TOOLCHAIN_M68K_MINT.md#construire-libcmini)).

## Mettre à jour

```sh
git clone https://github.com/freemint/libcmini.git /tmp/libcmini
cd /tmp/libcmini && git checkout v0.54   # ou master pour le dev
rsync -a --exclude='.git' /tmp/libcmini/ dev/libcmini/   # puis MAJ commit/date ci-dessus
```
