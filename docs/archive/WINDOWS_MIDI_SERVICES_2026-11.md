# Port virtuel sous Windows : évaluation de Windows MIDI Services, 2026-11 (archive)

- **Ce que couvre ce fichier** : l'évaluation du 2026-11-12 de Windows MIDI Services comme moyen d'héberger un port MIDI
  virtuel depuis NeoST sous Windows, la recommandation de ne pas l'implémenter et les conditions de réouverture.
- **D'où vient le texte** : dossier retiré de `docs/EXTENSIONS.md` (l. 662) lors du nettoyage du 2027-01-01.
- **Document vivant qui y renvoie** : [EXTENSIONS.md](../EXTENSIONS.md#port-virtuel-sous-windows--windows-midi-services),
  § « Port virtuel sous Windows : Windows MIDI Services ».

## Port virtuel sous Windows : évaluation de Windows MIDI Services (2026-11-12)

Dossier de décision clos : NeoST n'héberge pas de port MIDI virtuel sous Windows. Le résumé et les
conditions de réouverture sont dans
[EXTENSIONS.md](../EXTENSIONS.md#port-virtuel-sous-windows--windows-midi-services) ; l'item du TODO
est « Port virtuel sous Windows ».

La pile MIDI de Windows 11 (**Windows MIDI Services**, déployée progressivement en
2025-2026) sait créer des ports que les autres applications voient, ce que ni winmm ni
WinRT MIDI 1.0 ne savaient faire. Évaluation du 2026-11-12, sur la documentation
Microsoft (microsoft.github.io/MIDI) :

- **Héberger un port depuis NeoST** passe par le *Windows MIDI Services App SDK* :
  classes `MidiVirtualDeviceManager` (appareil virtuel, **UMP / MIDI 2.0** — « only apps
  using the new SDK, and which are MIDI 2.0-aware, can define and host Virtual Devices »)
  ou `MidiLoopbackEndpointManager` (paires de bouclage transitoires). Projection
  **C++/WinRT** générée depuis des métadonnées NuGet, et un **runtime du SDK installé à
  part** que l'application doit amorcer (`MidiDesktopAppSdkInitializer`) et, s'il manque,
  faire installer. C++/WinRT n'est pas pris en charge officiellement par MinGW-w64 GCC
  (projet communautaire `mingw-w64-cppwinrt`, coroutines expérimentales). Et la visibilité
  d'un port créé à l'exécution par les applications **winmm** reste documentée comme
  délicate (« challenges around port numbers with dynamically-created endpoints »).
- **Sans une ligne de code**, la même pile offre des **paires de bouclage** créées dans
  l'application *MIDI Settings*, persistantes, que les applications winmm voient comme
  des ports ordinaires — NeoST les liste alors en destination **et** en source, comme un
  port loopMIDI. La même pile rend aussi les ports winmm **multi-clients**, ce qui lève
  l'exclusivité décrite dans
  [EXTENSIONS.md § « Backends CoreMIDI, ALSA, winmm et identifiants »](../EXTENSIONS.md#backends-coremidi-alsa-winmm-et-identifiants)
  (« Un port MIDI est exclusif ») là où elle est installée.

### Recommandation et conditions de réouverture

**Recommandation : ne pas l'implémenter.** Le coût (chaîne C++/WinRT hors de MinGW,
runtime à faire installer, appareil MIDI 2.0 pour un flux MIDI 1.0) est sans rapport avec
le gain, puisque les paires de bouclage de *MIDI Settings* — ou loopMIDI avant Windows
MIDI Services — donnent déjà le câblage sans code. À rouvrir seulement si Microsoft
expose la création de port dans le SDK Windows standard (sans runtime séparé) avec une
interface C, ou si la chaîne Windows de NeoST passe à MSVC ou clang. ⚠ Rien de cela
n'est vérifié sur un Windows réel : à confirmer à la prochaine session Windows (paire
créée dans *MIDI Settings*, vue par `neost-headless --midi-list`).
