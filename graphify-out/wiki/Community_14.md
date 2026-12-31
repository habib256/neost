# Community 14

> 300 nodes

## Key Concepts

- **Bus** (352 connections) — `src/core/Bus.hpp`
- **Bus.cpp** (142 connections) — `src/core/Bus.cpp`
- **.peekMapped8()** (31 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (30 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (30 connections) — `src/core/Bus.hpp`
- **.mmuTranslate()** (29 connections) — `src/core/Bus.hpp`
- **.wide32()** (24 connections) — `src/core/Bus.hpp`
- **.busFault()** (23 connections) — `src/core/Bus.hpp`
- **.peek8()** (22 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (20 connections) — `src/core/Bus.hpp`
- **.mmioWrite8()** (17 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.busFaultNSlow()** (14 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (14 connections) — `src/core/Bus.hpp`
- **.ramAt()** (14 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (14 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **.pokeRam8()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.novaMemorySelect()** (11 connections) — `src/core/Bus.hpp`
- **.ramCycleRead16()** (11 connections) — `src/core/Bus.hpp`
- **.romWindowSize()** (11 connections) — `src/core/Bus.hpp`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **DmaSound::fifoRefill()** (10 connections) — `src/core/DmaSound.cpp`
- *... and 275 more nodes in this community*

## Relationships

- [Community 20](Community_20.md) (63 shared connections)
- [Community 61](Community_61.md) (31 shared connections)
- [Community 27](Community_27.md) (30 shared connections)
- [Community 349](Community_349.md) (25 shared connections)
- [Community 438](Community_438.md) (18 shared connections)
- [Community 9](Community_9.md) (17 shared connections)
- [Community 182](Community_182.md) (14 shared connections)
- [Community 98](Community_98.md) (14 shared connections)
- [Community 555](Community_555.md) (12 shared connections)
- [Community 13](Community_13.md) (12 shared connections)
- [Community 95](Community_95.md) (11 shared connections)
- [Community 899](Community_899.md) (11 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `TODO.md`
- `docs/FALCON_BRINGUP.md`
- `docs/HARDWARE_SOURCES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`
- `src/core/FalconTrace.hpp`
- `src/core/Shifter.hpp`

## Audit Trail

- EXTRACTED: 644 (59%)
- INFERRED: 439 (41%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*