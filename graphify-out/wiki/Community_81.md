# Community 81

> 51 nodes

## Key Concepts

- **.write8()** (25 connections) — `src/core/DmaSound.hpp`
- **Audio** (18 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (15 connections) — `docs/HATARI_DIVERGENCES.md`
- **Cartographie Hatari ↔ NeoST — audit de correspondance** (13 connections) — `docs/HATARI_MAPPING.md`
- **SndRig** (11 connections) — `tests/selftest_logic.cpp`
- **.read8()** (10 connections) — `src/core/DmaSound.hpp`
- **.fifoRefill()** (9 connections) — `src/core/DmaSound.hpp`
- **.liveCounter()** (8 connections) — `src/core/DmaSound.hpp`
- **.applyHpfStereo()** (7 connections) — `src/core/DmaSound.hpp`
- **.armFrameEnd()** (7 connections) — `src/core/DmaSound.hpp`
- **.resbReset()** (7 connections) — `src/core/DmaSound.hpp`
- **.updateDac()** (7 connections) — `src/core/DmaSound.hpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.startNewFrame()** (6 connections) — `src/core/DmaSound.hpp`
- **DmaSound::resbReset()** (6 connections) — `src/core/DmaSound.cpp`
- **Prochains travaux de précision** (6 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **5. PSG / YM2149 (psg.c, sound.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **6. Son DMA STE / Microwire / LMC1992 (dmaSnd.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **.onHbl()** (5 connections) — `src/core/DmaSound.hpp`
- **.recordEvent()** (5 connections) — `src/core/DmaSound.hpp`
- **.applyLpfStf250()** (5 connections) — `src/core/YM2149.hpp`
- **DmaSound::liveCounter()** (5 connections) — `src/core/DmaSound.cpp`
- **DmaSound::onHbl()** (5 connections) — `src/core/DmaSound.cpp`
- **.setStfLowPass()** (4 connections) — `src/core/YM2149.hpp`
- *... and 26 more nodes in this community*

## Relationships

- [Community 13](Community_13.md) (20 shared connections)
- [Community 6](Community_6.md) (16 shared connections)
- [Community 158](Community_158.md) (13 shared connections)
- [Community 28](Community_28.md) (8 shared connections)
- [Community 327](Community_327.md) (7 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 466](Community_466.md) (4 shared connections)
- [Community 44](Community_44.md) (3 shared connections)
- [Community 18](Community_18.md) (3 shared connections)
- [Community 175](Community_175.md) (3 shared connections)
- [Community 102](Community_102.md) (3 shared connections)
- [Community 115](Community_115.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/STCPU_BENCH.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/YM2149.hpp`
- `tests/selftest_logic.cpp`
- `tests/tt_dmasound_clock_logic.cpp`

## Audit Trail

- EXTRACTED: 94 (48%)
- INFERRED: 102 (52%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*