# Community 287

> 17 nodes

## Key Concepts

- **.read8()** (10 connections) — `src/core/DmaSound.hpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.resbReset()** (6 connections) — `src/core/DmaSound.hpp`
- **.applyLpfStf250()** (5 connections) — `src/core/YM2149.hpp`
- **.lmcYmFactor()** (4 connections) — `src/core/DmaSound.hpp`
- **.setStfLowPass()** (4 connections) — `src/core/YM2149.hpp`
- **.rdDmaSnd()** (3 connections) — `src/core/Bus.hpp`
- **.catchUpMicrowire()** (3 connections) — `src/core/DmaSound.hpp`
- **.liveCounter()** (3 connections) — `src/core/DmaSound.hpp`
- **2026-12-05 — DSP56001 : erreurs du SSI d'après le manuel, rustine d'Hatari retirée** (3 connections) — `CHANGELOG.md`
- **Écarts ouverts** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **.armFrameEnd()** (2 connections) — `src/core/DmaSound.hpp`
- **.mwMaskRead()** (2 connections) — `src/core/DmaSound.hpp`
- **.counter()** (2 connections) — `tests/selftest_logic.cpp`
- **P2 — Son DMA STE (`dmaSnd.c:737`)** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 13](Community_13.md) (7 shared connections)
- [Community 282](Community_282.md) (4 shared connections)
- [Community 20](Community_20.md) (4 shared connections)
- [Community 28](Community_28.md) (3 shared connections)
- [Community 364](Community_364.md) (2 shared connections)
- [Community 733](Community_733.md) (1 shared connections)
- [Community 14](Community_14.md) (1 shared connections)
- [Community 120](Community_120.md) (1 shared connections)
- [Community 117](Community_117.md) (1 shared connections)
- [Community 319](Community_319.md) (1 shared connections)
- [Community 118](Community_118.md) (1 shared connections)
- [Community 625](Community_625.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.hpp`
- `src/core/YM2149.hpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 21 (42%)
- INFERRED: 29 (58%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*