# Community 282

> 27 nodes

## Key Concepts

- **.write8()** (25 connections) — `src/core/DmaSound.hpp`
- **SndRig** (11 connections) — `tests/selftest_logic.cpp`
- **.read8()** (10 connections) — `src/core/DmaSound.hpp`
- **.setScheduler()** (8 connections) — `src/core/DmaSound.hpp`
- **played()** (8 connections) — `tests/tt_dmasound_clock_logic.cpp`
- **.Rig()** (7 connections) — `tests/dmasound_mono_logic.cpp`
- **.onHbl()** (6 connections) — `src/core/Machine.hpp`
- **6. Son DMA STE / Microwire / LMC1992 (dmaSnd.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **testTtDmaSoundClock()** (4 connections) — `tests/tt_dmasound_clock_logic.cpp`
- **.rdDmaSnd()** (3 connections) — `src/core/Bus.hpp`
- **.wrDmaSnd()** (3 connections) — `src/core/Bus.hpp`
- **.catchUpMicrowire()** (3 connections) — `src/core/DmaSound.hpp`
- **.decodeMicrowire()** (3 connections) — `src/core/DmaSound.hpp`
- **.liveCounter()** (3 connections) — `src/core/DmaSound.hpp`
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
- *... and 2 more nodes in this community*

## Relationships

- [Community 13](Community_13.md) (11 shared connections)
- [Community 509](Community_509.md) (8 shared connections)
- [Community 14](Community_14.md) (6 shared connections)
- [Community 187](Community_187.md) (5 shared connections)
- [Community 408](Community_408.md) (5 shared connections)
- [Community 7](Community_7.md) (3 shared connections)
- [Community 214](Community_214.md) (3 shared connections)
- [Community 87](Community_87.md) (3 shared connections)
- [Community 127](Community_127.md) (3 shared connections)
- [Community 292](Community_292.md) (2 shared connections)
- [Community 71](Community_71.md) (1 shared connections)
- [Community 573](Community_573.md) (1 shared connections)

## Source Files

- `docs/CASE_STUDIES.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_MAPPING.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.hpp`
- `tests/dmasound_mono_logic.cpp`
- `tests/selftest_logic.cpp`
- `tests/tt_dmasound_clock_logic.cpp`

## Audit Trail

- EXTRACTED: 37 (41%)
- INFERRED: 54 (59%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*