# Community 243

> 17 nodes

## Key Concepts

- **.write8()** (23 connections) — `src/core/DmaSound.hpp`
- **.read8()** (9 connections) — `src/core/DmaSound.hpp`
- **played()** (8 connections) — `tests/tt_dmasound_clock_logic.cpp`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **6. Son DMA STE / Microwire / LMC1992 (dmaSnd.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **testTtDmaSoundClock()** (4 connections) — `tests/tt_dmasound_clock_logic.cpp`
- **.rdDmaSnd()** (3 connections) — `src/core/Bus.hpp`
- **.wrDmaSnd()** (3 connections) — `src/core/Bus.hpp`
- **.catchUpMicrowire()** (3 connections) — `src/core/DmaSound.hpp`
- **.decodeMicrowire()** (3 connections) — `src/core/DmaSound.hpp`
- **.startNewFrame()** (3 connections) — `src/core/DmaSound.hpp`
- **.armFrameEnd()** (2 connections) — `src/core/DmaSound.hpp`
- **.fifoSetStereo()** (2 connections) — `src/core/DmaSound.hpp`
- **.mwMaskRead()** (2 connections) — `src/core/DmaSound.hpp`
- **.onHbl()** (2 connections) — `src/core/DmaSound.hpp`
- **.resbReset()** (2 connections) — `src/core/DmaSound.hpp`
- **Systematic Error : le masque Microwire écrit en plein décalage (2026-11-11)** (2 connections) — `docs/CASE_STUDIES.md`

## Relationships

- [Community 13](Community_13.md) (11 shared connections)
- [Community 41](Community_41.md) (5 shared connections)
- [Community 176](Community_176.md) (5 shared connections)
- [Community 359](Community_359.md) (4 shared connections)
- [Community 159](Community_159.md) (3 shared connections)
- [Community 296](Community_296.md) (3 shared connections)
- [Community 572](Community_572.md) (3 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 20](Community_20.md) (2 shared connections)
- [Community 455](Community_455.md) (1 shared connections)
- [Community 402](Community_402.md) (1 shared connections)
- [Community 461](Community_461.md) (1 shared connections)

## Source Files

- `docs/CASE_STUDIES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.hpp`
- `tests/tt_dmasound_clock_logic.cpp`

## Audit Trail

- EXTRACTED: 24 (36%)
- INFERRED: 42 (64%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*