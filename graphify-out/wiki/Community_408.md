# Community 408

> 21 nodes

## Key Concepts

- **Audio** (17 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (15 connections) — `docs/HATARI_DIVERGENCES.md`
- **Audit Hatari, 7ᵉ à 9ᵉ passes : chasses après le gain de performance (2026-08-06)** (12 connections) — `CHANGELOG.md`
- **.reset()** (9 connections) — `src/core/DmaSound.hpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.resbReset()** (6 connections) — `src/core/DmaSound.hpp`
- **.fifoRefill()** (5 connections) — `src/core/DmaSound.hpp`
- **.liveCounter()** (5 connections) — `src/core/DmaSound.hpp`
- **.lmcYmFactor()** (4 connections) — `src/core/DmaSound.hpp`
- **.onHbl()** (4 connections) — `src/core/DmaSound.hpp`
- **.startNewFrame()** (4 connections) — `src/core/DmaSound.hpp`
- **.setStfLowPass()** (4 connections) — `src/core/YM2149.hpp`
- **.setOutputScale()** (3 connections) — `src/core/YM2149.hpp`
- **2026-12-05 — DSP56001 : erreurs du SSI d'après le manuel, rustine d'Hatari retirée** (3 connections) — `CHANGELOG.md`
- **Le fetch du son DMA se mesure enfin — et c'est l'oracle qui ne se reproduit pas (2026-09-02)** (3 connections) — `CHANGELOG.md`
- **Écarts ouverts** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **.armFrameEnd()** (2 connections) — `src/core/DmaSound.hpp`
- **.fifoSetStereo()** (2 connections) — `src/core/DmaSound.hpp`
- **.updateDac()** (2 connections) — `src/core/DmaSound.hpp`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 13](Community_13.md) (10 shared connections)
- [Community 28](Community_28.md) (6 shared connections)
- [Community 677](Community_677.md) (5 shared connections)
- [Community 282](Community_282.md) (5 shared connections)
- [Community 509](Community_509.md) (3 shared connections)
- [Community 130](Community_130.md) (3 shared connections)
- [Community 353](Community_353.md) (2 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 94](Community_94.md) (2 shared connections)
- [Community 7](Community_7.md) (2 shared connections)
- [Community 214](Community_214.md) (2 shared connections)
- [Community 252](Community_252.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/core/DmaSound.hpp`
- `src/core/YM2149.hpp`

## Audit Trail

- EXTRACTED: 22 (24%)
- INFERRED: 68 (76%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*