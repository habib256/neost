# Community 275

> 24 nodes

## Key Concepts

- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **.finishFrame()** (6 connections) — `src/core/Shifter.hpp`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **.updateGlueState()** (6 connections) — `src/core/Shifter.hpp`
- **Prochains travaux de précision** (6 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Cycle 5 (2026-08-12) — LE FIX : datation par parité d'`into` ; la démo VIT** (5 connections) — `docs/CLOSURE_CHANTIER.md`
- **2. Vidéo / Shifter / Glue (video.c, spec512.c, conv_st.c)** (5 connections) — `docs/HATARI_MAPPING.md`
- **.renderGlueFrame()** (4 connections) — `src/core/Shifter.hpp`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.lineStoppedOver()** (3 connections) — `src/core/Shifter.hpp`
- **.writeVideoCounterByte()** (3 connections) — `src/core/Shifter.hpp`
- **Cycle 8 (2026-12-05) — STE, Mega STE et WS2 : la ligne stabilisée en haute résolution seule** (3 connections) — `docs/CLOSURE_CHANTIER.md`
- **.restartVideoCounter()** (2 connections) — `src/core/Shifter.hpp`
- **2026-11-18 — Haute résolution sur moniteur couleur : trame noire** (2 connections) — `CHANGELOG.md`
- **Faux positifs** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **✗ Candidats réfutés (mémo anti-faux-positifs)** (1 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Diags ajoutés au Cycle 5** (1 connections) — `docs/CLOSURE_CHANTIER.md`
- **Recettes oracle du Cycle 5** (1 connections) — `docs/CLOSURE_CHANTIER.md`
- **Reste ouvert : hachis du logo (effet 2) — dossier de mesures** (1 connections) — `docs/CLOSURE_CHANTIER.md`

## Relationships

- [Community 5](Community_5.md) (7 shared connections)
- [Community 99](Community_99.md) (7 shared connections)
- [Community 88](Community_88.md) (4 shared connections)
- [Community 291](Community_291.md) (4 shared connections)
- [Community 396](Community_396.md) (4 shared connections)
- [Community 13](Community_13.md) (3 shared connections)
- [Community 161](Community_161.md) (2 shared connections)
- [Community 397](Community_397.md) (2 shared connections)
- [Community 200](Community_200.md) (2 shared connections)
- [Community 175](Community_175.md) (1 shared connections)
- [Community 130](Community_130.md) (1 shared connections)
- [Community 7](Community_7.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Shifter.hpp`

## Audit Trail

- EXTRACTED: 31 (42%)
- INFERRED: 42 (58%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*