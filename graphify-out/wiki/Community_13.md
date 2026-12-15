# Community 13

> 204 nodes

## Key Concepts

- **DmaSound** (180 connections) — `src/core/DmaSound.hpp`
- **DmaSound.cpp** (52 connections) — `src/core/DmaSound.cpp`
- **.write8()** (25 connections) — `src/core/DmaSound.hpp`
- **mixEmulatedFrame()** (21 connections) — `src/core/AudioMix.cpp`
- **Audio** (20 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (15 connections) — `docs/HATARI_DIVERGENCES.md`
- **Cartographie Hatari ↔ NeoST — audit de correspondance** (13 connections) — `docs/HATARI_MAPPING.md`
- **SndRig** (11 connections) — `tests/selftest_logic.cpp`
- **.read8()** (10 connections) — `src/core/DmaSound.hpp`
- **.mixSegment()** (9 connections) — `src/core/DmaSound.hpp`
- **10. GEMDOS HD / cartouche / RTC / SCU / joysticks (gemdos.c, cart.c, rtc.c, scu_vme.c, joy.c)** (9 connections) — `docs/HATARI_MAPPING.md`
- **.mix()** (8 connections) — `src/core/DmaSound.hpp`
- **.mixStereo()** (8 connections) — `src/core/DmaSound.hpp`
- **.setScheduler()** (8 connections) — `src/core/DmaSound.hpp`
- **played()** (8 connections) — `tests/tt_dmasound_clock_logic.cpp`
- **.applyHpfStereo()** (7 connections) — `src/core/DmaSound.hpp`
- **.armFrameEnd()** (7 connections) — `src/core/DmaSound.hpp`
- **.updateDac()** (7 connections) — `src/core/DmaSound.hpp`
- **.Rig()** (7 connections) — `tests/dmasound_mono_logic.cpp`
- **testTtAudioLevel()** (7 connections) — `tests/tt_audio_level_logic.cpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.fifoRefill()** (6 connections) — `src/core/DmaSound.hpp`
- **DmaSound::resbReset()** (6 connections) — `src/core/DmaSound.cpp`
- **DmaSound::updateDac()** (6 connections) — `src/core/DmaSound.cpp`
- *... and 179 more nodes in this community*

## Relationships

- [Community 7](Community_7.md) (30 shared connections)
- [Community 28](Community_28.md) (17 shared connections)
- [Community 405](Community_405.md) (16 shared connections)
- [Community 472](Community_472.md) (14 shared connections)
- [Community 49](Community_49.md) (8 shared connections)
- [Community 451](Community_451.md) (8 shared connections)
- [Community 6](Community_6.md) (7 shared connections)
- [Community 292](Community_292.md) (6 shared connections)
- [Community 94](Community_94.md) (5 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 133](Community_133.md) (4 shared connections)
- [Community 76](Community_76.md) (3 shared connections)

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
- `src/io/GemdosHd.hpp`
- `src/io/Mfp.hpp`
- `tests/dmasound_mono_logic.cpp`
- `tests/selftest_logic.cpp`
- `tests/tt_audio_level_logic.cpp`
- `tests/tt_dmasound_clock_logic.cpp`

## Audit Trail

- EXTRACTED: 319 (66%)
- INFERRED: 166 (34%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*