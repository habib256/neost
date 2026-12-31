# Community 212

> 41 nodes

## Key Concepts

- **.hardReset()** (58 connections) — `src/core/Machine.hpp`
- **.restartLostSession_()** (40 connections) — `src/core/Machine.hpp`
- **.ttRtc()** (15 connections) — `src/core/Bus.hpp`
- **.setDongle()** (15 connections) — `src/core/Machine.hpp`
- **.falconNvram()** (14 connections) — `src/core/Bus.hpp`
- **.enabled()** (13 connections) — `src/io/Isp1160.hpp`
- **.enabled()** (13 connections) — `src/io/Ne2000.hpp`
- **SessionConfig** (12 connections) — `src/core/Machine.hpp`
- **.sessionConfig()** (10 connections) — `src/core/Machine.hpp`
- **loadRtcFromConfig()** (9 connections) — `src/gui/App.cpp`
- **snapshotRtc()** (9 connections) — `src/gui/App.cpp`
- **drawNetDiskNotice()** (9 connections) — `src/gui/NetDiskNotice.cpp`
- **App::hardwareOptionsApply()** (8 connections) — `src/gui/App.cpp`
- **consumeSerialNetRequests()** (8 connections) — `src/gui/AppLoop.cpp`
- **Mega ST / Mega STE — RTC, SCU, cache, SCC** (8 connections) — `docs/IMPLEMENTED.md`
- **.setTtHdFloppy()** (6 connections) — `src/core/Bus.hpp`
- **.setFpu68881()** (5 connections) — `src/core/Cpu68k.hpp`
- **.setFpuPresent()** (5 connections) — `src/core/Bus.hpp`
- **9. SCC Z85C30 et SCU (Mega STE) — `Scc.cpp`, `Scu.hpp` ↔ `scc.c`, `scu_vme.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.powerOnDsp()** (4 connections) — `src/core/Machine.hpp`
- **.processIack()** (4 connections) — `src/io/Scc.hpp`
- **.clockPhase64()** (4 connections) — `src/io/Mfp.hpp`
- **.reset()** (4 connections) — `src/io/Scu.hpp`
- **Machine** (4 connections)
- **Refermés** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 16 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (23 shared connections)
- [Community 541](Community_541.md) (15 shared connections)
- [Community 14](Community_14.md) (13 shared connections)
- [Community 41](Community_41.md) (11 shared connections)
- [Community 290](Community_290.md) (9 shared connections)
- [Community 292](Community_292.md) (7 shared connections)
- [Community 6](Community_6.md) (7 shared connections)
- [Community 69](Community_69.md) (7 shared connections)
- [Community 9](Community_9.md) (7 shared connections)
- [Community 27](Community_27.md) (6 shared connections)
- [Community 163](Community_163.md) (5 shared connections)
- [Community 67](Community_67.md) (5 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/gui/App.cpp`
- `src/gui/App.hpp`
- `src/gui/AppLoop.cpp`
- `src/gui/NetDiskNotice.cpp`
- `src/io/Fdc.hpp`
- `src/io/Isp1160.hpp`
- `src/io/Mfp.hpp`
- `src/io/Ne2000.hpp`
- `src/io/Scc.hpp`
- `src/io/Scu.hpp`

## Audit Trail

- EXTRACTED: 71 (28%)
- INFERRED: 184 (72%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*