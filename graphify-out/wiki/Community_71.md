# Community 71

> 33 nodes

## Key Concepts

- **.write8()** (23 connections) — `src/core/DmaSound.hpp`
- **.read8()** (9 connections) — `src/core/DmaSound.hpp`
- **played()** (8 connections) — `tests/tt_dmasound_clock_logic.cpp`
- **.applyHpfStereo()** (7 connections) — `src/core/DmaSound.hpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.armFrameEnd()** (6 connections) — `src/core/DmaSound.hpp`
- **Prochains travaux de précision** (6 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **5. PSG / YM2149 (psg.c, sound.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **6. Son DMA STE / Microwire / LMC1992 (dmaSnd.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **.applyLpfStf250()** (5 connections) — `src/core/YM2149.hpp`
- **.liveCounter()** (4 connections) — `src/core/DmaSound.hpp`
- **testTtDmaSoundClock()** (4 connections) — `tests/tt_dmasound_clock_logic.cpp`
- **.rdDmaSnd()** (3 connections) — `src/core/Bus.hpp`
- **.wrDmaSnd()** (3 connections) — `src/core/Bus.hpp`
- **.catchUpMicrowire()** (3 connections) — `src/core/DmaSound.hpp`
- **.decodeMicrowire()** (3 connections) — `src/core/DmaSound.hpp`
- **.startNewFrame()** (3 connections) — `src/core/DmaSound.hpp`
- **.reset()** (3 connections) — `src/io/Mfp.hpp`
- **Audit de cartographie Hatari ↔ NeoST — tables du 2026-07-08 (archive)** (3 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **P4 — Audio (registre-exactitude et chaîne STE)** (3 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Écarts ouverts** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **Le compteur du son DMA** (3 connections) — `docs/STCPU_BENCH.md`
- **.armFrameEnd()** (2 connections) — `src/core/DmaSound.hpp`
- **.fifoSetStereo()** (2 connections) — `src/core/DmaSound.hpp`
- *... and 8 more nodes in this community*

## Relationships

- [Community 13](Community_13.md) (27 shared connections)
- [Community 6](Community_6.md) (9 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 28](Community_28.md) (4 shared connections)
- [Community 292](Community_292.md) (4 shared connections)
- [Community 402](Community_402.md) (3 shared connections)
- [Community 46](Community_46.md) (3 shared connections)
- [Community 176](Community_176.md) (3 shared connections)
- [Community 360](Community_360.md) (3 shared connections)
- [Community 359](Community_359.md) (2 shared connections)
- [Community 447](Community_447.md) (2 shared connections)
- [Community 128](Community_128.md) (1 shared connections)

## Source Files

- `docs/CASE_STUDIES.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/STCPU_BENCH.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.hpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`
- `tests/tt_dmasound_clock_logic.cpp`

## Audit Trail

- EXTRACTED: 50 (45%)
- INFERRED: 60 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*