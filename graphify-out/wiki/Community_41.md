# Community 41

> 43 nodes

## Key Concepts

- **.write8()** (23 connections) — `src/core/DmaSound.hpp`
- **Audio** (18 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (15 connections) — `docs/HATARI_DIVERGENCES.md`
- **Cartographie Hatari ↔ NeoST — audit de correspondance** (13 connections) — `docs/HATARI_MAPPING.md`
- **.fifoRefill()** (9 connections) — `src/core/DmaSound.hpp`
- **.read8()** (9 connections) — `src/core/DmaSound.hpp`
- **.liveCounter()** (8 connections) — `src/core/DmaSound.hpp`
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
- **.reset()** (4 connections) — `src/io/Mfp.hpp`
- *... and 18 more nodes in this community*

## Relationships

- [Community 13](Community_13.md) (22 shared connections)
- [Community 176](Community_176.md) (13 shared connections)
- [Community 607](Community_607.md) (9 shared connections)
- [Community 627](Community_627.md) (7 shared connections)
- [Community 6](Community_6.md) (7 shared connections)
- [Community 82](Community_82.md) (5 shared connections)
- [Community 400](Community_400.md) (4 shared connections)
- [Community 8](Community_8.md) (4 shared connections)
- [Community 553](Community_553.md) (3 shared connections)
- [Community 241](Community_241.md) (3 shared connections)
- [Community 625](Community_625.md) (3 shared connections)
- [Community 70](Community_70.md) (3 shared connections)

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
- `src/io/Mfp.hpp`
- `tests/tt_dmasound_clock_logic.cpp`

## Audit Trail

- EXTRACTED: 79 (43%)
- INFERRED: 106 (57%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*