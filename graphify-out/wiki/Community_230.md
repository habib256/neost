# Community 230

> 40 nodes

## Key Concepts

- **.write8()** (25 connections) — `src/core/DmaSound.hpp`
- **SndRig** (11 connections) — `tests/selftest_logic.cpp`
- **.read8()** (10 connections) — `src/core/DmaSound.hpp`
- **.setScheduler()** (8 connections) — `src/core/DmaSound.hpp`
- **played()** (8 connections) — `tests/tt_dmasound_clock_logic.cpp`
- **.Rig()** (7 connections) — `tests/dmasound_mono_logic.cpp`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.armFrameEnd()** (6 connections) — `src/core/DmaSound.hpp`
- **.updateDac()** (6 connections) — `src/core/DmaSound.hpp`
- **DmaSound::resbReset()** (6 connections) — `src/core/DmaSound.cpp`
- **6. Son DMA STE / Microwire / LMC1992 (dmaSnd.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **.fifoRefill()** (5 connections) — `src/core/DmaSound.hpp`
- **.recordEvent()** (5 connections) — `src/core/DmaSound.hpp`
- **DmaSound::liveCounter()** (5 connections) — `src/core/DmaSound.cpp`
- **DmaSound::onHbl()** (5 connections) — `src/core/DmaSound.cpp`
- **.liveCounter()** (4 connections) — `src/core/DmaSound.hpp`
- **testTtDmaSoundClock()** (4 connections) — `tests/tt_dmasound_clock_logic.cpp`
- **.rdDmaSnd()** (3 connections) — `src/core/Bus.hpp`
- **.wrDmaSnd()** (3 connections) — `src/core/Bus.hpp`
- **.catchUpMicrowire()** (3 connections) — `src/core/DmaSound.hpp`
- **.decodeMicrowire()** (3 connections) — `src/core/DmaSound.hpp`
- **.startNewFrame()** (3 connections) — `src/core/DmaSound.hpp`
- **DmaSound::fifoPull()** (3 connections) — `src/core/DmaSound.cpp`
- **Bus** (3 connections)
- **Le compteur du son DMA** (3 connections) — `docs/STCPU_BENCH.md`
- *... and 15 more nodes in this community*

## Relationships

- [Community 13](Community_13.md) (22 shared connections)
- [Community 6](Community_6.md) (11 shared connections)
- [Community 533](Community_533.md) (8 shared connections)
- [Community 593](Community_593.md) (8 shared connections)
- [Community 296](Community_296.md) (5 shared connections)
- [Community 197](Community_197.md) (3 shared connections)
- [Community 71](Community_71.md) (2 shared connections)
- [Community 85](Community_85.md) (2 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 20](Community_20.md) (2 shared connections)
- [Community 899](Community_899.md) (2 shared connections)
- [Community 552](Community_552.md) (1 shared connections)

## Source Files

- `docs/CASE_STUDIES.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/STCPU_BENCH.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `tests/dmasound_mono_logic.cpp`
- `tests/selftest_logic.cpp`
- `tests/tt_dmasound_clock_logic.cpp`

## Audit Trail

- EXTRACTED: 70 (55%)
- INFERRED: 58 (45%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*