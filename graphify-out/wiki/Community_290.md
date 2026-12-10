# Community 290

> 20 nodes

## Key Concepts

- **Audio** (18 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (15 connections) — `docs/HATARI_DIVERGENCES.md`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.liveCounter()** (6 connections) — `src/core/DmaSound.hpp`
- **.resbReset()** (6 connections) — `src/core/DmaSound.hpp`
- **.fifoRefill()** (5 connections) — `src/core/DmaSound.hpp`
- **.applyLpfStf250()** (5 connections) — `src/core/YM2149.hpp`
- **.lmcYmFactor()** (4 connections) — `src/core/DmaSound.hpp`
- **.onHbl()** (4 connections) — `src/core/DmaSound.hpp`
- **.startNewFrame()** (4 connections) — `src/core/DmaSound.hpp`
- **.reset()** (4 connections) — `src/io/Mfp.hpp`
- **.armFrameEnd()** (3 connections) — `src/core/DmaSound.hpp`
- **2026-12-05 — DSP56001 : erreurs du SSI d'après le manuel, rustine d'Hatari retirée** (3 connections) — `CHANGELOG.md`
- **Le fetch du son DMA se mesure enfin — et c'est l'oracle qui ne se reproduit pas (2026-09-02)** (3 connections) — `CHANGELOG.md`
- **Écarts ouverts** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **Le compteur du son DMA** (3 connections) — `docs/STCPU_BENCH.md`
- **.fifoSetStereo()** (2 connections) — `src/core/DmaSound.hpp`
- **.updateDac()** (2 connections) — `src/core/DmaSound.hpp`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 13](Community_13.md) (9 shared connections)
- [Community 653](Community_653.md) (4 shared connections)
- [Community 28](Community_28.md) (4 shared connections)
- [Community 428](Community_428.md) (3 shared connections)
- [Community 6](Community_6.md) (3 shared connections)
- [Community 558](Community_558.md) (3 shared connections)
- [Community 10](Community_10.md) (3 shared connections)
- [Community 165](Community_165.md) (3 shared connections)
- [Community 12](Community_12.md) (2 shared connections)
- [Community 130](Community_130.md) (2 shared connections)
- [Community 158](Community_158.md) (2 shared connections)
- [Community 405](Community_405.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `docs/STCPU_BENCH.md`
- `src/core/DmaSound.hpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 21 (27%)
- INFERRED: 57 (73%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*