# Community 79

> 41 nodes

## Key Concepts

- **Modèle d'horloge (`Machine::runFrame`)** (18 connections) — `DEV.md`
- **Ce qui est implémenté — par sous-système** (18 connections) — `docs/IMPLEMENTED.md`
- **testPacing()** (16 connections) — `tests/selftest_logic.cpp`
- **AudioPacer** (14 connections) — `src/core/Pacing.hpp`
- **FramePacer** (10 connections) — `src/core/Pacing.hpp`
- **Chasse aux P3 ; format d'état v67 (2026-11-12)** (8 connections) — `CHANGELOG.md`
- **cpuHz()** (7 connections) — `src/core/Pacing.hpp`
- **.rollFrameInInstruction_()** (6 connections) — `src/core/Machine.hpp`
- **.resync()** (6 connections) — `src/core/Pacing.hpp`
- **.runDue()** (6 connections) — `src/core/Pacing.hpp`
- **frameMillis()** (6 connections) — `src/core/Pacing.hpp`
- **.firstEdgeSubAtOrAfter()** (5 connections) — `src/io/Mfp.hpp`
- **.timerBPos()** (5 connections) — `src/core/Machine.hpp`
- **.timerBLinePos()** (5 connections) — `src/core/Shifter.hpp`
- **.samplesForFrame()** (5 connections) — `src/core/Pacing.hpp`
- **.due()** (5 connections) — `src/core/Pacing.hpp`
- **cpuHzInt()** (4 connections) — `src/core/Pacing.hpp`
- **A28 — le servo audio et la cadence rentrent dans le cœur (2026-08-28)** (4 connections) — `CHANGELOG.md`
- **Blitter** (4 connections) — `docs/IMPLEMENTED.md`
- **.requestParkedAbort()** (3 connections) — `src/core/Machine.hpp`
- **.applyMasterVolume()** (3 connections) — `src/core/Pacing.hpp`
- **.fps()** (3 connections) — `src/core/Pacing.hpp`
- **.advance()** (3 connections) — `src/core/Pacing.hpp`
- **busHzExact()** (3 connections) — `src/core/Pacing.hpp`
- **frameNanos()** (3 connections) — `src/core/Pacing.hpp`
- *... and 16 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (8 shared connections)
- [Community 553](Community_553.md) (7 shared connections)
- [Community 10](Community_10.md) (4 shared connections)
- [Community 38](Community_38.md) (4 shared connections)
- [Community 653](Community_653.md) (4 shared connections)
- [Community 130](Community_130.md) (4 shared connections)
- [Community 226](Community_226.md) (3 shared connections)
- [Community 175](Community_175.md) (3 shared connections)
- [Community 100](Community_100.md) (3 shared connections)
- [Community 94](Community_94.md) (2 shared connections)
- [Community 59](Community_59.md) (2 shared connections)
- [Community 67](Community_67.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/IMPLEMENTED.md`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/core/Shifter.hpp`
- `src/io/Mfp.hpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 77 (56%)
- INFERRED: 60 (44%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*