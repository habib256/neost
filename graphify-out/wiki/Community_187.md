# Community 187

> 28 nodes

## Key Concepts

- **.write8()** (25 connections) — `src/core/DmaSound.hpp`
- **SndRig** (11 connections) — `tests/selftest_logic.cpp`
- **.read8()** (10 connections) — `src/core/DmaSound.hpp`
- **.setScheduler()** (8 connections) — `src/core/DmaSound.hpp`
- **played()** (8 connections) — `tests/tt_dmasound_clock_logic.cpp`
- **.Rig()** (7 connections) — `tests/dmasound_mono_logic.cpp`
- **6. Son DMA STE / Microwire / LMC1992 (dmaSnd.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **.onHbl()** (4 connections) — `src/core/Machine.hpp`
- **testTtDmaSoundClock()** (4 connections) — `tests/tt_dmasound_clock_logic.cpp`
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
- *... and 3 more nodes in this community*

## Relationships

- [Community 13](Community_13.md) (12 shared connections)
- [Community 214](Community_214.md) (9 shared connections)
- [Community 14](Community_14.md) (7 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 248](Community_248.md) (4 shared connections)
- [Community 206](Community_206.md) (3 shared connections)
- [Community 625](Community_625.md) (3 shared connections)
- [Community 87](Community_87.md) (2 shared connections)
- [Community 635](Community_635.md) (2 shared connections)
- [Community 292](Community_292.md) (2 shared connections)
- [Community 475](Community_475.md) (2 shared connections)
- [Community 71](Community_71.md) (1 shared connections)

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

- EXTRACTED: 39 (43%)
- INFERRED: 52 (57%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*