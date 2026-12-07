# Community 161

> 38 nodes

## Key Concepts

- **.write8()** (19 connections) — `src/core/Shifter.hpp`
- **.read8()** (16 connections) — `src/core/Shifter.hpp`
- **Vidéo (Shifter)** (16 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.videoCounter()** (10 connections) — `src/core/Shifter.hpp`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **Shifter::writeVideoCounterByte()** (7 connections) — `src/core/VideoCounter.cpp`
- **envFlag()** (7 connections) — `src/core/ShifterInternal.hpp`
- **A32 — le Shifter perd 1 586 lignes, le GLUE vidéo retrouve son nom (2026-08-28)** (7 connections) — `CHANGELOG.md`
- **Bug hunt multi-agents (2026-07-29)** (7 connections) — `CHANGELOG.md`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **.renderTtLine()** (6 connections) — `src/core/Shifter.hpp`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.beamPos()** (4 connections) — `src/core/Shifter.hpp`
- **.commitScanline()** (4 connections) — `src/core/Shifter.hpp`
- **.renderGlueFrame()** (4 connections) — `src/core/Shifter.hpp`
- **.syncCpuBus()** (4 connections) — `src/core/Shifter.hpp`
- **Shifter::beforeTtPaletteChange()** (4 connections) — `src/core/Shifter.cpp`
- **Shifter::lineLenEnv()** (4 connections) — `src/core/Shifter.cpp`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **Validé** (4 connections) — `docs/IMPLEMENTED.md`
- **.rdShifter()** (3 connections) — `src/core/Bus.hpp`
- **.beamLineActive()** (3 connections) — `src/core/Shifter.hpp`
- *... and 13 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (22 shared connections)
- [Community 138](Community_138.md) (15 shared connections)
- [Community 18](Community_18.md) (9 shared connections)
- [Community 293](Community_293.md) (7 shared connections)
- [Community 396](Community_396.md) (7 shared connections)
- [Community 127](Community_127.md) (4 shared connections)
- [Community 130](Community_130.md) (4 shared connections)
- [Community 13](Community_13.md) (4 shared connections)
- [Community 27](Community_27.md) (3 shared connections)
- [Community 6](Community_6.md) (3 shared connections)
- [Community 369](Community_369.md) (3 shared connections)
- [Community 98](Community_98.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/Shifter.cpp`
- `src/core/Shifter.hpp`
- `src/core/ShifterInternal.hpp`
- `src/core/VideoCounter.cpp`

## Audit Trail

- EXTRACTED: 58 (37%)
- INFERRED: 98 (63%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*