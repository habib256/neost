# Community 13

> 178 nodes

## Key Concepts

- **DmaSound** (179 connections) — `src/core/DmaSound.hpp`
- **DmaSound.cpp** (50 connections) — `src/core/DmaSound.cpp`
- **.write8()** (23 connections) — `src/core/DmaSound.hpp`
- **mixEmulatedFrame()** (20 connections) — `src/core/AudioMix.cpp`
- **Audio** (18 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (15 connections) — `docs/HATARI_DIVERGENCES.md`
- **.mixSegment()** (9 connections) — `src/core/DmaSound.hpp`
- **.read8()** (9 connections) — `src/core/DmaSound.hpp`
- **DmaSound::fifoRefill()** (9 connections) — `src/core/DmaSound.cpp`
- **.mix()** (8 connections) — `src/core/DmaSound.hpp`
- **.mixStereo()** (8 connections) — `src/core/DmaSound.hpp`
- **played()** (8 connections) — `tests/tt_dmasound_clock_logic.cpp`
- **.applyHpfStereo()** (7 connections) — `src/core/DmaSound.hpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateDac()** (6 connections) — `src/core/DmaSound.hpp`
- **.onHbl()** (6 connections) — `src/core/Machine.hpp`
- **DmaSound::resbReset()** (6 connections) — `src/core/DmaSound.cpp`
- **DmaSound::updateDac()** (6 connections) — `src/core/DmaSound.cpp`
- **dacHz()** (6 connections) — `src/core/DmaSound.cpp`
- **dacRatio()** (6 connections) — `src/core/DmaSound.cpp`
- **6. Son DMA STE / Microwire / LMC1992 (dmaSnd.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **.armFrameEnd()** (5 connections) — `src/core/DmaSound.hpp`
- **.capPullLR()** (5 connections) — `src/core/DmaSound.hpp`
- **.fifoRefill()** (5 connections) — `src/core/DmaSound.hpp`
- *... and 153 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (32 shared connections)
- [Community 677](Community_677.md) (9 shared connections)
- [Community 475](Community_475.md) (9 shared connections)
- [Community 499](Community_499.md) (9 shared connections)
- [Community 142](Community_142.md) (7 shared connections)
- [Community 467](Community_467.md) (7 shared connections)
- [Community 28](Community_28.md) (6 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 41](Community_41.md) (4 shared connections)
- [Community 25](Community_25.md) (3 shared connections)
- [Community 94](Community_94.md) (3 shared connections)
- [Community 118](Community_118.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CASE_STUDIES.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/AudioMix.cpp`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.hpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`
- `tests/tt_dmasound_clock_logic.cpp`

## Audit Trail

- EXTRACTED: 281 (68%)
- INFERRED: 132 (32%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*