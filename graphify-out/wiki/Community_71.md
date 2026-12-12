# Community 71

> 90 nodes

## Key Concepts

- **Blitter** (64 connections) — `src/core/Blitter.hpp`
- **Rig** (22 connections) — `tests/blitter_rmw_logic.cpp`
- **.Rig()** (14 connections) — `tests/blitter_rmw_logic.cpp`
- **MegaSteRig** (12 connections) — `tests/blitter_rmw_logic.cpp`
- **.MegaSteRig()** (12 connections) — `tests/blitter_rmw_logic.cpp`
- **.readWord()** (9 connections) — `src/core/Blitter.hpp`
- **.write8()** (9 connections) — `src/core/Blitter.hpp`
- **.writeWord()** (9 connections) — `src/core/Blitter.hpp`
- **.controlWritten()** (8 connections) — `src/core/Blitter.hpp`
- **Écarts voulus — ne pas réaligner** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.write16()** (7 connections) — `src/core/Blitter.hpp`
- **.write32()** (7 connections) — `src/core/Blitter.hpp`
- **.copyToOperand()** (7 connections) — `tests/blitter_rmw_logic.cpp`
- **12. CPU 68000 et intégration — `Cpu68k.cpp`, `extern/moira` ↔ `cpu/newcpu.c`, `gencpu.c`, `hatari-glue.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.writeRegisters()** (6 connections) — `src/core/Blitter.hpp`
- **.setScheduler()** (6 connections) — `src/core/Cpu68k.hpp`
- **.configureCopy()** (6 connections) — `tests/blitter_rmw_logic.cpp`
- **regWriteMask()** (6 connections) — `src/core/Blitter.cpp`
- **8. Blitter — `Blitter.cpp` ↔ `blitter.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.read8()** (5 connections) — `src/core/Blitter.hpp`
- **blitWordFault()** (5 connections) — `src/core/Blitter.cpp`
- **Bus** (4 connections) — `src/core/Blitter.hpp`
- **.setScheduler()** (4 connections) — `src/core/Blitter.hpp`
- **.falconBusControl()** (4 connections) — `src/core/Bus.hpp`
- **.accessCycles()** (3 connections) — `src/core/Blitter.hpp`
- *... and 65 more nodes in this community*

## Relationships

- [Community 499](Community_499.md) (26 shared connections)
- [Community 475](Community_475.md) (17 shared connections)
- [Community 230](Community_230.md) (8 shared connections)
- [Community 27](Community_27.md) (8 shared connections)
- [Community 467](Community_467.md) (6 shared connections)
- [Community 41](Community_41.md) (4 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 25](Community_25.md) (3 shared connections)
- [Community 557](Community_557.md) (2 shared connections)
- [Community 292](Community_292.md) (2 shared connections)
- [Community 51](Community_51.md) (2 shared connections)
- [Community 88](Community_88.md) (2 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `tests/blitter_rmw_logic.cpp`

## Audit Trail

- EXTRACTED: 141 (65%)
- INFERRED: 77 (35%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*