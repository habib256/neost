# Community 247

> 22 nodes

## Key Concepts

- **Audio** (17 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (15 connections) — `docs/HATARI_DIVERGENCES.md`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.onHbl()** (6 connections) — `src/core/Machine.hpp`
- **6. Son DMA STE / Microwire / LMC1992 (dmaSnd.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **.applyLpfStf250()** (5 connections) — `src/core/YM2149.hpp`
- **.lmcYmFactor()** (4 connections) — `src/core/DmaSound.hpp`
- **.resbReset()** (4 connections) — `src/core/DmaSound.hpp`
- **.reset()** (4 connections) — `src/io/Mfp.hpp`
- **.setStfLowPass()** (4 connections) — `src/core/YM2149.hpp`
- **.fifoRefill()** (3 connections) — `src/core/DmaSound.hpp`
- **.liveCounter()** (3 connections) — `src/core/DmaSound.hpp`
- **.onHbl()** (3 connections) — `src/core/DmaSound.hpp`
- **.startNewFrame()** (3 connections) — `src/core/DmaSound.hpp`
- **.setOutputScale()** (3 connections) — `src/core/YM2149.hpp`
- **Écarts ouverts** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **.armFrameEnd()** (2 connections) — `src/core/DmaSound.hpp`
- **.fifoSetStereo()** (2 connections) — `src/core/DmaSound.hpp`
- **.onHbl()** (2 connections) — `src/core/DmaSound.hpp`
- **.updateDac()** (2 connections) — `src/core/DmaSound.hpp`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 13](Community_13.md) (10 shared connections)
- [Community 28](Community_28.md) (6 shared connections)
- [Community 699](Community_699.md) (4 shared connections)
- [Community 118](Community_118.md) (4 shared connections)
- [Community 102](Community_102.md) (3 shared connections)
- [Community 447](Community_447.md) (2 shared connections)
- [Community 10](Community_10.md) (2 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 707](Community_707.md) (2 shared connections)
- [Community 49](Community_49.md) (2 shared connections)
- [Community 131](Community_131.md) (2 shared connections)
- [Community 303](Community_303.md) (1 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `src/core/DmaSound.hpp`
- `src/core/Machine.hpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 24 (30%)
- INFERRED: 55 (70%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*