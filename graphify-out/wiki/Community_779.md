# Community 779

> 40 nodes

## Key Concepts

- **.read8()** (16 connections) — `src/core/Shifter.hpp`
- **Vidéo (Shifter)** (16 connections) — `docs/IMPLEMENTED.md`
- **.runFrame()** (12 connections) — `src/core/Machine.hpp`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.videoCounter()** (9 connections) — `src/core/Shifter.hpp`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **.activeHeight()** (8 connections) — `src/core/Shifter.hpp`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **kHblOff()** (7 connections) — `src/core/Machine.cpp`
- **envFlag()** (7 connections) — `src/core/ShifterInternal.hpp`
- **A32 — le Shifter perd 1 586 lignes, le GLUE vidéo retrouve son nom (2026-08-28)** (7 connections) — `CHANGELOG.md`
- **Bug hunt multi-agents (2026-07-29)** (7 connections) — `CHANGELOG.md`
- **Docs à corriger** (7 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.onHbl()** (6 connections) — `src/core/Machine.hpp`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **Prochains travaux de précision** (6 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Shifter::lineLenEnv()** (4 connections) — `src/core/Shifter.cpp`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **Validé** (4 connections) — `docs/IMPLEMENTED.md`
- **.rdShifter()** (3 connections) — `src/core/Bus.hpp`
- **.lineStoppedOver()** (3 connections) — `src/core/Shifter.hpp`
- **A32 : l'état du compteur vidéo n'est plus écrit que par ses méthodes (2026-11-11)** (3 connections) — `CHANGELOG.md`
- **Les bandes de Super Hang-On : UNE trame de transitoire faisait sauter le cadre pendant 0,6 s (2026-09-02)** (3 connections) — `CHANGELOG.md`
- **Audit de cartographie Hatari ↔ NeoST — tables du 2026-07-08 (archive)** (3 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- *... and 15 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (11 shared connections)
- [Community 176](Community_176.md) (8 shared connections)
- [Community 49](Community_49.md) (7 shared connections)
- [Community 447](Community_447.md) (7 shared connections)
- [Community 6](Community_6.md) (6 shared connections)
- [Community 248](Community_248.md) (6 shared connections)
- [Community 130](Community_130.md) (6 shared connections)
- [Community 10](Community_10.md) (5 shared connections)
- [Community 27](Community_27.md) (5 shared connections)
- [Community 396](Community_396.md) (5 shared connections)
- [Community 197](Community_197.md) (3 shared connections)
- [Community 834](Community_834.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.cpp`
- `src/core/Shifter.hpp`
- `src/core/ShifterInternal.hpp`

## Audit Trail

- EXTRACTED: 55 (36%)
- INFERRED: 96 (64%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*