# Community 13

> 189 nodes

## Key Concepts

- **DmaSound** (180 connections) — `src/core/DmaSound.hpp`
- **DmaSound.cpp** (52 connections) — `src/core/DmaSound.cpp`
- **.write8()** (25 connections) — `src/core/DmaSound.hpp`
- **mixEmulatedFrame()** (21 connections) — `src/core/AudioMix.cpp`
- **Refermés** (15 connections) — `docs/HATARI_DIVERGENCES.md`
- **.read8()** (10 connections) — `src/core/DmaSound.hpp`
- **testMfpGpipComposite()** (10 connections) — `tests/mfp_gpip_composite_logic.cpp`
- **.fifoRefill()** (9 connections) — `src/core/DmaSound.hpp`
- **.mixSegment()** (9 connections) — `src/core/DmaSound.hpp`
- **.liveCounter()** (8 connections) — `src/core/DmaSound.hpp`
- **.mix()** (8 connections) — `src/core/DmaSound.hpp`
- **.mixStereo()** (8 connections) — `src/core/DmaSound.hpp`
- **.setScheduler()** (8 connections) — `src/core/DmaSound.hpp`
- **played()** (8 connections) — `tests/tt_dmasound_clock_logic.cpp`
- **.applyHpfStereo()** (7 connections) — `src/core/DmaSound.hpp`
- **.armFrameEnd()** (7 connections) — `src/core/DmaSound.hpp`
- **.updateDac()** (7 connections) — `src/core/DmaSound.hpp`
- **.Rig()** (7 connections) — `tests/dmasound_mono_logic.cpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.lmcYmFactor()** (6 connections) — `src/core/DmaSound.hpp`
- **.startNewFrame()** (6 connections) — `src/core/DmaSound.hpp`
- **DmaSound::resbReset()** (6 connections) — `src/core/DmaSound.cpp`
- **DmaSound::updateDac()** (6 connections) — `src/core/DmaSound.cpp`
- **dacHz()** (6 connections) — `src/core/DmaSound.cpp`
- *... and 164 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (39 shared connections)
- [Community 405](Community_405.md) (17 shared connections)
- [Community 24](Community_24.md) (14 shared connections)
- [Community 14](Community_14.md) (9 shared connections)
- [Community 451](Community_451.md) (8 shared connections)
- [Community 696](Community_696.md) (8 shared connections)
- [Community 28](Community_28.md) (6 shared connections)
- [Community 292](Community_292.md) (5 shared connections)
- [Community 282](Community_282.md) (4 shared connections)
- [Community 133](Community_133.md) (4 shared connections)
- [Community 242](Community_242.md) (3 shared connections)
- [Community 289](Community_289.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/STCPU_BENCH.md`
- `src/core/AudioMix.cpp`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`
- `tests/dmasound_mono_logic.cpp`
- `tests/mfp_gpip_composite_logic.cpp`
- `tests/selftest_logic.cpp`
- `tests/tt_dmasound_clock_logic.cpp`

## Audit Trail

- EXTRACTED: 295 (66%)
- INFERRED: 153 (34%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*