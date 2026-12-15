# Community 187

> 42 nodes

## Key Concepts

- **.reconfigure()** (52 connections) — `src/core/Machine.hpp`
- **testFalconNvram()** (19 connections) — `tests/falcon_nvram_logic.cpp`
- **parseRamBytes()** (17 connections) — `src/core/MachineType.hpp`
- **FalconCpu** (16 connections) — `src/core/MachineType.hpp`
- **.resetFalconIo()** (10 connections) — `src/core/Bus.hpp`
- **machineSummary()** (10 connections) — `src/gui/MachineSummary.hpp`
- **size_t** (10 connections)
- **readTosInfo()** (9 connections) — `src/core/TosChoice.cpp`
- **App::hardwareOptionsApply()** (8 connections) — `src/gui/App.cpp`
- **parseFalconCpu()** (8 connections) — `src/core/MachineType.hpp`
- **falconCpuIs040()** (7 connections) — `src/core/MachineType.hpp`
- **tosHeaderIsEmuTos()** (7 connections) — `src/core/MachineType.hpp`
- **tosHeaderVersion()** (6 connections) — `src/core/MachineType.hpp`
- **string** (6 connections)
- **.setFalconCpu()** (5 connections) — `src/core/Cpu68k.hpp`
- **.setFpu68881()** (5 connections) — `src/core/Cpu68k.hpp`
- **.falcon040()** (5 connections) — `src/core/Bus.hpp`
- **.setFpuPresent()** (5 connections) — `src/core/Bus.hpp`
- **.falconCpuConfig_()** (5 connections) — `src/core/Machine.hpp`
- **machineHasCrossbar()** (5 connections) — `src/core/MachineType.hpp`
- **machineHasDsp()** (5 connections) — `src/core/MachineType.hpp`
- **parseRamBytesOrZero()** (5 connections) — `src/core/MachineType.hpp`
- **ramDisplayName()** (5 connections) — `src/core/MachineType.hpp`
- **.claimsCrossbar()** (4 connections) — `src/core/Bus.hpp`
- **.wrFalconNvram()** (4 connections) — `src/core/Bus.hpp`
- *... and 17 more nodes in this community*

## Relationships

- [Community 28](Community_28.md) (16 shared connections)
- [Community 573](Community_573.md) (13 shared connections)
- [Community 49](Community_49.md) (13 shared connections)
- [Community 27](Community_27.md) (13 shared connections)
- [Community 14](Community_14.md) (12 shared connections)
- [Community 10](Community_10.md) (8 shared connections)
- [Community 474](Community_474.md) (8 shared connections)
- [Community 116](Community_116.md) (7 shared connections)
- [Community 541](Community_541.md) (6 shared connections)
- [Community 472](Community_472.md) (5 shared connections)
- [Community 7](Community_7.md) (4 shared connections)
- [Community 9](Community_9.md) (4 shared connections)

## Source Files

- `src/core/Bus.hpp`
- `src/core/Cpu68k.cpp`
- `src/core/Cpu68k.hpp`
- `src/core/Crossbar.hpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/core/TosChoice.cpp`
- `src/gui/App.cpp`
- `src/gui/App.hpp`
- `src/gui/MachineSummary.hpp`
- `src/io/FalconNvram.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`
- `tests/falcon_nvram_logic.cpp`

## Audit Trail

- EXTRACTED: 94 (42%)
- INFERRED: 131 (58%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*