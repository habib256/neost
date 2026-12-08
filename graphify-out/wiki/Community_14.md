# Community 14

> 258 nodes

## Key Concepts

- **Bus** (304 connections) — `src/core/Bus.hpp`
- **Bus.cpp** (133 connections) — `src/core/Bus.cpp`
- **.reconfigure()** (52 connections) — `src/core/Machine.hpp`
- **.mmuTranslate()** (26 connections) — `src/core/Bus.hpp`
- **machineIsSte()** (26 connections) — `src/core/MachineType.hpp`
- **.videl()** (21 connections) — `src/core/Bus.hpp`
- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.read8()** (16 connections) — `src/core/Shifter.hpp`
- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (12 connections) — `docs/MAME_DIVERGENCES.md`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **.rebuildMmuCache()** (10 connections) — `src/core/Bus.hpp`
- **.resetFalconIo()** (10 connections) — `src/core/Bus.hpp`
- **machineHasBlitter()** (10 connections) — `src/core/MachineType.hpp`
- **.setMegaSteSpeed()** (9 connections) — `src/core/Cpu68k.hpp`
- **.megaSteCacheFlushIfEnabled()** (9 connections) — `src/core/Bus.hpp`
- **.ramCycleMask()** (9 connections) — `src/core/Bus.hpp`
- **.ttVideoMode()** (9 connections) — `src/core/Bus.hpp`
- **.aciaOddByteIsChipCycle()** (8 connections) — `src/core/Bus.hpp`
- **.heatNoteRamCycle()** (8 connections) — `src/core/Bus.hpp`
- **.mmioSlotFor()** (8 connections) — `src/core/Bus.hpp`
- **.setTtGpipLine()** (8 connections) — `src/io/Mfp.hpp`
- **.ramCycleRead16()** (8 connections) — `src/core/Bus.hpp`
- *... and 233 more nodes in this community*

## Relationships

- [Community 23](Community_23.md) (95 shared connections)
- [Community 87](Community_87.md) (45 shared connections)
- [Community 51](Community_51.md) (41 shared connections)
- [Community 27](Community_27.md) (25 shared connections)
- [Community 10](Community_10.md) (21 shared connections)
- [Community 321](Community_321.md) (16 shared connections)
- [Community 224](Community_224.md) (11 shared connections)
- [Community 13](Community_13.md) (11 shared connections)
- [Community 153](Community_153.md) (10 shared connections)
- [Community 12](Community_12.md) (9 shared connections)
- [Community 296](Community_296.md) (9 shared connections)
- [Community 136](Community_136.md) (9 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/BitmapView.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Crossbar.hpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/core/Shifter.hpp`
- `src/core/VideoGlue.cpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.cpp`
- `src/io/Mfp.hpp`
- `src/io/MidiAcia.hpp`
- `src/io/TtRtc.cpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 582 (63%)
- INFERRED: 340 (37%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*