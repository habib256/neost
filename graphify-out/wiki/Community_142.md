# Community 142

> 31 nodes

## Key Concepts

- **Audio** (18 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (15 connections) — `docs/HATARI_DIVERGENCES.md`
- **.read8()** (10 connections) — `src/core/DmaSound.hpp`
- **.armFrameEnd()** (7 connections) — `src/core/DmaSound.hpp`
- **.fifoRefill()** (7 connections) — `src/core/DmaSound.hpp`
- **.updateDac()** (7 connections) — `src/core/DmaSound.hpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.liveCounter()** (6 connections) — `src/core/DmaSound.hpp`
- **.lmcYmFactor()** (6 connections) — `src/core/DmaSound.hpp`
- **DmaSound::resbReset()** (6 connections) — `src/core/DmaSound.cpp`
- **6. Son DMA STE / Microwire / LMC1992 (dmaSnd.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **.recordEvent()** (5 connections) — `src/core/DmaSound.hpp`
- **.resbReset()** (5 connections) — `src/core/DmaSound.hpp`
- **.startNewFrame()** (5 connections) — `src/core/DmaSound.hpp`
- **.applyLpfStf250()** (5 connections) — `src/core/YM2149.hpp`
- **DmaSound::liveCounter()** (5 connections) — `src/core/DmaSound.cpp`
- **DmaSound::onHbl()** (5 connections) — `src/core/DmaSound.cpp`
- **.onHbl()** (4 connections) — `src/core/DmaSound.hpp`
- **.reset()** (4 connections) — `src/io/Mfp.hpp`
- **.rdDmaSnd()** (3 connections) — `src/core/Bus.hpp`
- **.catchUpMicrowire()** (3 connections) — `src/core/DmaSound.hpp`
- **.fifoSetStereo()** (3 connections) — `src/core/DmaSound.hpp`
- **DmaSound::fifoPull()** (3 connections) — `src/core/DmaSound.cpp`
- **Écarts ouverts** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 6 more nodes in this community*

## Relationships

- [Community 13](Community_13.md) (18 shared connections)
- [Community 71](Community_71.md) (11 shared connections)
- [Community 146](Community_146.md) (10 shared connections)
- [Community 6](Community_6.md) (9 shared connections)
- [Community 447](Community_447.md) (5 shared connections)
- [Community 174](Community_174.md) (4 shared connections)
- [Community 371](Community_371.md) (4 shared connections)
- [Community 12](Community_12.md) (2 shared connections)
- [Community 23](Community_23.md) (2 shared connections)
- [Community 28](Community_28.md) (2 shared connections)
- [Community 10](Community_10.md) (2 shared connections)
- [Community 460](Community_460.md) (1 shared connections)

## Source Files

- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/STCPU_BENCH.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 54 (44%)
- INFERRED: 70 (56%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*