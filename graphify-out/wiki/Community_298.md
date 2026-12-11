# Community 298

> 37 nodes

## Key Concepts

- **.write8()** (23 connections) — `src/core/DmaSound.hpp`
- **Audio** (18 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (15 connections) — `docs/HATARI_DIVERGENCES.md`
- **.read8()** (9 connections) — `src/core/DmaSound.hpp`
- **played()** (8 connections) — `tests/tt_dmasound_clock_logic.cpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.onHbl()** (6 connections) — `src/core/Machine.hpp`
- **6. Son DMA STE / Microwire / LMC1992 (dmaSnd.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **.applyLpfStf250()** (5 connections) — `src/core/YM2149.hpp`
- **.reset()** (4 connections) — `src/io/Mfp.hpp`
- **.setStfLowPass()** (4 connections) — `src/core/YM2149.hpp`
- **testTtDmaSoundClock()** (4 connections) — `tests/tt_dmasound_clock_logic.cpp`
- **.rdDmaSnd()** (3 connections) — `src/core/Bus.hpp`
- **.wrDmaSnd()** (3 connections) — `src/core/Bus.hpp`
- **.catchUpMicrowire()** (3 connections) — `src/core/DmaSound.hpp`
- **.decodeMicrowire()** (3 connections) — `src/core/DmaSound.hpp`
- **.fifoRefill()** (3 connections) — `src/core/DmaSound.hpp`
- **.liveCounter()** (3 connections) — `src/core/DmaSound.hpp`
- **.liveCounter()** (3 connections) — `src/core/DmaSound.hpp`
- **.lmcYmFactor()** (3 connections) — `src/core/DmaSound.hpp`
- **.onHbl()** (3 connections) — `src/core/DmaSound.hpp`
- **.resbReset()** (3 connections) — `src/core/DmaSound.hpp`
- **.startNewFrame()** (3 connections) — `src/core/DmaSound.hpp`
- **.startNewFrame()** (3 connections) — `src/core/DmaSound.hpp`
- *... and 12 more nodes in this community*

## Relationships

- [Community 13](Community_13.md) (27 shared connections)
- [Community 6](Community_6.md) (6 shared connections)
- [Community 28](Community_28.md) (6 shared connections)
- [Community 327](Community_327.md) (6 shared connections)
- [Community 467](Community_467.md) (3 shared connections)
- [Community 499](Community_499.md) (3 shared connections)
- [Community 10](Community_10.md) (3 shared connections)
- [Community 32](Community_32.md) (2 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 41](Community_41.md) (2 shared connections)
- [Community 325](Community_325.md) (2 shared connections)
- [Community 196](Community_196.md) (2 shared connections)

## Source Files

- `docs/CASE_STUDIES.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.hpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`
- `tests/tt_dmasound_clock_logic.cpp`

## Audit Trail

- EXTRACTED: 46 (35%)
- INFERRED: 85 (65%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*