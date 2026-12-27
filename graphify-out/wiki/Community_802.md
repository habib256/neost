# Community 802

> 138 nodes

## Key Concepts

- **YM2149** (107 connections) — `src/core/YM2149.hpp`
- **YM2149.cpp** (32 connections) — `src/core/YM2149.cpp`
- **.synthesizeFrame()** (14 connections) — `src/core/YM2149.hpp`
- **.wrPsg()** (10 connections) — `src/core/Bus.hpp`
- **.ioAccessWidth()** (10 connections) — `src/core/Bus.hpp`
- **render()** (10 connections) — `tests/ym_c10_noise_logic.cpp`
- **.dacTable()** (9 connections) — `src/core/YM2149.hpp`
- **.ym250Hz()** (9 connections) — `src/core/YM2149.hpp`
- **ym_c10_noise_logic.cpp** (9 connections) — `tests/ym_c10_noise_logic.cpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.addPsgWaitCycles()** (8 connections) — `src/core/Cpu68k.hpp`
- **.doSamples250()** (8 connections) — `src/core/YM2149.hpp`
- **testAciaOddByte()** (8 connections) — `tests/acia_odd_byte_logic.cpp`
- **Écarts voulus — ne pas réaligner** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **MFP 68901, RTC RP5C15, YM2149 — survol** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **.rdMfp()** (7 connections) — `src/core/Bus.hpp`
- **.renderHost()** (7 connections) — `src/core/YM2149.hpp`
- **.tapRaw()** (7 connections) — `src/core/YM2149.hpp`
- **kHblOff()** (7 connections) — `src/core/Machine.cpp`
- **parallelPulse()** (7 connections) — `tests/ym_c10_noise_logic.cpp`
- **Audit Hatari, 10ᵉ passe : le banc Super Hang-On, la chaîne son STE et sa chasse, en détail (2026-08-06/07)** (7 connections) — `CHANGELOG.md`
- **Docs à corriger** (7 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **5. Son (YM2149, DMA STE, Microwire/LMC1992) — `YM2149.cpp`, `DmaSound.cpp` ↔ `psg.c`, `sound.c`, `dmaSnd.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **5. PSG / YM2149 (psg.c, sound.c)** (7 connections) — `docs/HATARI_MAPPING.md`
- **.wrMfp()** (6 connections) — `src/core/Bus.hpp`
- *... and 113 more nodes in this community*

## Relationships

- [Community 85](Community_85.md) (30 shared connections)
- [Community 6](Community_6.md) (13 shared connections)
- [Community 48](Community_48.md) (12 shared connections)
- [Community 13](Community_13.md) (12 shared connections)
- [Community 899](Community_899.md) (11 shared connections)
- [Community 756](Community_756.md) (8 shared connections)
- [Community 14](Community_14.md) (6 shared connections)
- [Community 49](Community_49.md) (6 shared connections)
- [Community 292](Community_292.md) (5 shared connections)
- [Community 27](Community_27.md) (5 shared connections)
- [Community 71](Community_71.md) (5 shared connections)
- [Community 183](Community_183.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.cpp`
- `src/core/YM2149.cpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`
- `tests/acia_odd_byte_logic.cpp`
- `tests/ym_c10_noise_logic.cpp`

## Audit Trail

- EXTRACTED: 224 (61%)
- INFERRED: 144 (39%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*