# Community 79

> 35 nodes

## Key Concepts

- **Audio** (17 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (15 connections) — `docs/HATARI_DIVERGENCES.md`
- **.read8()** (10 connections) — `src/core/DmaSound.hpp`
- **.applyAudioPath()** (8 connections) — `src/core/Machine.hpp`
- **render()** (8 connections) — `tests/ym_c10_noise_logic.cpp`
- **ym_c10_noise_logic.cpp** (8 connections) — `tests/ym_c10_noise_logic.cpp`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **Audit Hatari, 10ᵉ passe : le banc Super Hang-On, la chaîne son STE et sa chasse, en détail (2026-08-06/07)** (6 connections) — `CHANGELOG.md`
- **.setHpfBypass()** (5 connections) — `src/core/YM2149.hpp`
- **.lmcYmFactor()** (4 connections) — `src/core/DmaSound.hpp`
- **.resbReset()** (4 connections) — `src/core/DmaSound.hpp`
- **.setStfLowPass()** (4 connections) — `src/core/YM2149.hpp`
- **testTtDmaSoundClock()** (4 connections) — `tests/tt_dmasound_clock_logic.cpp`
- **setReg()** (4 connections) — `tests/ym_c10_noise_logic.cpp`
- **testYmC10Noise()** (4 connections) — `tests/ym_c10_noise_logic.cpp`
- **.rdDmaSnd()** (3 connections) — `src/core/Bus.hpp`
- **.catchUpMicrowire()** (3 connections) — `src/core/DmaSound.hpp`
- **.fifoRefill()** (3 connections) — `src/core/DmaSound.hpp`
- **.liveCounter()** (3 connections) — `src/core/DmaSound.hpp`
- **.liveCounter()** (3 connections) — `src/core/DmaSound.hpp`
- **.onHbl()** (3 connections) — `src/core/DmaSound.hpp`
- **.startNewFrame()** (3 connections) — `src/core/DmaSound.hpp`
- **.setOutputScale()** (3 connections) — `src/core/YM2149.hpp`
- **swing()** (3 connections) — `tests/ym_c10_noise_logic.cpp`
- *... and 10 more nodes in this community*

## Relationships

- [Community 13](Community_13.md) (13 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 25](Community_25.md) (5 shared connections)
- [Community 28](Community_28.md) (5 shared connections)
- [Community 90](Community_90.md) (4 shared connections)
- [Community 127](Community_127.md) (3 shared connections)
- [Community 481](Community_481.md) (3 shared connections)
- [Community 69](Community_69.md) (3 shared connections)
- [Community 10](Community_10.md) (3 shared connections)
- [Community 475](Community_475.md) (3 shared connections)
- [Community 187](Community_187.md) (2 shared connections)
- [Community 594](Community_594.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.hpp`
- `src/core/YM2149.hpp`
- `tests/selftest_logic.cpp`
- `tests/tt_dmasound_clock_logic.cpp`
- `tests/ym_c10_noise_logic.cpp`

## Audit Trail

- EXTRACTED: 46 (40%)
- INFERRED: 68 (60%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*