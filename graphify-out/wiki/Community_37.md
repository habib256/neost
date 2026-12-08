# Community 37

> 100 nodes

## Key Concepts

- **Blitter** (65 connections) — `src/core/Blitter.hpp`
- **.reset()** (14 connections) — `src/core/Blitter.hpp`
- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **Cartographie Hatari ↔ NeoST — audit de correspondance** (13 connections) — `docs/HATARI_MAPPING.md`
- **.onSlice()** (11 connections) — `src/core/Blitter.hpp`
- **8. Blitter (blitter.c)** (11 connections) — `docs/HATARI_MAPPING.md`
- **.write8()** (10 connections) — `src/core/Blitter.hpp`
- **.setBlitterLine()** (10 connections) — `src/io/Mfp.hpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (10 connections) — `CHANGELOG.md`
- **.readWord()** (9 connections) — `src/core/Blitter.hpp`
- **.writeWord()** (9 connections) — `src/core/Blitter.hpp`
- **.rebaseQuantumAndSync()** (9 connections) — `src/core/Cpu68k.hpp`
- **Blitter::start()** (9 connections) — `src/core/Blitter.cpp`
- **.inRun()** (9 connections) — `src/core/Cpu68k.hpp`
- **Machine::syncDsp()** (9 connections) — `src/core/Machine.cpp`
- **.controlWritten()** (8 connections) — `src/core/Blitter.hpp`
- **.noteCpuBusAccess()** (8 connections) — `src/core/Blitter.hpp`
- **.write16()** (8 connections) — `src/core/Blitter.hpp`
- **.write32()** (8 connections) — `src/core/Blitter.hpp`
- **Blitter::onSlice()** (8 connections) — `src/core/Blitter.cpp`
- **Écarts voulus — ne pas réaligner** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.copyToOperand()** (7 connections) — `tests/blitter_rmw_logic.cpp`
- **.serialize()** (7 connections) — `src/core/Blitter.hpp`
- *... and 75 more nodes in this community*

## Relationships

- [Community 293](Community_293.md) (24 shared connections)
- [Community 6](Community_6.md) (23 shared connections)
- [Community 627](Community_627.md) (20 shared connections)
- [Community 27](Community_27.md) (11 shared connections)
- [Community 10](Community_10.md) (8 shared connections)
- [Community 438](Community_438.md) (6 shared connections)
- [Community 61](Community_61.md) (6 shared connections)
- [Community 230](Community_230.md) (6 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 442](Community_442.md) (4 shared connections)
- [Community 464](Community_464.md) (4 shared connections)
- [Community 130](Community_130.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.cpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.cpp`
- `src/core/Scheduler.hpp`
- `src/headless/main_headless.cpp`
- `src/io/Mfp.hpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 162 (47%)
- INFERRED: 181 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*