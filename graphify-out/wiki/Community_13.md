# Community 13

> 199 nodes

## Key Concepts

- **DmaSound** (180 connections) — `src/core/DmaSound.hpp`
- **DmaSound.cpp** (52 connections) — `src/core/DmaSound.cpp`
- **.write8()** (25 connections) — `src/core/DmaSound.hpp`
- **mixEmulatedFrame()** (21 connections) — `src/core/AudioMix.cpp`
- **Audio** (20 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (15 connections) — `docs/HATARI_DIVERGENCES.md`
- **SndRig** (11 connections) — `tests/selftest_logic.cpp`
- **.read8()** (10 connections) — `src/core/DmaSound.hpp`
- **.mixSegment()** (9 connections) — `src/core/DmaSound.hpp`
- **.mix()** (8 connections) — `src/core/DmaSound.hpp`
- **.mixStereo()** (8 connections) — `src/core/DmaSound.hpp`
- **.setScheduler()** (8 connections) — `src/core/DmaSound.hpp`
- **played()** (8 connections) — `tests/tt_dmasound_clock_logic.cpp`
- **.advanceMicrowire()** (7 connections) — `src/core/DmaSound.hpp`
- **.applyHpfStereo()** (7 connections) — `src/core/DmaSound.hpp`
- **.armFrameEnd()** (7 connections) — `src/core/DmaSound.hpp`
- **.updateDac()** (7 connections) — `src/core/DmaSound.hpp`
- **.Rig()** (7 connections) — `tests/dmasound_mono_logic.cpp`
- **DmaSound::onFetchEvent()** (7 connections) — `src/core/DmaSound.cpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fifoRefill()** (6 connections) — `src/core/DmaSound.hpp`
- **DmaSound::resbReset()** (6 connections) — `src/core/DmaSound.cpp`
- **DmaSound::updateDac()** (6 connections) — `src/core/DmaSound.cpp`
- **dacHz()** (6 connections) — `src/core/DmaSound.cpp`
- *... and 174 more nodes in this community*

## Relationships

- [Community 175](Community_175.md) (24 shared connections)
- [Community 405](Community_405.md) (14 shared connections)
- [Community 230](Community_230.md) (14 shared connections)
- [Community 28](Community_28.md) (10 shared connections)
- [Community 14](Community_14.md) (8 shared connections)
- [Community 451](Community_451.md) (7 shared connections)
- [Community 24](Community_24.md) (7 shared connections)
- [Community 212](Community_212.md) (6 shared connections)
- [Community 7](Community_7.md) (5 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 133](Community_133.md) (4 shared connections)
- [Community 292](Community_292.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/STCPU_BENCH.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/AudioMix.cpp`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`
- `tests/dmasound_mono_logic.cpp`
- `tests/selftest_logic.cpp`
- `tests/tt_dmasound_clock_logic.cpp`

## Audit Trail

- EXTRACTED: 302 (66%)
- INFERRED: 159 (34%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*