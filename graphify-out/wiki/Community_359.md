# Community 359

> 41 nodes

## Key Concepts

- **.getClock()** (30 connections) — `extern/moira/Moira/Moira.h`
- **Machine::wireCrossbar()** (23 connections) — `src/core/Machine.cpp`
- **PsgAdcTap** (21 connections) — `src/core/PsgAdcTap.hpp`
- **.sync()** (16 connections) — `src/core/Cpu68k.cpp`
- **.syncElapsed()** (11 connections) — `src/core/Cpu68k.cpp`
- **.setClock()** (9 connections) — `src/core/Crossbar.hpp`
- **Machine::syncDsp()** (9 connections) — `src/core/Machine.cpp`
- **.alignRamBus()** (8 connections) — `src/core/Cpu68k.cpp`
- **.selectMachineModel()** (8 connections) — `src/core/Cpu68k.cpp`
- **.willInterrupt()** (8 connections) — `src/core/Cpu68k.cpp`
- **falconCpuIs040()** (7 connections) — `src/core/MachineType.hpp`
- **.setUnitsPerSecond()** (6 connections) — `src/core/Crossbar.hpp`
- **.dspCycleAt()** (6 connections) — `src/core/Machine.hpp`
- **.write()** (6 connections) — `src/core/PsgAdcTap.hpp`
- **3. Les optimisations, et ce qu'elles paient** (6 connections) — `docs/PERFORMANCE.md`
- **.falcon040()** (5 connections) — `src/core/Bus.hpp`
- **.falconCpuConfig_()** (5 connections) — `src/core/Machine.hpp`
- **.dfbBridgeWait()** (5 connections) — `src/core/Cpu68k.cpp`
- **.syncWithBlitter()** (5 connections) — `src/core/Cpu68k.cpp`
- **.advance()** (5 connections) — `src/core/PsgAdcTap.hpp`
- **Rattrapage du DSP : ce qui coûtait, ce qui a été allégé (2026-12-10)** (5 connections) — `docs/PERFORMANCE.md`
- **.setSndintLevel()** (4 connections) — `src/io/Mfp.hpp`
- **.dfbMotherboardClocks()** (4 connections) — `src/core/Cpu68k.cpp`
- **.stepOf()** (4 connections) — `src/core/PsgAdcTap.hpp`
- **.adcSamplesPsg()** (3 connections) — `src/core/Crossbar.hpp`
- *... and 16 more nodes in this community*

## Relationships

- [Community 4](Community_4.md) (24 shared connections)
- [Community 27](Community_27.md) (12 shared connections)
- [Community 133](Community_133.md) (11 shared connections)
- [Community 189](Community_189.md) (8 shared connections)
- [Community 14](Community_14.md) (7 shared connections)
- [Community 10](Community_10.md) (5 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 292](Community_292.md) (4 shared connections)
- [Community 51](Community_51.md) (4 shared connections)
- [Community 298](Community_298.md) (4 shared connections)
- [Community 71](Community_71.md) (4 shared connections)
- [Community 28](Community_28.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/PERFORMANCE.md`
- `extern/moira/Moira/Moira.h`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.cpp`
- `src/core/Crossbar.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/core/PsgAdcTap.hpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 89 (48%)
- INFERRED: 97 (52%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*