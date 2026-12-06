# Community 91

> 25 nodes

## Key Concepts

- **Refermés** (15 connections) — `docs/HATARI_DIVERGENCES.md`
- **.read8()** (9 connections) — `src/core/DmaSound.hpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.applyLpfStf250()** (5 connections) — `src/core/YM2149.hpp`
- **.liveCounter()** (4 connections) — `src/core/DmaSound.hpp`
- **.setStfLowPass()** (4 connections) — `src/core/YM2149.hpp`
- **.rdDmaSnd()** (3 connections) — `src/core/Bus.hpp`
- **.catchUpMicrowire()** (3 connections) — `src/core/DmaSound.hpp`
- **.lmcYmFactor()** (3 connections) — `src/core/DmaSound.hpp`
- **.resbReset()** (3 connections) — `src/core/DmaSound.hpp`
- **.reset()** (3 connections) — `src/io/Mfp.hpp`
- **Écarts ouverts** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **Le compteur du son DMA** (3 connections) — `docs/STCPU_BENCH.md`
- **.armFrameEnd()** (2 connections) — `src/core/DmaSound.hpp`
- **.fifoRefill()** (2 connections) — `src/core/DmaSound.hpp`
- **.fifoSetStereo()** (2 connections) — `src/core/DmaSound.hpp`
- **.liveCounter()** (2 connections) — `src/core/DmaSound.hpp`
- **.mwMaskRead()** (2 connections) — `src/core/DmaSound.hpp`
- **.onHbl()** (2 connections) — `src/core/DmaSound.hpp`
- **.startNewFrame()** (2 connections) — `src/core/DmaSound.hpp`
- **.updateDac()** (2 connections) — `src/core/DmaSound.hpp`
- **.dacTable()** (2 connections) — `src/core/YM2149.hpp`
- **P2 — Son DMA STE (`dmaSnd.c:737`)** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 13](Community_13.md) (13 shared connections)
- [Community 142](Community_142.md) (3 shared connections)
- [Community 6](Community_6.md) (3 shared connections)
- [Community 28](Community_28.md) (3 shared connections)
- [Community 69](Community_69.md) (3 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 23](Community_23.md) (2 shared connections)
- [Community 54](Community_54.md) (2 shared connections)
- [Community 408](Community_408.md) (2 shared connections)
- [Community 423](Community_423.md) (1 shared connections)
- [Community 229](Community_229.md) (1 shared connections)
- [Community 352](Community_352.md) (1 shared connections)

## Source Files

- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/STCPU_BENCH.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.hpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 28 (42%)
- INFERRED: 39 (58%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*