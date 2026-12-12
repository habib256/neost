# Community 230

> 26 nodes

## Key Concepts

- **Audio** (18 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (15 connections) — `docs/HATARI_DIVERGENCES.md`
- **.read8()** (10 connections) — `src/core/DmaSound.hpp`
- **played()** (8 connections) — `tests/tt_dmasound_clock_logic.cpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.applyLpfStf250()** (5 connections) — `src/core/YM2149.hpp`
- **.reset()** (4 connections) — `src/io/Mfp.hpp`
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
- **Écarts ouverts** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **.armFrameEnd()** (2 connections) — `src/core/DmaSound.hpp`
- **.fifoSetStereo()** (2 connections) — `src/core/DmaSound.hpp`
- **.mwMaskRead()** (2 connections) — `src/core/DmaSound.hpp`
- **.updateDac()** (2 connections) — `src/core/DmaSound.hpp`
- **.counter()** (2 connections) — `tests/selftest_logic.cpp`
- **P2 — Son DMA STE (`dmaSnd.c:737`)** (2 connections) — `docs/CYCLE_ACCURACY.md`
- *... and 1 more nodes in this community*

## Relationships

- [Community 13](Community_13.md) (14 shared connections)
- [Community 28](Community_28.md) (5 shared connections)
- [Community 327](Community_327.md) (4 shared connections)
- [Community 6](Community_6.md) (4 shared connections)
- [Community 594](Community_594.md) (4 shared connections)
- [Community 193](Community_193.md) (2 shared connections)
- [Community 475](Community_475.md) (2 shared connections)
- [Community 467](Community_467.md) (2 shared connections)
- [Community 20](Community_20.md) (2 shared connections)
- [Community 353](Community_353.md) (2 shared connections)
- [Community 162](Community_162.md) (2 shared connections)
- [Community 214](Community_214.md) (1 shared connections)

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