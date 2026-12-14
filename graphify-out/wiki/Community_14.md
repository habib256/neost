# Community 14

> 304 nodes

## Key Concepts

- **Bus** (347 connections) — `src/core/Bus.hpp`
- **Bus.cpp** (135 connections) — `src/core/Bus.cpp`
- **.read8Slow()** (29 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (27 connections) — `src/core/Bus.hpp`
- **.videl()** (27 connections) — `src/core/Bus.hpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.busFault()** (23 connections) — `src/core/Bus.hpp`
- **.peek8()** (21 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (20 connections) — `src/core/Bus.hpp`
- **.wide32()** (20 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (17 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (15 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (13 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.romWindowSize()** (11 connections) — `src/core/Bus.hpp`
- **CartDevice** (10 connections) — `src/core/CartDevice.hpp`
- *... and 279 more nodes in this community*

## Relationships

- [Community 187](Community_187.md) (65 shared connections)
- [Community 9](Community_9.md) (44 shared connections)
- [Community 27](Community_27.md) (28 shared connections)
- [Community 757](Community_757.md) (26 shared connections)
- [Community 24](Community_24.md) (19 shared connections)
- [Community 558](Community_558.md) (16 shared connections)
- [Community 405](Community_405.md) (14 shared connections)
- [Community 292](Community_292.md) (11 shared connections)
- [Community 140](Community_140.md) (11 shared connections)
- [Community 82](Community_82.md) (10 shared connections)
- [Community 81](Community_81.md) (10 shared connections)
- [Community 133](Community_133.md) (10 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/IMPLEMENTED.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/BitmapView.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/CartDevice.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.cpp`
- `src/core/FalconTrace.hpp`
- `src/core/Shifter.hpp`
- `src/gui/DebugWindows.cpp`
- `src/io/Fdc.cpp`
- `src/io/GemdosHd.cpp`
- `src/io/MidiAcia.hpp`
- `tests/mmu_logic.cpp`

## Audit Trail

- EXTRACTED: 640 (57%)
- INFERRED: 484 (43%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*