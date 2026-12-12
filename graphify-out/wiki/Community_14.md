# Community 14

> 225 nodes

## Key Concepts

- **Bus** (330 connections) — `src/core/Bus.hpp`
- **.write8()** (19 connections) — `src/core/Shifter.hpp`
- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **.mmioRead8()** (13 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **.syncIrq()** (11 connections) — `src/io/TtScsi.hpp`
- **CartDevice** (10 connections) — `src/core/CartDevice.hpp`
- **.ioAccessWidth()** (10 connections) — `src/core/Bus.hpp`
- **.megaSteCacheFlushIfEnabled()** (10 connections) — `src/core/Bus.hpp`
- **.mmioSlotFor()** (9 connections) — `src/core/Bus.hpp`
- **.ttVideoMode()** (9 connections) — `src/core/Bus.hpp`
- **.aciaOddByteIsChipCycle()** (8 connections) — `src/core/Bus.hpp`
- **.setTtGpipLine()** (8 connections) — `src/io/Mfp.hpp`
- **MmuGlue** (7 connections) — `src/core/MmuGlue.hpp`
- **MmioSlot** (7 connections) — `src/core/Bus.hpp`
- **FalconMonitor** (7 connections) — `src/core/Bus.hpp`
- **.write()** (7 connections) — `src/io/TtScsi.hpp`
- **IoBlock** (6 connections) — `src/core/Bus.hpp`
- **.rdDsp()** (6 connections) — `src/core/Bus.hpp`
- **.steVpaVoidWait()** (6 connections) — `src/core/Bus.hpp`
- **.renderTtLine()** (6 connections) — `src/core/Shifter.hpp`
- **.read()** (6 connections) — `src/io/TtScsi.hpp`
- **.addCartDevice()** (6 connections) — `src/core/Bus.hpp`
- **Bus::mmioRanges()** (6 connections) — `src/core/Bus.cpp`
- *... and 200 more nodes in this community*

## Relationships

- [Community 41](Community_41.md) (104 shared connections)
- [Community 557](Community_557.md) (20 shared connections)
- [Community 142](Community_142.md) (20 shared connections)
- [Community 19](Community_19.md) (18 shared connections)
- [Community 27](Community_27.md) (15 shared connections)
- [Community 230](Community_230.md) (14 shared connections)
- [Community 5](Community_5.md) (10 shared connections)
- [Community 325](Community_325.md) (9 shared connections)
- [Community 10](Community_10.md) (6 shared connections)
- [Community 12](Community_12.md) (6 shared connections)
- [Community 272](Community_272.md) (6 shared connections)
- [Community 124](Community_124.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `src/core/BitmapView.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/CartDevice.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/core/MmuGlue.hpp`
- `src/core/Shifter.hpp`
- `src/io/Dsp56001.hpp`
- `src/io/GemdosHd.cpp`
- `src/io/Mfp.hpp`
- `src/io/TtRtc.cpp`
- `src/io/TtScsi.hpp`

## Audit Trail

- EXTRACTED: 463 (71%)
- INFERRED: 193 (29%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*