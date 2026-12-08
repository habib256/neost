# Community 37

> 124 nodes

## Key Concepts

- **Blitter** (57 connections) — `src/core/Blitter.hpp`
- **Divergences NeoST ↔ Hatari — inventaire par sous-système** (21 connections) — `docs/HATARI_DIVERGENCES.md`
- **Modèle d'horloge (`Machine::runFrame`)** (18 connections) — `DEV.md`
- **Ce qui est implémenté — par sous-système** (18 connections) — `docs/IMPLEMENTED.md`
- **.Rig()** (14 connections) — `tests/blitter_rmw_logic.cpp`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **.onSlice()** (11 connections) — `src/core/Blitter.hpp`
- **8. Blitter (blitter.c)** (11 connections) — `docs/HATARI_MAPPING.md`
- **.write8()** (10 connections) — `src/core/Blitter.hpp`
- **.wrPsg()** (10 connections) — `src/core/Bus.hpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (10 connections) — `CHANGELOG.md`
- **.readWord()** (9 connections) — `src/core/Blitter.hpp`
- **.writeWord()** (9 connections) — `src/core/Blitter.hpp`
- **.rebaseQuantumAndSync()** (9 connections) — `src/core/Cpu68k.hpp`
- **Blitter::start()** (9 connections) — `src/core/Blitter.cpp`
- **.inRun()** (9 connections) — `src/core/Cpu68k.hpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.controlWritten()** (8 connections) — `src/core/Blitter.hpp`
- **.noteCpuBusAccess()** (8 connections) — `src/core/Blitter.hpp`
- **.write16()** (8 connections) — `src/core/Blitter.hpp`
- **.write32()** (8 connections) — `src/core/Blitter.hpp`
- **Blitter::onSlice()** (8 connections) — `src/core/Blitter.cpp`
- **Écarts voulus — ne pas réaligner** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.copyToOperand()** (7 connections) — `tests/blitter_rmw_logic.cpp`
- *... and 99 more nodes in this community*

## Relationships

- [Community 553](Community_553.md) (26 shared connections)
- [Community 327](Community_327.md) (22 shared connections)
- [Community 248](Community_248.md) (18 shared connections)
- [Community 27](Community_27.md) (15 shared connections)
- [Community 6](Community_6.md) (12 shared connections)
- [Community 230](Community_230.md) (11 shared connections)
- [Community 10](Community_10.md) (9 shared connections)
- [Community 153](Community_153.md) (7 shared connections)
- [Community 154](Community_154.md) (5 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 13](Community_13.md) (5 shared connections)
- [Community 59](Community_59.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/CPU_SWAP_GATE.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `extern/moira/Moira/Moira.h`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 199 (50%)
- INFERRED: 201 (50%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*