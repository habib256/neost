# Community 39

> 87 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **.cancel()** (48 connections) — `src/core/Scheduler.hpp`
- **Machine::installSchedulerCallbacks()** (46 connections) — `src/core/Machine.cpp`
- **.retargetTimerB()** (18 connections) — `src/core/Machine.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (17 connections) — `DEV.md`
- **.scheduleFrameEvents()** (15 connections) — `src/core/Machine.hpp`
- **Machine::retimeVidelLine_()** (10 connections) — `src/core/Machine.cpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **.armTbiEdge()** (9 connections) — `src/core/Machine.hpp`
- **.onTbiPulseMode()** (9 connections) — `src/core/Machine.hpp`
- **Machine::onTbiEdge()** (9 connections) — `src/core/Machine.cpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **Machine::armDspSlice()** (8 connections) — `src/core/Machine.cpp`
- **.syncTo()** (8 connections) — `src/core/Scheduler.hpp`
- **kHblOff()** (8 connections) — `src/core/Machine.cpp`
- **.tbiLevelAt()** (7 connections) — `src/core/Machine.hpp`
- **.timerBEdgeCycle()** (7 connections) — `src/core/Machine.hpp`
- **.setXsintLine()** (7 connections) — `src/io/Mfp.hpp`
- **Docs à corriger** (7 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.armCrossbar()** (6 connections) — `src/core/Machine.hpp`
- **.addStolenCycles()** (6 connections) — `src/core/Scheduler.hpp`
- **P2 — Datation d'événements localisée** (6 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Prochains travaux de précision** (6 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Instruction garée (coroutine de `runFrame`)** (6 connections) — `docs/CPU_SWAP_GATE.md`
- **3. MFP 68901 (mfp.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- *... and 62 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (44 shared connections)
- [Community 10](Community_10.md) (31 shared connections)
- [Community 142](Community_142.md) (24 shared connections)
- [Community 7](Community_7.md) (19 shared connections)
- [Community 41](Community_41.md) (11 shared connections)
- [Community 62](Community_62.md) (9 shared connections)
- [Community 37](Community_37.md) (9 shared connections)
- [Community 116](Community_116.md) (8 shared connections)
- [Community 13](Community_13.md) (8 shared connections)
- [Community 5](Community_5.md) (6 shared connections)
- [Community 19](Community_19.md) (6 shared connections)
- [Community 27](Community_27.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/CPU_SWAP_GATE.md`
- `docs/HATARI_MAPPING.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`
- `src/core/VideoGlue.cpp`
- `src/io/FalconIde.cpp`
- `src/io/Fdc.hpp`
- `src/io/Ikbd.hpp`
- `src/io/Mfp.hpp`
- `src/io/Ncr5380.hpp`

## Audit Trail

- EXTRACTED: 173 (47%)
- INFERRED: 194 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*