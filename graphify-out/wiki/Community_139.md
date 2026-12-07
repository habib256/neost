# Community 139

> 31 nodes

## Key Concepts

- **Audio** (18 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (15 connections) — `docs/HATARI_DIVERGENCES.md`
- **Audit Hatari, 7ᵉ à 9ᵉ passes : chasses après le gain de performance (2026-08-06)** (12 connections) — `CHANGELOG.md`
- **.read8()** (9 connections) — `src/core/DmaSound.hpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.resbReset()** (6 connections) — `src/core/DmaSound.hpp`
- **.fifoRefill()** (5 connections) — `src/core/DmaSound.hpp`
- **.liveCounter()** (5 connections) — `src/core/DmaSound.hpp`
- **.applyLpfStf250()** (5 connections) — `src/core/YM2149.hpp`
- **.liveCounter()** (4 connections) — `src/core/DmaSound.hpp`
- **.lmcYmFactor()** (4 connections) — `src/core/DmaSound.hpp`
- **.onHbl()** (4 connections) — `src/core/DmaSound.hpp`
- **.startNewFrame()** (4 connections) — `src/core/DmaSound.hpp`
- **.reset()** (4 connections) — `src/io/Mfp.hpp`
- **.setStfLowPass()** (4 connections) — `src/core/YM2149.hpp`
- **testTtDmaSoundClock()** (4 connections) — `tests/tt_dmasound_clock_logic.cpp`
- **.rdDmaSnd()** (3 connections) — `src/core/Bus.hpp`
- **.catchUpMicrowire()** (3 connections) — `src/core/DmaSound.hpp`
- **.setOutputScale()** (3 connections) — `src/core/YM2149.hpp`
- **2026-12-05 — DSP56001 : erreurs du SSI d'après le manuel, rustine d'Hatari retirée** (3 connections) — `CHANGELOG.md`
- **Le fetch du son DMA se mesure enfin — et c'est l'oracle qui ne se reproduit pas (2026-09-02)** (3 connections) — `CHANGELOG.md`
- **Écarts ouverts** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **Le compteur du son DMA** (3 connections) — `docs/STCPU_BENCH.md`
- **.armFrameEnd()** (2 connections) — `src/core/DmaSound.hpp`
- *... and 6 more nodes in this community*

## Relationships

- [Community 13](Community_13.md) (13 shared connections)
- [Community 4](Community_4.md) (6 shared connections)
- [Community 28](Community_28.md) (6 shared connections)
- [Community 97](Community_97.md) (4 shared connections)
- [Community 6](Community_6.md) (3 shared connections)
- [Community 39](Community_39.md) (3 shared connections)
- [Community 130](Community_130.md) (3 shared connections)
- [Community 203](Community_203.md) (3 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 281](Community_281.md) (2 shared connections)
- [Community 334](Community_334.md) (2 shared connections)
- [Community 23](Community_23.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `docs/STCPU_BENCH.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.hpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`
- `tests/tt_dmasound_clock_logic.cpp`

## Audit Trail

- EXTRACTED: 35 (32%)
- INFERRED: 76 (68%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*