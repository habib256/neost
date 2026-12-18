# Community 175

> 84 nodes

## Key Concepts

- **Bus.cpp** (138 connections) — `src/core/Bus.cpp`
- **.read8Slow()** (29 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (29 connections) — `src/core/Bus.hpp`
- **.mmuTranslate()** (28 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (28 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.busFault()** (23 connections) — `src/core/Bus.hpp`
- **.peek8()** (22 connections) — `src/core/Bus.hpp`
- **.wide32()** (22 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (20 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (15 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (14 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (13 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.ramAt()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.pokeRam8()** (11 connections) — `src/core/Bus.hpp`
- **.novaMemorySelect()** (11 connections) — `src/core/Bus.hpp`
- **.romWindowSize()** (11 connections) — `src/core/Bus.hpp`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **memConfigForBytes()** (10 connections) — `src/core/MachineType.hpp`
- **.heatNoteHostRange()** (9 connections) — `src/core/Bus.hpp`
- *... and 59 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (87 shared connections)
- [Community 20](Community_20.md) (32 shared connections)
- [Community 405](Community_405.md) (25 shared connections)
- [Community 120](Community_120.md) (18 shared connections)
- [Community 27](Community_27.md) (15 shared connections)
- [Community 51](Community_51.md) (14 shared connections)
- [Community 36](Community_36.md) (11 shared connections)
- [Community 12](Community_12.md) (9 shared connections)
- [Community 406](Community_406.md) (9 shared connections)
- [Community 81](Community_81.md) (8 shared connections)
- [Community 186](Community_186.md) (7 shared connections)
- [Community 223](Community_223.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/MachineType.hpp`
- `tests/mmu_logic.cpp`

## Audit Trail

- EXTRACTED: 271 (44%)
- INFERRED: 345 (56%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*