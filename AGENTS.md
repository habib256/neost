# NeoST — consignes pour agents

NeoST émule l’Atari ST, le Mega ST, le STE, le Mega STE, le TT030 et le Falcon030. C++17, projet solo, GPLv3.

**Lire [`CLAUDE.md`](CLAUDE.md) avant toute action.** Malgré son nom, il vaut pour tout agent, quel que soit le modèle :
règles, table de routage (quel document, quel code, quel banc pour chaque sujet), commandes et pièges. Il est la seule
source : ne rien recopier ici.

Si vous ne pouvez pas le lire, au minimum :

- Le vrai matériel prime sur les émulateurs. Ne jamais modifier une démo ou un jeu pour qu’il passe.
- Ne jamais publier ni versionner de ROM Atari, de ROM Roland ou de jeu commercial.
- Ne jamais monter un original de `disks/` ou `hd/` dans un essai : l’émulateur écrit dans l’image, monter une copie.
- Écrire le code commenté et la documentation en français, l’interface et les journaux en anglais.
