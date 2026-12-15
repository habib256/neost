# Community 203

> 23 nodes

## Key Concepts

- **.read8()** (10 connections) — `src/core/DmaSound.hpp`
- **4. Ce qui RESTE — l'angle « précision cycle »** (8 connections) — `docs/CYCLE_ACCURACY.md`
- **.armFrameEnd()** (7 connections) — `src/core/DmaSound.hpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.liveCounter()** (5 connections) — `src/core/DmaSound.hpp`
- **.applyLpfStf250()** (5 connections) — `src/core/YM2149.hpp`
- **.setStfLowPass()** (5 connections) — `src/core/YM2149.hpp`
- **.lmcYmFactor()** (4 connections) — `src/core/DmaSound.hpp`
- **.rdDmaSnd()** (3 connections) — `src/core/Bus.hpp`
- **.catchUpMicrowire()** (3 connections) — `src/core/DmaSound.hpp`
- **.resbReset()** (3 connections) — `src/core/DmaSound.hpp`
- **.reset()** (3 connections) — `src/io/Mfp.hpp`
- **Écarts ouverts** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **Le compteur du son DMA** (3 connections) — `docs/STCPU_BENCH.md`
- **.mwMaskRead()** (2 connections) — `src/core/DmaSound.hpp`
- **.counter()** (2 connections) — `tests/selftest_logic.cpp`
- **P2 — Son DMA STE (`dmaSnd.c:737`)** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **P3 — Précision « démos extrêmes »** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **✅ Beam-sync : CLOS (2026-07-09, complété 2026-08-06) — ex-P1 de tête** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **P2 — Blitter non-hog (`blitter.c:251,395`)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **P3 — Horloges & divers** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 71](Community_71.md) (9 shared connections)
- [Community 13](Community_13.md) (7 shared connections)
- [Community 90](Community_90.md) (5 shared connections)
- [Community 28](Community_28.md) (3 shared connections)
- [Community 193](Community_193.md) (2 shared connections)
- [Community 405](Community_405.md) (1 shared connections)
- [Community 14](Community_14.md) (1 shared connections)
- [Community 7](Community_7.md) (1 shared connections)
- [Community 6](Community_6.md) (1 shared connections)
- [Community 319](Community_319.md) (1 shared connections)
- [Community 474](Community_474.md) (1 shared connections)
- [Community 574](Community_574.md) (1 shared connections)

## Source Files

- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/STCPU_BENCH.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.hpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 32 (50%)
- INFERRED: 32 (50%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*