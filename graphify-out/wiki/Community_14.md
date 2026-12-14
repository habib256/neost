# Community 14

> 304 nodes

## Key Concepts

- **Bus** (335 connections) — `src/core/Bus.hpp`
- **Bus.cpp** (134 connections) — `src/core/Bus.cpp`
- **machineHas68030()** (47 connections) — `src/core/MachineType.hpp`
- **.videl()** (27 connections) — `src/core/Bus.hpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **Ce qui est implémenté — par sous-système** (18 connections) — `docs/IMPLEMENTED.md`
- **parseRamBytes()** (17 connections) — `src/core/MachineType.hpp`
- **.dmaWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Écarts voulus — ne pas réaligner** (16 connections) — `docs/HATARI_DIVERGENCES.md`
- **.dmaRead8()** (15 connections) — `src/core/Bus.hpp`
- **.loadTosImage()** (14 connections) — `src/core/Bus.hpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **cpuFastLimit()** (11 connections) — `src/core/Bus.hpp`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **.megaSteCacheFlushIfEnabled()** (10 connections) — `src/core/Bus.hpp`
- **memConfigForBytes()** (10 connections) — `src/core/MachineType.hpp`
- **ramLabel()** (10 connections) — `src/core/MachineType.hpp`
- **machineSummary()** (10 connections) — `src/gui/MachineSummary.hpp`
- **size_t** (10 connections)
- **Passes d'audit et chasses aux bugs** (10 connections) — `docs/IMPLEMENTED.md`
- **.mmioSlotFor()** (9 connections) — `src/core/Bus.hpp`
- **.rdDsp()** (9 connections) — `src/core/Bus.hpp`
- *... and 279 more nodes in this community*

## Relationships

- [Community 9](Community_9.md) (108 shared connections)
- [Community 415](Community_415.md) (55 shared connections)
- [Community 127](Community_127.md) (35 shared connections)
- [Community 27](Community_27.md) (34 shared connections)
- [Community 79](Community_79.md) (19 shared connections)
- [Community 332](Community_332.md) (15 shared connections)
- [Community 405](Community_405.md) (15 shared connections)
- [Community 10](Community_10.md) (13 shared connections)
- [Community 48](Community_48.md) (12 shared connections)
- [Community 100](Community_100.md) (11 shared connections)
- [Community 24](Community_24.md) (10 shared connections)
- [Community 133](Community_133.md) (10 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/HARDWARE_SOURCES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/HYPOTHESES_ST.md`
- `docs/IMPLEMENTED.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/audio/Audio.hpp`
- `src/core/BitmapView.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.cpp`
- `src/core/FalconTrace.hpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/core/MmuGlue.hpp`
- `src/core/Shifter.hpp`

## Audit Trail

- EXTRACTED: 674 (62%)
- INFERRED: 408 (38%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*