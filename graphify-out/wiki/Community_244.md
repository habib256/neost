# Community 244

> 146 nodes

## Key Concepts

- **Blitter** (64 connections) — `src/core/Blitter.hpp`
- **Rig** (22 connections) — `tests/blitter_rmw_logic.cpp`
- **Divergences NeoST ↔ Hatari — inventaire par sous-système** (21 connections) — `docs/HATARI_DIVERGENCES.md`
- **.addBusWaitCycles()** (16 connections) — `src/core/Cpu68k.hpp`
- **.reset()** (14 connections) — `src/core/Blitter.hpp`
- **.Rig()** (14 connections) — `tests/blitter_rmw_logic.cpp`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **MegaSteRig** (12 connections) — `tests/blitter_rmw_logic.cpp`
- **.noteCpuBusAccess()** (12 connections) — `src/core/Blitter.hpp`
- **.setBlitterLine()** (11 connections) — `src/io/Mfp.hpp`
- **.write8()** (10 connections) — `src/core/Blitter.hpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (10 connections) — `CHANGELOG.md`
- **8. Blitter (blitter.c)** (10 connections) — `docs/HATARI_MAPPING.md`
- **.readWord()** (9 connections) — `src/core/Blitter.hpp`
- **.writeWord()** (9 connections) — `src/core/Blitter.hpp`
- **.rebaseQuantumAndSync()** (9 connections) — `src/core/Cpu68k.hpp`
- **Blitter::onSlice()** (9 connections) — `src/core/Blitter.cpp`
- **.inRun()** (9 connections) — `src/core/Cpu68k.hpp`
- **.controlWritten()** (8 connections) — `src/core/Blitter.hpp`
- **.write16()** (8 connections) — `src/core/Blitter.hpp`
- **.write32()** (8 connections) — `src/core/Blitter.hpp`
- **Écarts voulus — ne pas réaligner** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.copyToOperand()** (7 connections) — `tests/blitter_rmw_logic.cpp`
- *... and 121 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (22 shared connections)
- [Community 757](Community_757.md) (20 shared connections)
- [Community 27](Community_27.md) (17 shared connections)
- [Community 505](Community_505.md) (12 shared connections)
- [Community 756](Community_756.md) (10 shared connections)
- [Community 20](Community_20.md) (9 shared connections)
- [Community 10](Community_10.md) (8 shared connections)
- [Community 899](Community_899.md) (7 shared connections)
- [Community 14](Community_14.md) (6 shared connections)
- [Community 292](Community_292.md) (5 shared connections)
- [Community 130](Community_130.md) (5 shared connections)
- [Community 876](Community_876.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/BUS_FALCON_MESURES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.cpp`
- `src/core/Cpu68k.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`
- `src/headless/main_headless.cpp`
- `src/io/Fdc.cpp`
- `src/io/Mfp.hpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 225 (55%)
- INFERRED: 182 (45%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*