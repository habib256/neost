# Community 876

> 81 nodes

## Key Concepts

- **Bus.cpp** (140 connections) — `src/core/Bus.cpp`
- **.peekMapped8()** (31 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (30 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (29 connections) — `src/core/Bus.hpp`
- **.mmuTranslate()** (28 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.wide32()** (24 connections) — `src/core/Bus.hpp`
- **.busFault()** (23 connections) — `src/core/Bus.hpp`
- **.peek8()** (22 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (20 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (17 connections) — `src/core/Bus.hpp`
- **.dmaRead8()** (16 connections) — `src/core/Bus.hpp`
- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.ramAt()** (14 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (14 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (13 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.pokeRam8()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.novaMemorySelect()** (11 connections) — `src/core/Bus.hpp`
- **.romWindowSize()** (11 connections) — `src/core/Bus.hpp`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- *... and 56 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (87 shared connections)
- [Community 20](Community_20.md) (38 shared connections)
- [Community 418](Community_418.md) (22 shared connections)
- [Community 899](Community_899.md) (16 shared connections)
- [Community 27](Community_27.md) (15 shared connections)
- [Community 98](Community_98.md) (12 shared connections)
- [Community 10](Community_10.md) (11 shared connections)
- [Community 897](Community_897.md) (10 shared connections)
- [Community 12](Community_12.md) (10 shared connections)
- [Community 423](Community_423.md) (10 shared connections)
- [Community 349](Community_349.md) (9 shared connections)
- [Community 182](Community_182.md) (8 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/MmuGlue.hpp`
- `tests/mmu_logic.cpp`

## Audit Trail

- EXTRACTED: 274 (43%)
- INFERRED: 361 (57%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*