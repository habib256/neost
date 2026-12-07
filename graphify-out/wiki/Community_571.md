# Community 571

> 54 nodes

## Key Concepts

- **machineIsSte()** (26 connections) — `src/core/MachineType.hpp`
- **.write8()** (19 connections) — `src/core/Shifter.hpp`
- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **DEV.md — Guide développeur NeoST** (14 connections) — `DEV.md`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **.ttVideoMode()** (9 connections) — `src/core/Bus.hpp`
- **.mmioSlotFor()** (8 connections) — `src/core/Bus.hpp`
- **.setTtGpipLine()** (8 connections) — `src/io/Mfp.hpp`
- **Architecture** (8 connections) — `DEV.md`
- **MmuGlue** (7 connections) — `src/core/MmuGlue.hpp`
- **MmioSlot** (7 connections) — `src/core/Bus.hpp`
- **.write()** (7 connections) — `src/io/TtScsi.hpp`
- **.mmioTableDisjoint()** (6 connections) — `src/core/Bus.hpp`
- **.steVpaVoidWait()** (6 connections) — `src/core/Bus.hpp`
- **.renderTtLine()** (6 connections) — `src/core/Shifter.hpp`
- **.read()** (6 connections) — `src/io/TtScsi.hpp`
- **.syncTtPaletteToSt()** (5 connections) — `src/core/Bus.hpp`
- **.wrShifter()** (5 connections) — `src/core/Bus.hpp`
- **.resetGlue()** (5 connections) — `src/core/Shifter.hpp`
- **Bus::buildIoFault()** (5 connections) — `src/core/Bus.cpp`
- **Bus::mmioTableSize()** (5 connections) — `src/core/Bus.cpp`
- **Bus::resetTtIo()** (5 connections) — `src/core/Bus.cpp`
- *... and 29 more nodes in this community*

## Relationships

- [Community 402](Community_402.md) (25 shared connections)
- [Community 14](Community_14.md) (23 shared connections)
- [Community 5](Community_5.md) (9 shared connections)
- [Community 6](Community_6.md) (8 shared connections)
- [Community 27](Community_27.md) (7 shared connections)
- [Community 359](Community_359.md) (6 shared connections)
- [Community 172](Community_172.md) (6 shared connections)
- [Community 124](Community_124.md) (5 shared connections)
- [Community 138](Community_138.md) (5 shared connections)
- [Community 161](Community_161.md) (5 shared connections)
- [Community 18](Community_18.md) (4 shared connections)
- [Community 41](Community_41.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `src/core/BitmapView.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/MachineType.hpp`
- `src/core/MmuGlue.hpp`
- `src/core/Shifter.hpp`
- `src/core/VideoGlue.cpp`
- `src/io/Mfp.hpp`
- `src/io/TtRtc.cpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 105 (45%)
- INFERRED: 130 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*