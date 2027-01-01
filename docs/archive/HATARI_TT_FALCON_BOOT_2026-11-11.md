# Oracle Hatari en TT et en Falcon : relevé initial du 2026-11-11 (archive)

- **Ce que couvre ce fichier** : le premier démarrage de l'oracle Hatari en TT et en Falcon jusqu'au bureau GEM (écrans, VBL,
  durées) et la recette pour retrouver les ROM EmuTOS 512 Ko et 256 Ko depuis leur source.
- **D'où vient le texte** : relevé retiré de `docs/HATARI_AUTOMATION.md` (l. 605) lors du nettoyage du 2027-01-01.
- **Document vivant qui y renvoie** : [HATARI_AUTOMATION.md](../HATARI_AUTOMATION.md#démarrer-loracle-en-tt-et-en-falcon),
  § « Démarrer l'oracle en TT et en Falcon ».

## Oracle Hatari en TT et en Falcon : relevé initial du 2026-11-11

Dossier clos. Relevé initial pour la
[feuille de route TT030](../../TODO.md#1-feuille-de-route-du-tt030--mesures-sur-le-fer) et le Falcon :
l'oracle alors épinglé (`f0736b24`, v2.6.1-devel) démarre les deux machines **jusqu'au bureau
GEM**, en headless, avec un EmuTOS 512 Ko. Aucun code NeoST n'y est engagé. La commande, les
limites et ce que `--machine` impose restent dans
[Démarrer l'oracle en TT et en Falcon](../HATARI_AUTOMATION.md#démarrer-loracle-en-tt-et-en-falcon).

### Écrans et durées vérifiés

**Vérifié** (captures PNG relues à l'œil, build épinglé, macOS) :

- **TT** : écran d'accueil EmuTOS « CPU type M68030 · Machine Atari TT · ST-RAM 4 MB ·
  Alt-RAM 16 MB » vers la VBL 450, **bureau GEM** (menu Desk/File/View/Options, disques
  A et B, corbeille, imprimante) à la VBL 1 100, stable à 1 400. AVI 640×480, ~9 s pour
  600 VBL, ~17 s pour 1 500.
- **Falcon** : accueil « M68030 · Atari Falcon · ST-RAM 4 MB » vers la VBL 600, bureau
  GEM à la VBL 1 300. AVI 640×480, ~15 s pour 1 500 VBL.

### Retrouver la ROM EmuTOS depuis sa source

**Retrouver la ROM depuis sa source, hors du dépôt** (depuis le 2026-12-04, `roms/etos512us.img`
et `roms/etos512fr.img` sont versionnées, mêmes empreintes) :

```sh
curl -fsSL -o /tmp/etos512.zip \
  "https://downloads.sourceforge.net/project/emutos/emutos/1.4/emutos-512k-1.4.zip"
echo "1ef7bd25f61bcfc66d19debc2f0ebb0d5e5ba811ccd7f0fddfcb105bb72d1663  /tmp/etos512.zip" \
  | shasum -a 256 -c
unzip -o -q /tmp/etos512.zip -d /tmp/etos512
ROM=/tmp/etos512/emutos-512k-1.4/etos512us.img
```

Même recette pour le paquet de 256 Ko :

```sh
curl -sL -o /tmp/e.zip "https://downloads.sourceforge.net/project/emutos/emutos/1.4/emutos-256k-1.4.zip"
unzip -o /tmp/e.zip -d /tmp/e && cp /tmp/e/emutos-256k-1.4/etos256us.img roms/
```

Le paquet `256k` contient toutes les langues (`etos256us.img`, `etos256fr.img`, …). Le
paquet `192k` est pour ST/STE (TOS 1.x), le `256k` pour Mega ST/STE/TT/Falcon (TOS 2.x/3.x).
