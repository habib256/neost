# Community 71

> 113 nodes

## Key Concepts

- **Blitter** (57 connections) — `src/core/Blitter.hpp`
- **Rig** (22 connections) — `tests/blitter_rmw_logic.cpp`
- **.addBusWaitCycles()** (15 connections) — `src/core/Cpu68k.hpp`
- **Bus::peripheralReset()** (15 connections) — `src/core/Bus.cpp`
- **.reset()** (14 connections) — `src/core/Blitter.hpp`
- **.Rig()** (14 connections) — `tests/blitter_rmw_logic.cpp`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **MegaSteRig** (12 connections) — `tests/blitter_rmw_logic.cpp`
- **.onSlice()** (11 connections) — `src/core/Blitter.hpp`
- **.write8()** (10 connections) — `src/core/Blitter.hpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (10 connections) — `CHANGELOG.md`
- **8. Blitter (blitter.c)** (10 connections) — `docs/HATARI_MAPPING.md`
- **.readWord()** (9 connections) — `src/core/Blitter.hpp`
- **.writeWord()** (9 connections) — `src/core/Blitter.hpp`
- **.rebaseQuantumAndSync()** (9 connections) — `src/core/Cpu68k.hpp`
- **Blitter::start()** (9 connections) — `src/core/Blitter.cpp`
- **.inRun()** (9 connections) — `src/core/Cpu68k.hpp`
- **.controlWritten()** (8 connections) — `src/core/Blitter.hpp`
- **.noteCpuBusAccess()** (8 connections) — `src/core/Blitter.hpp`
- **.write16()** (8 connections) — `src/core/Blitter.hpp`
- **.write32()** (8 connections) — `src/core/Blitter.hpp`
- **Blitter::onSlice()** (8 connections) — `src/core/Blitter.cpp`
- **Écarts voulus — ne pas réaligner** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 88 more nodes in this community*

## Relationships

- [Community 319](Community_319.md) (21 shared connections)
- [Community 419](Community_419.md) (18 shared connections)
- [Community 27](Community_27.md) (17 shared connections)
- [Community 6](Community_6.md) (16 shared connections)
- [Community 14](Community_14.md) (11 shared connections)
- [Community 20](Community_20.md) (8 shared connections)
- [Community 771](Community_771.md) (5 shared connections)
- [Community 7](Community_7.md) (5 shared connections)
- [Community 314](Community_314.md) (5 shared connections)
- [Community 95](Community_95.md) (5 shared connections)
- [Community 130](Community_130.md) (5 shared connections)
- [Community 292](Community_292.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CPU_SWAP_GATE.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/HYPOTHESES_ST.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.cpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/headless/main_headless.cpp`
- `src/io/Fdc.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 178 (49%)
- INFERRED: 188 (51%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*