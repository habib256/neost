# Community 13

> 214 nodes

## Key Concepts

- **DmaSound** (180 connections) — `src/core/DmaSound.hpp`
- **DmaSound.cpp** (52 connections) — `src/core/DmaSound.cpp`
- **.write8()** (25 connections) — `src/core/DmaSound.hpp`
- **mixEmulatedFrame()** (21 connections) — `src/core/AudioMix.cpp`
- **Refermés** (15 connections) — `docs/HATARI_DIVERGENCES.md`
- **Cartographie Hatari ↔ NeoST — audit de correspondance** (13 connections) — `docs/HATARI_MAPPING.md`
- **BlitRig** (11 connections) — `tests/selftest_logic.cpp`
- **SndRig** (11 connections) — `tests/selftest_logic.cpp`
- **Rig** (11 connections) — `tests/dmasound_mono_logic.cpp`
- **.read8()** (10 connections) — `src/core/DmaSound.hpp`
- **.onHbl()** (10 connections) — `src/core/Machine.hpp`
- **DmaSound::fifoRefill()** (10 connections) — `src/core/DmaSound.cpp`
- **.mixSegment()** (9 connections) — `src/core/DmaSound.hpp`
- **.mix()** (8 connections) — `src/core/DmaSound.hpp`
- **.mixStereo()** (8 connections) — `src/core/DmaSound.hpp`
- **.setScheduler()** (8 connections) — `src/core/DmaSound.hpp`
- **played()** (8 connections) — `tests/tt_dmasound_clock_logic.cpp`
- **.applyHpfStereo()** (7 connections) — `src/core/DmaSound.hpp`
- **.armFrameEnd()** (7 connections) — `src/core/DmaSound.hpp`
- **.fifoRefill()** (7 connections) — `src/core/DmaSound.hpp`
- **.updateDac()** (7 connections) — `src/core/DmaSound.hpp`
- **.Rig()** (7 connections) — `tests/dmasound_mono_logic.cpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.liveCounter()** (6 connections) — `src/core/DmaSound.hpp`
- *... and 189 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (33 shared connections)
- [Community 24](Community_24.md) (21 shared connections)
- [Community 451](Community_451.md) (14 shared connections)
- [Community 405](Community_405.md) (12 shared connections)
- [Community 76](Community_76.md) (8 shared connections)
- [Community 10](Community_10.md) (7 shared connections)
- [Community 757](Community_757.md) (6 shared connections)
- [Community 292](Community_292.md) (5 shared connections)
- [Community 9](Community_9.md) (4 shared connections)
- [Community 556](Community_556.md) (4 shared connections)
- [Community 133](Community_133.md) (4 shared connections)
- [Community 282](Community_282.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/STCPU_BENCH.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/AudioMix.cpp`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.hpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`
- `tests/dmasound_microwire_byte_logic.cpp`
- `tests/dmasound_microwire_timing_logic.cpp`
- `tests/dmasound_mono_logic.cpp`
- `tests/selftest_logic.cpp`
- `tests/tt_dmasound_clock_logic.cpp`

## Audit Trail

- EXTRACTED: 337 (68%)
- INFERRED: 157 (32%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*