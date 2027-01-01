# Divergences NeoST ↔ Hatari — où sont passées les sections d'avant le 2026-11-12 (archive)

- **Ce que couvre ce fichier** : la table de correspondance entre les anciennes sections de
  [HATARI_DIVERGENCES.md](../HATARI_DIVERGENCES.md), rangées par passe d'audit, et ses sections actuelles, rangées par sous-système.
- **D'où vient le texte** : annexe retirée de `docs/HATARI_DIVERGENCES.md` (l. 2868) lors du nettoyage du 2027-01-01.
- **Document vivant qui y renvoie** : [HATARI_DIVERGENCES.md](../HATARI_DIVERGENCES.md), lien « anciennes sections ».

## Table de correspondance des anciennes sections

Cette table sert à lire les renvois « Nᵉ passe » d'autres documents ([HATARI_MAPPING.md](../HATARI_MAPPING.md)) et des
messages de commit. Le document compte aujourd'hui 17 sections ; « §§ 1 à 13 » désigne celles qui existaient au moment du
rangement. Les numéros « § N » de la colonne de droite sont ceux de [HATARI_DIVERGENCES.md](../HATARI_DIVERGENCES.md).

Ce document était rangé par passe d'audit jusqu'au 2026-11-12. Les renvois d'autres documents
et des messages de commit vers ses anciennes sections se lisent ainsi :

| Ancienne section | Où lire désormais |
|---|---|
| Priorités — divergences HAUTE et MOYENNE (tableau `BL1`…`D4`) | entrée de même identifiant dans son sous-système |
| Détail par sous-système | §§ 1 à 13 |
| Cas où NeoST améliore Hatari | rubriques « Écarts voulus » de chaque sous-système |
| 2ᵉ passe (2026-06-15), dont *Nouveaux — BASSES* (Vidéo), BUS-LEAK, BL-GPIP3, M-MIDI | § 2 (V2, `$FF8261`), § 7, § 8, § 6 ; récit : `CHANGELOG_0.5_et_avant.md`, 2026-06-15 |
| 3ᵉ passe (RTC, ACSI, GEMDOS, FPU, SCU) | §§ 10, 4, 13, 11, 9 ; récit : `CHANGELOG_0.5_et_avant.md`, 2026-06-15 |
| 4ᵉ passe (CPU, E/S, Centronics) | §§ 12, 15, 9 ; récit : `CHANGELOG_0.5_et_avant.md`, 2026-06-15 |
| 5ᵉ passe (2026-07-07) et ses chantiers Super Hang-On et Rick Dangerous | sous-systèmes ; récit : `CHANGELOG_0.5_et_avant.md`, 2026-07-07 |
| État des mécanismes CPU « gated » | § 12, « Verrous du cœur » ; `tools/env_locks.json` |
| 6ᵉ passe (2026-07-12), restes `M3`, `B1`…`B15` | numéros suffixés « (6ᵉ p.) » ; récit : `CHANGELOG_0.5_et_avant.md`, 2026-07-12 |
| 7ᵉ, 8ᵉ, 9ᵉ passes (2026-08-06) | sous-systèmes ; défauts sans rapport avec Hatari : `CHANGELOG_0.5_et_avant.md`, 2026-08-06 |
| 10ᵉ passe (2026-08-06/07) | § 12 (IACK), § 5, § 2 ; banc et mesures : `CHANGELOG_0.5_et_avant.md`, 2026-08-06/07 |
| 11ᵉ passe (`trace_odd`, `overscan_top`) | § 2, « Lignes 60 Hz isolées (A40) » ; récit : `CHANGELOG_0.6.md`, 2026-08-29 |
| Extensions NeoST sans équivalent Hatari | § 16 |
| Falcon030 : socle, DSP56001, Crossbar | § 17 |
| Sections datées du 2026-11-03 au 2026-11-12 (MFP, SCC, ACIA, WD1772, STE/DHS, TOS) | sous-système de la puce |
| Documents internes périmés supprimés | en-tête |

Les récits datés de 2026-06 à 2026-08 cités ci-dessus sont dans les journaux archivés de ce dossier :
[CHANGELOG_0.5_et_avant.md](CHANGELOG_0.5_et_avant.md) jusqu'au 2026-08-23, [CHANGELOG_0.6.md](CHANGELOG_0.6.md) à partir
du 2026-08-25. Version courante et index : [CHANGELOG.md](../../CHANGELOG.md).
