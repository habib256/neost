# Community 14

> 302 nodes

## Key Concepts

- **Bus** (304 connections) — `src/core/Bus.hpp`
- **Bus.cpp** (133 connections) — `src/core/Bus.cpp`
- **machineHas68030()** (45 connections) — `src/core/MachineType.hpp`
- **Shifter::glueSelfTest()** (28 connections) — `src/core/VideoGlue.cpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **machineIsSte()** (26 connections) — `src/core/MachineType.hpp`
- **testMmuMapping()** (26 connections) — `tests/mmu_logic.cpp`
- **.normalizeAddress()** (25 connections) — `src/core/Bus.hpp`
- **.videl()** (21 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (20 connections) — `src/core/Bus.hpp`
- **.busFault()** (19 connections) — `src/core/Bus.hpp`
- **.write8()** (19 connections) — `src/core/Shifter.hpp`
- **.wide32()** (19 connections) — `src/core/Bus.hpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.peek8()** (15 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (14 connections) — `src/core/Bus.hpp`
- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (12 connections) — `src/core/Bus.hpp`
- *... and 277 more nodes in this community*

## Relationships

- [Community 230](Community_230.md) (65 shared connections)
- [Community 553](Community_553.md) (36 shared connections)
- [Community 175](Community_175.md) (35 shared connections)
- [Community 27](Community_27.md) (23 shared connections)
- [Community 189](Community_189.md) (15 shared connections)
- [Community 5](Community_5.md) (15 shared connections)
- [Community 12](Community_12.md) (14 shared connections)
- [Community 172](Community_172.md) (13 shared connections)
- [Community 10](Community_10.md) (12 shared connections)
- [Community 37](Community_37.md) (12 shared connections)
- [Community 138](Community_138.md) (12 shared connections)
- [Community 24](Community_24.md) (11 shared connections)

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
- `src/core/Cpu68k.hpp`
- `src/core/MachineType.hpp`
- `src/core/MmuGlue.hpp`
- `src/core/Shifter.hpp`
- `src/core/VideoGlue.cpp`
- `src/gui/DebugWindows.cpp`
- `src/io/Scu.hpp`
- `src/io/TtScsi.hpp`
- `tests/mmu_logic.cpp`

## Audit Trail

- EXTRACTED: 638 (56%)
- INFERRED: 502 (44%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*