# Community 41

> 40 nodes

## Key Concepts

- **.write8()** (23 connections) — `src/core/DmaSound.hpp`
- **Audio** (18 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (15 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fifoRefill()** (9 connections) — `src/core/DmaSound.hpp`
- **.read8()** (9 connections) — `src/core/DmaSound.hpp`
- **.liveCounter()** (8 connections) — `src/core/DmaSound.hpp`
- **played()** (8 connections) — `tests/tt_dmasound_clock_logic.cpp`
- **.applyHpfStereo()** (7 connections) — `src/core/DmaSound.hpp`
- **.armFrameEnd()** (7 connections) — `src/core/DmaSound.hpp`
- **.resbReset()** (7 connections) — `src/core/DmaSound.hpp`
- **.updateDac()** (7 connections) — `src/core/DmaSound.hpp`
- **DmaSound::onFetchEvent()** (7 connections) — `src/core/DmaSound.cpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.lmcYmFactor()** (6 connections) — `src/core/DmaSound.hpp`
- **.startNewFrame()** (6 connections) — `src/core/DmaSound.hpp`
- **DmaSound::resbReset()** (6 connections) — `src/core/DmaSound.cpp`
- **5. PSG / YM2149 (psg.c, sound.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **6. Son DMA STE / Microwire / LMC1992 (dmaSnd.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **.onHbl()** (5 connections) — `src/core/DmaSound.hpp`
- **.recordEvent()** (5 connections) — `src/core/DmaSound.hpp`
- **.applyLpfStf250()** (5 connections) — `src/core/YM2149.hpp`
- **DmaSound::liveCounter()** (5 connections) — `src/core/DmaSound.cpp`
- **DmaSound::onHbl()** (5 connections) — `src/core/DmaSound.cpp`
- **testTtDmaSoundClock()** (4 connections) — `tests/tt_dmasound_clock_logic.cpp`
- *... and 15 more nodes in this community*

## Relationships

- [Community 13](Community_13.md) (23 shared connections)
- [Community 176](Community_176.md) (13 shared connections)
- [Community 6](Community_6.md) (10 shared connections)
- [Community 28](Community_28.md) (6 shared connections)
- [Community 371](Community_371.md) (5 shared connections)
- [Community 10](Community_10.md) (5 shared connections)
- [Community 36](Community_36.md) (4 shared connections)
- [Community 293](Community_293.md) (3 shared connections)
- [Community 400](Community_400.md) (3 shared connections)
- [Community 8](Community_8.md) (3 shared connections)
- [Community 627](Community_627.md) (3 shared connections)
- [Community 14](Community_14.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CASE_STUDIES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/STCPU_BENCH.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/YM2149.hpp`
- `tests/tt_dmasound_clock_logic.cpp`

## Audit Trail

- EXTRACTED: 69 (40%)
- INFERRED: 104 (60%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*