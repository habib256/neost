# Community 803

> 62 nodes

## Key Concepts

- **.geometry()** (25 connections) — `src/core/Shifter.hpp`
- **.write8()** (20 connections) — `src/core/Shifter.hpp`
- **Shifter::endVideoLine()** (18 connections) — `src/core/VideoCounter.cpp`
- **.read8()** (16 connections) — `src/core/Shifter.hpp`
- **Vidéo (Shifter)** (16 connections) — `docs/IMPLEMENTED.md`
- **lineLenAttrEnv()** (14 connections) — `src/core/ShifterInternal.hpp`
- **Shifter::writeVideoCounterByte()** (12 connections) — `src/core/VideoCounter.cpp`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.recordColorWrite()** (9 connections) — `src/core/Shifter.hpp`
- **.videoCounter()** (9 connections) — `src/core/Shifter.hpp`
- **liveFrameClock_** (9 connections) — `src/core/Shifter.hpp`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **Shifter::videoCounter()** (8 connections) — `src/core/VideoCounter.cpp`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **envFlag()** (7 connections) — `src/core/ShifterInternal.hpp`
- **A32 — le Shifter perd 1 586 lignes, le GLUE vidéo retrouve son nom (2026-08-28)** (7 connections) — `CHANGELOG.md`
- **Bug hunt multi-agents (2026-07-29)** (7 connections) — `CHANGELOG.md`
- **.videoRead16At()** (6 connections) — `src/core/Bus.hpp`
- **.beamPos()** (6 connections) — `src/core/Shifter.hpp`
- **Shifter::fetchWindowFrom()** (6 connections) — `src/core/VideoGlue.cpp`
- **Shifter::recordSyncWrite()** (6 connections) — `src/core/VideoGlue.cpp`
- **Shifter::timerBFrameCycleForLine()** (6 connections) — `src/core/VideoGlue.cpp`
- **.realLinePos()** (5 connections) — `src/core/Shifter.hpp`
- **.renderGlueFrame()** (5 connections) — `src/core/Shifter.hpp`
- **.mmuFastLimitNow()** (5 connections) — `src/core/Bus.hpp`
- *... and 37 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (41 shared connections)
- [Community 405](Community_405.md) (24 shared connections)
- [Community 46](Community_46.md) (19 shared connections)
- [Community 248](Community_248.md) (10 shared connections)
- [Community 27](Community_27.md) (8 shared connections)
- [Community 303](Community_303.md) (7 shared connections)
- [Community 396](Community_396.md) (7 shared connections)
- [Community 474](Community_474.md) (6 shared connections)
- [Community 130](Community_130.md) (5 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 272](Community_272.md) (4 shared connections)
- [Community 562](Community_562.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/Shifter.cpp`
- `src/core/Shifter.hpp`
- `src/core/ShifterInternal.hpp`
- `src/core/ShifterMixed.cpp`
- `src/core/VideoCounter.cpp`
- `src/core/VideoGlue.cpp`

## Audit Trail

- EXTRACTED: 134 (49%)
- INFERRED: 141 (51%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*