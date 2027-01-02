# Community 3

> 98 nodes

## Key Concepts

- **Bus.cpp** (142 connections) — `src/core/Bus.cpp`
- **.peekMapped8()** (31 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (30 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (30 connections) — `src/core/Bus.hpp`
- **.mmuTranslate()** (29 connections) — `src/core/Bus.hpp`
- **.wide32()** (27 connections) — `src/core/Bus.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.busFault()** (23 connections) — `src/core/Bus.hpp`
- **.peek8()** (22 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (20 connections) — `src/core/Bus.hpp`
- **.mmioWrite8()** (17 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (17 connections) — `src/core/Bus.hpp`
- **Bus — écarts voulus (ne pas réaligner)** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.busFaultNSlow()** (14 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (14 connections) — `src/core/Bus.hpp`
- **.ramAt()** (14 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (14 connections) — `src/core/Bus.hpp`
- **3. Les optimisations, et ce qu'elles paient** (13 connections) — `docs/PERFORMANCE.md`
- **.hostRamPtr()** (12 connections) — `src/core/Bus.hpp`
- **.pokeRam8()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.novaMemorySelect()** (11 connections) — `src/core/Bus.hpp`
- **.romWindowSize()** (11 connections) — `src/core/Bus.hpp`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **DmaSound::fifoRefill()** (10 connections) — `src/core/DmaSound.cpp`
- *... and 73 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (90 shared connections)
- [Community 20](Community_20.md) (36 shared connections)
- [Community 718](Community_718.md) (32 shared connections)
- [Community 27](Community_27.md) (18 shared connections)
- [Community 899](Community_899.md) (16 shared connections)
- [Community 59](Community_59.md) (14 shared connections)
- [Community 193](Community_193.md) (13 shared connections)
- [Community 98](Community_98.md) (13 shared connections)
- [Community 727](Community_727.md) (12 shared connections)
- [Community 182](Community_182.md) (11 shared connections)
- [Community 81](Community_81.md) (11 shared connections)
- [Community 5](Community_5.md) (10 shared connections)

## Source Files

- `DEV.md`
- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `docs/archive/CHANGELOG_0.5_et_avant.md`
- `docs/archive/CHANGELOG_0.6.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/MmuGlue.hpp`
- `src/io/Nova.hpp`
- `tests/mmu_logic.cpp`

## Audit Trail

- EXTRACTED: 300 (44%)
- INFERRED: 380 (56%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*