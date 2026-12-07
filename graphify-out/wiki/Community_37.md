# Community 37

> 127 nodes

## Key Concepts

- **Blitter** (57 connections) — `src/core/Blitter.hpp`
- **FdcRig** (16 connections) — `tests/selftest_logic.cpp`
- **.reset()** (14 connections) — `src/core/Blitter.hpp`
- **.Rig()** (14 connections) — `tests/blitter_rmw_logic.cpp`
- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **BlitRig** (11 connections) — `tests/selftest_logic.cpp`
- **IkbdRig** (11 connections) — `tests/selftest_logic.cpp`
- **.onSlice()** (11 connections) — `src/core/Blitter.hpp`
- **8. Blitter (blitter.c)** (11 connections) — `docs/HATARI_MAPPING.md`
- **.write8()** (10 connections) — `src/core/Blitter.hpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (10 connections) — `CHANGELOG.md`
- **.readWord()** (9 connections) — `src/core/Blitter.hpp`
- **.writeWord()** (9 connections) — `src/core/Blitter.hpp`
- **Blitter::start()** (9 connections) — `src/core/Blitter.cpp`
- **.inRun()** (9 connections) — `src/core/Cpu68k.hpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.controlWritten()** (8 connections) — `src/core/Blitter.hpp`
- **.noteCpuBusAccess()** (8 connections) — `src/core/Blitter.hpp`
- **.write16()** (8 connections) — `src/core/Blitter.hpp`
- **.write32()** (8 connections) — `src/core/Blitter.hpp`
- **Blitter::onSlice()** (8 connections) — `src/core/Blitter.cpp`
- *... and 102 more nodes in this community*

## Relationships

- [Community 359](Community_359.md) (26 shared connections)
- [Community 6](Community_6.md) (24 shared connections)
- [Community 46](Community_46.md) (18 shared connections)
- [Community 27](Community_27.md) (15 shared connections)
- [Community 230](Community_230.md) (14 shared connections)
- [Community 44](Community_44.md) (8 shared connections)
- [Community 13](Community_13.md) (7 shared connections)
- [Community 14](Community_14.md) (6 shared connections)
- [Community 130](Community_130.md) (5 shared connections)
- [Community 82](Community_82.md) (5 shared connections)
- [Community 10](Community_10.md) (4 shared connections)
- [Community 214](Community_214.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CPU_SWAP_GATE.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/headless/main_headless.cpp`
- `src/io/Fdc.hpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 196 (49%)
- INFERRED: 203 (51%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*