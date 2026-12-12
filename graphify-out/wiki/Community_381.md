# Community 381

> 27 nodes

## Key Concepts

- **Audio** (17 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.read8()** (10 connections) — `src/core/DmaSound.hpp`
- **played()** (8 connections) — `tests/tt_dmasound_clock_logic.cpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.reset()** (4 connections) — `src/io/Mfp.hpp`
- **.setStfLowPass()** (4 connections) — `src/core/YM2149.hpp`
- **testTtDmaSoundClock()** (4 connections) — `tests/tt_dmasound_clock_logic.cpp`
- **.rdDmaSnd()** (3 connections) — `src/core/Bus.hpp`
- **.catchUpMicrowire()** (3 connections) — `src/core/DmaSound.hpp`
- **.fifoRefill()** (3 connections) — `src/core/DmaSound.hpp`
- **.liveCounter()** (3 connections) — `src/core/DmaSound.hpp`
- **.liveCounter()** (3 connections) — `src/core/DmaSound.hpp`
- **.lmcYmFactor()** (3 connections) — `src/core/DmaSound.hpp`
- **.onHbl()** (3 connections) — `src/core/DmaSound.hpp`
- **.resbReset()** (3 connections) — `src/core/DmaSound.hpp`
- **.startNewFrame()** (3 connections) — `src/core/DmaSound.hpp`
- **.setOutputScale()** (3 connections) — `src/core/YM2149.hpp`
- **Écarts ouverts** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **.armFrameEnd()** (2 connections) — `src/core/DmaSound.hpp`
- **.fifoSetStereo()** (2 connections) — `src/core/DmaSound.hpp`
- **.mwMaskRead()** (2 connections) — `src/core/DmaSound.hpp`
- **.updateDac()** (2 connections) — `src/core/DmaSound.hpp`
- **.counter()** (2 connections) — `tests/selftest_logic.cpp`
- *... and 2 more nodes in this community*

## Relationships

- [Community 13](Community_13.md) (14 shared connections)
- [Community 28](Community_28.md) (6 shared connections)
- [Community 594](Community_594.md) (5 shared connections)
- [Community 6](Community_6.md) (4 shared connections)
- [Community 389](Community_389.md) (3 shared connections)
- [Community 223](Community_223.md) (2 shared connections)
- [Community 475](Community_475.md) (2 shared connections)
- [Community 467](Community_467.md) (2 shared connections)
- [Community 127](Community_127.md) (1 shared connections)
- [Community 14](Community_14.md) (1 shared connections)
- [Community 155](Community_155.md) (1 shared connections)
- [Community 325](Community_325.md) (1 shared connections)

## Source Files

- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.hpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`
- `tests/selftest_logic.cpp`
- `tests/tt_dmasound_clock_logic.cpp`

## Audit Trail

- EXTRACTED: 31 (35%)
- INFERRED: 57 (65%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*