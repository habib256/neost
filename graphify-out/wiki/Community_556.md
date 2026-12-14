# Community 556

> 74 nodes

## Key Concepts

- **.read8Slow()** (29 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (27 connections) — `src/core/Bus.hpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **.busFault()** (23 connections) — `src/core/Bus.hpp`
- **.peek8()** (21 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (20 connections) — `src/core/Bus.hpp`
- **.wide32()** (20 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (17 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (15 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (13 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (13 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.romWindowSize()** (11 connections) — `src/core/Bus.hpp`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **.addressMask()** (10 connections) — `src/core/Bus.hpp`
- **drawBitmapExplorer()** (10 connections) — `src/gui/DebugWindows.cpp`
- **.heatNoteHostRange()** (9 connections) — `src/core/Bus.hpp`
- **.protectedBusCycle()** (9 connections) — `src/core/Bus.hpp`
- **.cartPortSelect()** (9 connections) — `src/core/Bus.hpp`
- **Bus::heatLocate()** (9 connections) — `src/core/Bus.cpp`
- **.novaEnabled()** (9 connections) — `src/core/Bus.hpp`
- **.novaIoSelect()** (9 connections) — `src/core/Bus.hpp`
- *... and 49 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (50 shared connections)
- [Community 9](Community_9.md) (39 shared connections)
- [Community 405](Community_405.md) (27 shared connections)
- [Community 696](Community_696.md) (12 shared connections)
- [Community 27](Community_27.md) (12 shared connections)
- [Community 81](Community_81.md) (11 shared connections)
- [Community 10](Community_10.md) (9 shared connections)
- [Community 613](Community_613.md) (7 shared connections)
- [Community 468](Community_468.md) (6 shared connections)
- [Community 130](Community_130.md) (6 shared connections)
- [Community 757](Community_757.md) (4 shared connections)
- [Community 745](Community_745.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/IMPLEMENTED.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Shifter.hpp`
- `src/gui/DebugWindows.cpp`
- `src/io/Nova.hpp`

## Audit Trail

- EXTRACTED: 155 (35%)
- INFERRED: 289 (65%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*