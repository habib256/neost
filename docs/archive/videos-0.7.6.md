# Vidéos NeoST 0.7.6 — premier montage du 12 décembre 2026

> Archive (dossier clos). Texte d'origine de la section « Vidéos NeoST 0.7.6 » de [`docs/outreach.md`](../outreach.md),
> sortie de ce document lors du nettoyage du 2027-01-01 ; seule la cible du lien vers `tools/` est recalée.
> Ce qui reste à faire pour une deuxième série est suivi par l'item « Visibilité » du [`TODO.md`](../../TODO.md).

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
   et le pilotage de Chrome de [`tools/check_web_jspi.mjs`](../../tools/check_web_jspi.mjs).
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
