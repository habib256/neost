# Community 114

> 41 nodes

## Key Concepts

- **.write8()** (25 connections) — `src/core/DmaSound.hpp`
- **SndRig** (11 connections) — `tests/selftest_logic.cpp`
- **.read8()** (10 connections) — `src/core/DmaSound.hpp`
- **.setScheduler()** (8 connections) — `src/core/DmaSound.hpp`
- **played()** (8 connections) — `tests/tt_dmasound_clock_logic.cpp`
- **.Rig()** (7 connections) — `tests/dmasound_mono_logic.cpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateDac()** (6 connections) — `src/core/DmaSound.hpp`
- **DmaSound::resbReset()** (6 connections) — `src/core/DmaSound.cpp`
- **.armFrameEnd()** (5 connections) — `src/core/DmaSound.hpp`
- **.fifoRefill()** (5 connections) — `src/core/DmaSound.hpp`
- **.recordEvent()** (5 connections) — `src/core/DmaSound.hpp`
- **DmaSound::liveCounter()** (5 connections) — `src/core/DmaSound.cpp`
- **DmaSound::onHbl()** (5 connections) — `src/core/DmaSound.cpp`
- **.reset()** (4 connections) — `src/io/Mfp.hpp`
- **testTtDmaSoundClock()** (4 connections) — `tests/tt_dmasound_clock_logic.cpp`
- **.rdDmaSnd()** (3 connections) — `src/core/Bus.hpp`
- **.wrDmaSnd()** (3 connections) — `src/core/Bus.hpp`
- **.catchUpMicrowire()** (3 connections) — `src/core/DmaSound.hpp`
- **.liveCounter()** (3 connections) — `src/core/DmaSound.hpp`
- **.lmcYmFactor()** (3 connections) — `src/core/DmaSound.hpp`
- **.resbReset()** (3 connections) — `src/core/DmaSound.hpp`
- **.startNewFrame()** (3 connections) — `src/core/DmaSound.hpp`
- **DmaSound::fifoPull()** (3 connections) — `src/core/DmaSound.cpp`
- *... and 16 more nodes in this community*

## Relationships

- [Community 13](Community_13.md) (22 shared connections)
- [Community 6](Community_6.md) (10 shared connections)
- [Community 128](Community_128.md) (8 shared connections)
- [Community 225](Community_225.md) (6 shared connections)
- [Community 41](Community_41.md) (5 shared connections)
- [Community 721](Community_721.md) (5 shared connections)
- [Community 467](Community_467.md) (5 shared connections)
- [Community 14](Community_14.md) (3 shared connections)
- [Community 245](Community_245.md) (3 shared connections)
- [Community 102](Community_102.md) (2 shared connections)
- [Community 24](Community_24.md) (1 shared connections)
- [Community 71](Community_71.md) (1 shared connections)

## Source Files

- `docs/CASE_STUDIES.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/io/Mfp.hpp`
- `tests/dmasound_mono_logic.cpp`
- `tests/selftest_logic.cpp`
- `tests/tt_dmasound_clock_logic.cpp`

## Audit Trail

- EXTRACTED: 71 (55%)
- INFERRED: 58 (45%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*