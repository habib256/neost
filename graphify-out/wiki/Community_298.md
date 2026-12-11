# Community 298

> 25 nodes

## Key Concepts

- **Audio** (18 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (15 connections) — `docs/HATARI_DIVERGENCES.md`
- **.read8()** (10 connections) — `src/core/DmaSound.hpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.reset()** (4 connections) — `src/io/Mfp.hpp`
- **.setStfLowPass()** (4 connections) — `src/core/YM2149.hpp`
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
- **P2 — Son DMA STE (`dmaSnd.c:737`)** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 13](Community_13.md) (13 shared connections)
- [Community 28](Community_28.md) (6 shared connections)
- [Community 10](Community_10.md) (5 shared connections)
- [Community 6](Community_6.md) (4 shared connections)
- [Community 164](Community_164.md) (3 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 189](Community_189.md) (2 shared connections)
- [Community 102](Community_102.md) (2 shared connections)
- [Community 640](Community_640.md) (2 shared connections)
- [Community 553](Community_553.md) (1 shared connections)
- [Community 196](Community_196.md) (1 shared connections)
- [Community 88](Community_88.md) (1 shared connections)

## Source Files

- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.hpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 27 (33%)
- INFERRED: 54 (67%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*