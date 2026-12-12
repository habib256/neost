# Community 41

> 74 nodes

## Key Concepts

- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (25 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (22 connections) — `src/core/Bus.hpp`
- **.wide32()** (20 connections) — `src/core/Bus.hpp`
- **.busFault()** (18 connections) — `src/core/Bus.hpp`
- **.peek8()** (17 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaWrite8()** (15 connections) — `src/core/Bus.hpp`
- **namedRanges()** (15 connections) — `src/core/HeatMapView.cpp`
- **.dmaRead8()** (14 connections) — `src/core/Bus.hpp`
- **.peekMapped8()** (14 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (14 connections) — `src/core/Bus.hpp`
- **describeBus()** (14 connections) — `src/core/HeatMapView.cpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (13 connections) — `src/core/Bus.hpp`
- **.falconFastRam()** (13 connections) — `src/core/Bus.hpp`
- **.hostRamPtr()** (12 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.romWindowSize()** (11 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (10 connections) — `src/core/Bus.hpp`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **memConfigForBytes()** (10 connections) — `src/core/MachineType.hpp`
- **drawBitmapExplorer()** (10 connections) — `src/gui/DebugWindows.cpp`
- **.heatNoteHostRange()** (9 connections) — `src/core/Bus.hpp`
- *... and 49 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (58 shared connections)
- [Community 677](Community_677.md) (26 shared connections)
- [Community 18](Community_18.md) (15 shared connections)
- [Community 141](Community_141.md) (13 shared connections)
- [Community 85](Community_85.md) (10 shared connections)
- [Community 230](Community_230.md) (10 shared connections)
- [Community 142](Community_142.md) (8 shared connections)
- [Community 27](Community_27.md) (7 shared connections)
- [Community 221](Community_221.md) (7 shared connections)
- [Community 82](Community_82.md) (7 shared connections)
- [Community 10](Community_10.md) (6 shared connections)
- [Community 130](Community_130.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/IMPLEMENTED.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/HeatMap.hpp`
- `src/core/HeatMapView.cpp`
- `src/core/MachineType.hpp`
- `src/gui/DebugWindows.cpp`
- `tests/heatmapview_logic.cpp`

## Audit Trail

- EXTRACTED: 159 (35%)
- INFERRED: 294 (65%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*