# Community 13

> 189 nodes

## Key Concepts

- **DmaSound** (179 connections) — `src/core/DmaSound.hpp`
- **DmaSound.cpp** (50 connections) — `src/core/DmaSound.cpp`
- **.write8()** (25 connections) — `src/core/DmaSound.hpp`
- **mixEmulatedFrame()** (20 connections) — `src/core/AudioMix.cpp`
- **Audio** (18 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (15 connections) — `docs/HATARI_DIVERGENCES.md`
- **Cartographie Hatari ↔ NeoST — audit de correspondance** (13 connections) — `docs/HATARI_MAPPING.md`
- **.read8()** (10 connections) — `src/core/DmaSound.hpp`
- **.mixSegment()** (9 connections) — `src/core/DmaSound.hpp`
- **DmaSound::fifoRefill()** (9 connections) — `src/core/DmaSound.cpp`
- **.mix()** (8 connections) — `src/core/DmaSound.hpp`
- **.mixStereo()** (8 connections) — `src/core/DmaSound.hpp`
- **played()** (8 connections) — `tests/tt_dmasound_clock_logic.cpp`
- **.applyHpfStereo()** (7 connections) — `src/core/DmaSound.hpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateDac()** (6 connections) — `src/core/DmaSound.hpp`
- **.onHbl()** (6 connections) — `src/core/Machine.hpp`
- **DmaSound::armFrameEnd()** (6 connections) — `src/core/DmaSound.cpp`
- **DmaSound::resbReset()** (6 connections) — `src/core/DmaSound.cpp`
- **DmaSound::updateDac()** (6 connections) — `src/core/DmaSound.cpp`
- **dacHz()** (6 connections) — `src/core/DmaSound.cpp`
- **dacRatio()** (6 connections) — `src/core/DmaSound.cpp`
- **5. PSG / YM2149 (psg.c, sound.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **6. Son DMA STE / Microwire / LMC1992 (dmaSnd.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- *... and 164 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (22 shared connections)
- [Community 245](Community_245.md) (12 shared connections)
- [Community 467](Community_467.md) (12 shared connections)
- [Community 189](Community_189.md) (10 shared connections)
- [Community 621](Community_621.md) (10 shared connections)
- [Community 28](Community_28.md) (10 shared connections)
- [Community 14](Community_14.md) (9 shared connections)
- [Community 25](Community_25.md) (8 shared connections)
- [Community 51](Community_51.md) (5 shared connections)
- [Community 88](Community_88.md) (4 shared connections)
- [Community 225](Community_225.md) (3 shared connections)
- [Community 118](Community_118.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `src/core/AudioMix.cpp`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.hpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`
- `tests/selftest_logic.cpp`
- `tests/tt_dmasound_clock_logic.cpp`

## Audit Trail

- EXTRACTED: 297 (66%)
- INFERRED: 152 (34%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*