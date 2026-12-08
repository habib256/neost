# Community 8

> 42 nodes

## Key Concepts

- **.write8()** (19 connections) — `src/core/Shifter.hpp`
- **.read8()** (16 connections) — `src/core/Shifter.hpp`
- **Vidéo (Shifter)** (16 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.videoCounter()** (10 connections) — `src/core/Shifter.hpp`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **4. Ce qui RESTE — l'angle « précision cycle »** (8 connections) — `docs/CYCLE_ACCURACY.md`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **Shifter::writeVideoCounterByte()** (7 connections) — `src/core/VideoCounter.cpp`
- **Bug hunt multi-agents (2026-07-29)** (7 connections) — `CHANGELOG.md`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **.renderTtLine()** (6 connections) — `src/core/Shifter.hpp`
- **.syncFrameEnd_()** (5 connections) — `src/core/Machine.hpp`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.beamPos()** (4 connections) — `src/core/Shifter.hpp`
- **.commitScanline()** (4 connections) — `src/core/Shifter.hpp`
- **.renderGlueFrame()** (4 connections) — `src/core/Shifter.hpp`
- **.syncCpuBus()** (4 connections) — `src/core/Shifter.hpp`
- **Shifter::beforeTtPaletteChange()** (4 connections) — `src/core/Shifter.cpp`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **Validé** (4 connections) — `docs/IMPLEMENTED.md`
- **.rdShifter()** (3 connections) — `src/core/Bus.hpp`
- **.beamLineActive()** (3 connections) — `src/core/Shifter.hpp`
- **.lineStoppedOver()** (3 connections) — `src/core/Shifter.hpp`
- *... and 17 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (18 shared connections)
- [Community 70](Community_70.md) (13 shared connections)
- [Community 138](Community_138.md) (8 shared connections)
- [Community 87](Community_87.md) (8 shared connections)
- [Community 396](Community_396.md) (7 shared connections)
- [Community 6](Community_6.md) (6 shared connections)
- [Community 542](Community_542.md) (5 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 13](Community_13.md) (4 shared connections)
- [Community 27](Community_27.md) (3 shared connections)
- [Community 154](Community_154.md) (3 shared connections)
- [Community 39](Community_39.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.cpp`
- `src/core/Shifter.hpp`
- `src/core/VideoCounter.cpp`

## Audit Trail

- EXTRACTED: 60 (39%)
- INFERRED: 95 (61%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*