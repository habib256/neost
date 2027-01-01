# Community 71

> 76 nodes

## Key Concepts

- **machineIsSte()** (41 connections) — `src/core/MachineType.hpp`
- **.geometry()** (29 connections) — `src/core/Shifter.hpp`
- **Shifter::endVideoLine()** (20 connections) — `src/core/VideoCounter.cpp`
- **.write8Impl()** (18 connections) — `src/core/Shifter.hpp`
- **Ce qui est implémenté — par sous-système** (18 connections) — `docs/IMPLEMENTED.md`
- **.read8()** (16 connections) — `src/core/Shifter.hpp`
- **lineLenAttrEnv()** (15 connections) — `src/core/ShifterInternal.hpp`
- **Vidéo (Shifter)** (15 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **liveFrameClock_** (11 connections) — `src/core/Shifter.hpp`
- **.recordColorWrite()** (9 connections) — `src/core/Shifter.hpp`
- **.videoCounter()** (9 connections) — `src/core/Shifter.hpp`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **Shifter::recordSyncWrite()** (7 connections) — `src/core/VideoGlue.cpp`
- **envFlag()** (7 connections) — `src/core/ShifterInternal.hpp`
- **A32 — le Shifter perd 1 586 lignes, le GLUE vidéo retrouve son nom (2026-08-28)** (7 connections) — `CHANGELOG.md`
- **Bug hunt multi-agents (2026-07-29)** (7 connections) — `CHANGELOG.md`
- **Écarts ouverts** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.rollFrameInInstruction_()** (6 connections) — `src/core/Machine.hpp`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **Shifter::fetchWindowFrom()** (6 connections) — `src/core/VideoGlue.cpp`
- **Shifter::noteRamWrite()** (6 connections) — `src/core/VideoCounter.cpp`
- **Shifter::timerBFrameCycleForLine()** (6 connections) — `src/core/VideoGlue.cpp`
- *... and 51 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (64 shared connections)
- [Community 757](Community_757.md) (26 shared connections)
- [Community 95](Community_95.md) (12 shared connections)
- [Community 396](Community_396.md) (12 shared connections)
- [Community 587](Community_587.md) (9 shared connections)
- [Community 906](Community_906.md) (9 shared connections)
- [Community 10](Community_10.md) (9 shared connections)
- [Community 27](Community_27.md) (9 shared connections)
- [Community 242](Community_242.md) (7 shared connections)
- [Community 128](Community_128.md) (7 shared connections)
- [Community 13](Community_13.md) (7 shared connections)
- [Community 6](Community_6.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/CPU_SWAP_GATE.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/core/Shifter.cpp`
- `src/core/Shifter.hpp`
- `src/core/ShifterInternal.hpp`
- `src/core/ShifterMixed.cpp`
- `src/core/VideoCounter.cpp`
- `src/core/VideoGlue.cpp`
- `src/core/VideoGlue.hpp`

## Audit Trail

- EXTRACTED: 164 (46%)
- INFERRED: 191 (54%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*