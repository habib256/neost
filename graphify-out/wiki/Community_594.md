# Community 594

> 114 nodes

## Key Concepts

- **main()** (99 connections) — `src/headless/main_headless.cpp`
- **appInit()** (87 connections) — `src/gui/AppInit.cpp`
- **consumeMediaRequests()** (53 connections) — `src/gui/AppLoop.cpp`
- **App::applyConfig()** (43 connections) — `src/gui/App.cpp`
- **.restartLostSession_()** (36 connections) — `src/core/Machine.hpp`
- **applyRequests()** (19 connections) — `src/gui/AppLoop.cpp`
- **string** (18 connections)
- **.setDirectory()** (17 connections) — `src/io/GemdosHd.hpp`
- **machineName()** (17 connections) — `src/core/MachineType.hpp`
- **parseRamBytes()** (17 connections) — `src/core/MachineType.hpp`
- **resolveData()** (16 connections) — `src/gui/App.cpp`
- **.ttRtc()** (15 connections) — `src/core/Bus.hpp`
- **.loadTosImage()** (14 connections) — `src/core/Bus.hpp`
- **.falconNvram()** (14 connections) — `src/core/Bus.hpp`
- **string** (14 connections)
- **.setTtRamSize()** (13 connections) — `src/core/Machine.hpp`
- **App::cdRomApply()** (13 connections) — `src/gui/App.cpp`
- **.falconFastRam()** (13 connections) — `src/core/Bus.hpp`
- **machineHasDmaScsi()** (13 connections) — `src/core/MachineType.hpp`
- **.resolvePath()** (12 connections) — `src/gui/App.hpp`
- **.setColorMonitor()** (12 connections) — `src/io/Mfp.hpp`
- **consumeStorageRequests()** (12 connections) — `src/gui/AppLoop.cpp`
- **.setFalconCpu()** (11 connections) — `src/core/Machine.hpp`
- **.abortParked_()** (10 connections) — `src/core/Machine.hpp`
- **memConfigForBytes()** (10 connections) — `src/core/MachineType.hpp`
- *... and 89 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (56 shared connections)
- [Community 573](Community_573.md) (52 shared connections)
- [Community 54](Community_54.md) (49 shared connections)
- [Community 14](Community_14.md) (27 shared connections)
- [Community 196](Community_196.md) (27 shared connections)
- [Community 79](Community_79.md) (21 shared connections)
- [Community 19](Community_19.md) (20 shared connections)
- [Community 27](Community_27.md) (16 shared connections)
- [Community 9](Community_9.md) (16 shared connections)
- [Community 42](Community_42.md) (16 shared connections)
- [Community 481](Community_481.md) (14 shared connections)
- [Community 1](Community_1.md) (12 shared connections)

## Source Files

- `docs/HYPOTHESES_ST.md`
- `docs/IMPLEMENTED.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/core/Rewind.hpp`
- `src/gui/App.cpp`
- `src/gui/App.hpp`
- `src/gui/AppInit.cpp`
- `src/gui/AppLoop.cpp`
- `src/gui/ConfigWindow.cpp`
- `src/gui/MachineSummary.hpp`
- `src/gui/PrinterWindow.cpp`
- `src/headless/main_headless.cpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.hpp`
- `src/io/Mfp.hpp`
- `src/libretro/neost_libretro.cpp`
- `src/web/main_web.cpp`

## Audit Trail

- EXTRACTED: 324 (38%)
- INFERRED: 527 (62%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*