# Community 71

> 84 nodes

## Key Concepts

- **Blitter** (65 connections) — `src/core/Blitter.hpp`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **8. Blitter (blitter.c)** (11 connections) — `docs/HATARI_MAPPING.md`
- **.write8()** (10 connections) — `src/core/Blitter.hpp`
- **.wrPsg()** (10 connections) — `src/core/Bus.hpp`
- **.readWord()** (9 connections) — `src/core/Blitter.hpp`
- **.writeWord()** (9 connections) — `src/core/Blitter.hpp`
- **.rebaseQuantumAndSync()** (9 connections) — `src/core/Cpu68k.hpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.controlWritten()** (8 connections) — `src/core/Blitter.hpp`
- **.noteCpuBusAccess()** (8 connections) — `src/core/Blitter.hpp`
- **.write16()** (8 connections) — `src/core/Blitter.hpp`
- **.write32()** (8 connections) — `src/core/Blitter.hpp`
- **Blitter::onSlice()** (8 connections) — `src/core/Blitter.cpp`
- **Écarts voulus — ne pas réaligner** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.copyToOperand()** (7 connections) — `tests/blitter_rmw_logic.cpp`
- **serialLoopbackSelfTest()** (7 connections) — `src/headless/main_headless.cpp`
- **12. CPU 68000 et intégration — `Cpu68k.cpp`, `extern/moira` ↔ `cpu/newcpu.c`, `gencpu.c`, `hatari-glue.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.runSlice()** (6 connections) — `src/core/Blitter.hpp`
- **.writeRegisters()** (6 connections) — `src/core/Blitter.hpp`
- **.configureCopy()** (6 connections) — `tests/blitter_rmw_logic.cpp`
- **regWriteMask()** (6 connections) — `src/core/Blitter.cpp`
- **8. Blitter — `Blitter.cpp` ↔ `blitter.c`** (6 connections) — `docs/HATARI_DIVERGENCES.md`
- **.read8()** (5 connections) — `src/core/Blitter.hpp`
- *... and 59 more nodes in this community*

## Relationships

- [Community 475](Community_475.md) (22 shared connections)
- [Community 6](Community_6.md) (15 shared connections)
- [Community 14](Community_14.md) (10 shared connections)
- [Community 27](Community_27.md) (9 shared connections)
- [Community 37](Community_37.md) (9 shared connections)
- [Community 9](Community_9.md) (9 shared connections)
- [Community 467](Community_467.md) (7 shared connections)
- [Community 594](Community_594.md) (6 shared connections)
- [Community 88](Community_88.md) (5 shared connections)
- [Community 292](Community_292.md) (3 shared connections)
- [Community 28](Community_28.md) (3 shared connections)
- [Community 214](Community_214.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/HYPOTHESES_ST.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.hpp`
- `src/headless/main_headless.cpp`
- `tests/blitter_rmw_logic.cpp`

## Audit Trail

- EXTRACTED: 133 (52%)
- INFERRED: 121 (48%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*