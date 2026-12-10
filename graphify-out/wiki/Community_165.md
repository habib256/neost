# Community 165

> 23 nodes

## Key Concepts

- **.write8()** (25 connections) — `src/core/DmaSound.hpp`
- **SndRig** (11 connections) — `tests/selftest_logic.cpp`
- **.read8()** (10 connections) — `src/core/DmaSound.hpp`
- **6. Son DMA STE / Microwire / LMC1992 (dmaSnd.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **.rdDmaSnd()** (3 connections) — `src/core/Bus.hpp`
- **.wrDmaSnd()** (3 connections) — `src/core/Bus.hpp`
- **.catchUpMicrowire()** (3 connections) — `src/core/DmaSound.hpp`
- **.decodeMicrowire()** (3 connections) — `src/core/DmaSound.hpp`
- **.liveCounter()** (3 connections) — `src/core/DmaSound.hpp`
- **.startNewFrame()** (3 connections) — `src/core/DmaSound.hpp`
- **.fifoSetStereo()** (2 connections) — `src/core/DmaSound.hpp`
- **.mwMaskRead()** (2 connections) — `src/core/DmaSound.hpp`
- **.onHbl()** (2 connections) — `src/core/DmaSound.hpp`
- **.SndRig()** (2 connections) — `tests/selftest_logic.cpp`
- **.setStart()** (2 connections) — `tests/selftest_logic.cpp`
- **.setEnd()** (2 connections) — `tests/selftest_logic.cpp`
- **.counter()** (2 connections) — `tests/selftest_logic.cpp`
- **Systematic Error : le masque Microwire écrit en plein décalage (2026-11-11)** (2 connections) — `docs/CASE_STUDIES.md`
- **P2 — Son DMA STE (`dmaSnd.c:737`)** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **DmaSound** (1 connections)
- **bus** (1 connections) — `tests/selftest_logic.cpp`
- **sched** (1 connections) — `tests/selftest_logic.cpp`
- **snd** (1 connections) — `tests/selftest_logic.cpp`

## Relationships

- [Community 13](Community_13.md) (9 shared connections)
- [Community 71](Community_71.md) (6 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 10](Community_10.md) (3 shared connections)
- [Community 653](Community_653.md) (3 shared connections)
- [Community 290](Community_290.md) (3 shared connections)
- [Community 225](Community_225.md) (2 shared connections)
- [Community 91](Community_91.md) (2 shared connections)
- [Community 303](Community_303.md) (2 shared connections)
- [Community 451](Community_451.md) (2 shared connections)
- [Community 158](Community_158.md) (2 shared connections)
- [Community 18](Community_18.md) (1 shared connections)

## Source Files

- `docs/CASE_STUDIES.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_MAPPING.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.hpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 30 (44%)
- INFERRED: 38 (56%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*