# Community 14

> 200 nodes

## Key Concepts

- **Bus** (333 connections) — `src/core/Bus.hpp`
- **.write8()** (20 connections) — `src/core/Shifter.hpp`
- **.mmioWrite8()** (16 connections) — `src/core/Bus.hpp`
- **.mmioTable()** (12 connections) — `src/core/Bus.hpp`
- **CartDevice** (10 connections) — `src/core/CartDevice.hpp`
- **.megaSteCacheFlushIfEnabled()** (10 connections) — `src/core/Bus.hpp`
- **.mmioSlotFor()** (9 connections) — `src/core/Bus.hpp`
- **.rdDsp()** (9 connections) — `src/core/Bus.hpp`
- **.ttVideoMode()** (9 connections) — `src/core/Bus.hpp`
- **.aciaOddByteIsChipCycle()** (8 connections) — `src/core/Bus.hpp`
- **.wrDsp()** (8 connections) — `src/core/Bus.hpp`
- **MmioSlot** (7 connections) — `src/core/Bus.hpp`
- **FalconMonitor** (7 connections) — `src/core/Bus.hpp`
- **IoBlock** (6 connections) — `src/core/Bus.hpp`
- **.mmioTableDisjoint()** (6 connections) — `src/core/Bus.hpp`
- **.steVpaVoidWait()** (6 connections) — `src/core/Bus.hpp`
- **.wrCrossbar()** (6 connections) — `src/core/Bus.hpp`
- **.wrVidel()** (6 connections) — `src/core/Bus.hpp`
- **.renderTtLine()** (6 connections) — `src/core/Shifter.hpp`
- **.addCartDevice()** (6 connections) — `src/core/Bus.hpp`
- **.megaSteReset()** (6 connections) — `src/core/Bus.hpp`
- **Bus::mmioRanges()** (6 connections) — `src/core/Bus.cpp`
- **.refreshUds()** (6 connections) — `src/core/Bus.hpp`
- **.removeCartDevice()** (6 connections) — `src/core/Bus.hpp`
- **.active()** (6 connections) — `src/core/FalconTrace.hpp`
- *... and 175 more nodes in this community*

## Relationships

- [Community 509](Community_509.md) (101 shared connections)
- [Community 127](Community_127.md) (19 shared connections)
- [Community 10](Community_10.md) (17 shared connections)
- [Community 27](Community_27.md) (16 shared connections)
- [Community 87](Community_87.md) (15 shared connections)
- [Community 54](Community_54.md) (9 shared connections)
- [Community 9](Community_9.md) (8 shared connections)
- [Community 5](Community_5.md) (8 shared connections)
- [Community 402](Community_402.md) (7 shared connections)
- [Community 133](Community_133.md) (7 shared connections)
- [Community 635](Community_635.md) (7 shared connections)
- [Community 594](Community_594.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `src/core/BitmapView.cpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/CartDevice.hpp`
- `src/core/FalconTrace.hpp`
- `src/core/Shifter.hpp`
- `src/io/Dsp56001.hpp`
- `src/io/GemdosHd.cpp`

## Audit Trail

- EXTRACTED: 428 (73%)
- INFERRED: 155 (27%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*