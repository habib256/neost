# Community 142

> 33 nodes

## Key Concepts

- **.hardReset()** (54 connections) — `src/core/Machine.hpp`
- **.reconfigure()** (52 connections) — `src/core/Machine.hpp`
- **Machine::Machine()** (25 connections) — `src/core/Machine.cpp`
- **CpuCore** (11 connections) — `src/core/Cpu68k.hpp`
- **Mega ST / Mega STE — RTC, SCU, cache, SCC** (11 connections) — `docs/IMPLEMENTED.md`
- **machineHasBlitter()** (10 connections) — `src/core/MachineType.hpp`
- **.parseCore()** (9 connections) — `src/core/Cpu68k.hpp`
- **machineHasScc()** (9 connections) — `src/core/MachineType.hpp`
- **.coreName()** (6 connections) — `src/core/Cpu68k.hpp`
- **.core()** (6 connections) — `src/core/Cpu68k.hpp`
- **.setCore()** (5 connections) — `src/core/Cpu68k.hpp`
- **machineHasCrossbar()** (5 connections) — `src/core/MachineType.hpp`
- **machineHasDsp()** (5 connections) — `src/core/MachineType.hpp`
- **9. SCC Z85C30 et SCU (Mega STE) — `Scc.cpp`, `Scu.hpp` ↔ `scc.c`, `scu_vme.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **Refermés** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.powerOnDsp()** (4 connections) — `src/core/Machine.hpp`
- **.wireDmaFetchWindow()** (4 connections) — `src/core/Machine.hpp`
- **.reset()** (4 connections) — `src/io/Scu.hpp`
- **machineHasFalconIde()** (4 connections) — `src/core/MachineType.hpp`
- **.powerOnDsp()** (3 connections) — `src/core/Machine.hpp`
- **.processIack()** (3 connections) — `src/io/Scc.hpp`
- **.setTaiDelay()** (3 connections) — `src/core/DmaSound.hpp`
- **.syncState()** (3 connections) — `src/io/Scu.hpp`
- **.installSchedulerCallbacks()** (2 connections) — `src/core/Machine.hpp`
- **.wireCrossbar()** (2 connections) — `src/core/Machine.hpp`
- *... and 8 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (21 shared connections)
- [Community 27](Community_27.md) (14 shared connections)
- [Community 6](Community_6.md) (11 shared connections)
- [Community 136](Community_136.md) (8 shared connections)
- [Community 32](Community_32.md) (7 shared connections)
- [Community 327](Community_327.md) (7 shared connections)
- [Community 14](Community_14.md) (7 shared connections)
- [Community 85](Community_85.md) (7 shared connections)
- [Community 230](Community_230.md) (7 shared connections)
- [Community 41](Community_41.md) (5 shared connections)
- [Community 28](Community_28.md) (5 shared connections)
- [Community 40](Community_40.md) (4 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/MachineType.hpp`
- `src/io/Scc.hpp`
- `src/io/Scu.hpp`

## Audit Trail

- EXTRACTED: 74 (34%)
- INFERRED: 145 (66%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*