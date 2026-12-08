# Community 104

> 32 nodes

## Key Concepts

- **.write8()** (25 connections) — `src/core/DmaSound.hpp`
- **Audio** (18 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (15 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fifoRefill()** (9 connections) — `src/core/DmaSound.hpp`
- **.liveCounter()** (8 connections) — `src/core/DmaSound.hpp`
- **.applyHpfStereo()** (7 connections) — `src/core/DmaSound.hpp`
- **.armFrameEnd()** (7 connections) — `src/core/DmaSound.hpp`
- **.resbReset()** (7 connections) — `src/core/DmaSound.hpp`
- **.updateDac()** (7 connections) — `src/core/DmaSound.hpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.startNewFrame()** (6 connections) — `src/core/DmaSound.hpp`
- **DmaSound::resbReset()** (6 connections) — `src/core/DmaSound.cpp`
- **6. Son DMA STE / Microwire / LMC1992 (dmaSnd.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **.onHbl()** (5 connections) — `src/core/DmaSound.hpp`
- **.recordEvent()** (5 connections) — `src/core/DmaSound.hpp`
- **.applyLpfStf250()** (5 connections) — `src/core/YM2149.hpp`
- **DmaSound::liveCounter()** (5 connections) — `src/core/DmaSound.cpp`
- **DmaSound::onHbl()** (5 connections) — `src/core/DmaSound.cpp`
- **.setStfLowPass()** (4 connections) — `src/core/YM2149.hpp`
- **.wrDmaSnd()** (3 connections) — `src/core/Bus.hpp`
- **.decodeMicrowire()** (3 connections) — `src/core/DmaSound.hpp`
- **.fifoSetStereo()** (3 connections) — `src/core/DmaSound.hpp`
- **DmaSound::fifoPull()** (3 connections) — `src/core/DmaSound.cpp`
- **.setOutputScale()** (3 connections) — `src/core/YM2149.hpp`
- *... and 7 more nodes in this community*

## Relationships

- [Community 13](Community_13.md) (17 shared connections)
- [Community 6](Community_6.md) (12 shared connections)
- [Community 138](Community_138.md) (11 shared connections)
- [Community 28](Community_28.md) (6 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 364](Community_364.md) (5 shared connections)
- [Community 306](Community_306.md) (5 shared connections)
- [Community 153](Community_153.md) (4 shared connections)
- [Community 111](Community_111.md) (3 shared connections)
- [Community 5](Community_5.md) (3 shared connections)
- [Community 248](Community_248.md) (2 shared connections)
- [Community 650](Community_650.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/STCPU_BENCH.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/YM2149.hpp`

## Audit Trail

- EXTRACTED: 57 (39%)
- INFERRED: 90 (61%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*