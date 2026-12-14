# Community 71

> 137 nodes

## Key Concepts

- **Blitter** (65 connections) — `src/core/Blitter.hpp`
- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Divergences NeoST ↔ Hatari — inventaire par sous-système** (21 connections) — `docs/HATARI_DIVERGENCES.md`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **8. Blitter (blitter.c)** (11 connections) — `docs/HATARI_MAPPING.md`
- **.write8()** (10 connections) — `src/core/Blitter.hpp`
- **.onSlice()** (9 connections) — `src/core/Blitter.hpp`
- **.readWord()** (9 connections) — `src/core/Blitter.hpp`
- **.writeWord()** (9 connections) — `src/core/Blitter.hpp`
- **.rebaseQuantumAndSync()** (9 connections) — `src/core/Cpu68k.hpp`
- **Blitter::start()** (9 connections) — `src/core/Blitter.cpp`
- **.inRun()** (9 connections) — `src/core/Cpu68k.hpp`
- **.syncTo()** (9 connections) — `src/core/Scheduler.hpp`
- **.controlWritten()** (8 connections) — `src/core/Blitter.hpp`
- **.noteCpuBusAccess()** (8 connections) — `src/core/Blitter.hpp`
- **.write16()** (8 connections) — `src/core/Blitter.hpp`
- **.write32()** (8 connections) — `src/core/Blitter.hpp`
- **Blitter::onSlice()** (8 connections) — `src/core/Blitter.cpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (8 connections) — `CHANGELOG.md`
- **Écarts voulus — ne pas réaligner** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.copyToOperand()** (7 connections) — `tests/blitter_rmw_logic.cpp`
- **12. CPU 68000 et intégration — `Cpu68k.cpp`, `extern/moira` ↔ `cpu/newcpu.c`, `gencpu.c`, `hatari-glue.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.runSlice()** (6 connections) — `src/core/Blitter.hpp`
- **.writeRegisters()** (6 connections) — `src/core/Blitter.hpp`
- *... and 112 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (30 shared connections)
- [Community 24](Community_24.md) (26 shared connections)
- [Community 405](Community_405.md) (24 shared connections)
- [Community 10](Community_10.md) (17 shared connections)
- [Community 9](Community_9.md) (12 shared connections)
- [Community 27](Community_27.md) (7 shared connections)
- [Community 451](Community_451.md) (5 shared connections)
- [Community 76](Community_76.md) (5 shared connections)
- [Community 611](Community_611.md) (4 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 292](Community_292.md) (3 shared connections)
- [Community 13](Community_13.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CPU_SWAP_GATE.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/io/Scu.hpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 231 (61%)
- INFERRED: 146 (39%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*