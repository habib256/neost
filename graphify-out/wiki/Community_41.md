# Community 41

> 134 nodes

## Key Concepts

- **Bus.cpp** (132 connections) — `src/core/Bus.cpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.normalizeAddress()** (25 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (22 connections) — `src/core/Bus.hpp`
- **.wide32()** (20 connections) — `src/core/Bus.hpp`
- **.write8()** (19 connections) — `src/core/Shifter.hpp`
- **.busFault()** (18 connections) — `src/core/Bus.hpp`
- **.peek8()** (17 connections) — `src/core/Bus.hpp`
- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaWrite8()** (15 connections) — `src/core/Bus.hpp`
- **.dmaRead8()** (14 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (14 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (14 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (13 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (12 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.romWindowSize()** (11 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (10 connections) — `src/core/Bus.hpp`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **.wrPsg()** (10 connections) — `src/core/Bus.hpp`
- *... and 109 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (96 shared connections)
- [Community 19](Community_19.md) (25 shared connections)
- [Community 51](Community_51.md) (25 shared connections)
- [Community 27](Community_27.md) (25 shared connections)
- [Community 557](Community_557.md) (19 shared connections)
- [Community 230](Community_230.md) (12 shared connections)
- [Community 187](Community_187.md) (10 shared connections)
- [Community 13](Community_13.md) (10 shared connections)
- [Community 5](Community_5.md) (8 shared connections)
- [Community 130](Community_130.md) (8 shared connections)
- [Community 6](Community_6.md) (7 shared connections)
- [Community 141](Community_141.md) (7 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HARDWARE_SOURCES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/BitmapView.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.cpp`
- `src/core/Shifter.hpp`
- `src/core/YM2149.hpp`
- `src/gui/DebugWindows.cpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.hpp`
- `tests/mmu_logic.cpp`

## Audit Trail

- EXTRACTED: 331 (47%)
- INFERRED: 374 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*