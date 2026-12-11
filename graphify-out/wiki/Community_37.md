# Community 37

> 89 nodes

## Key Concepts

- **Blitter** (57 connections) — `src/core/Blitter.hpp`
- **Blitter.cpp** (31 connections) — `src/core/Blitter.cpp`
- **.addBusWaitCycles()** (15 connections) — `src/core/Cpu68k.hpp`
- **.reset()** (14 connections) — `src/core/Blitter.hpp`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **.MegaSteRig()** (12 connections) — `tests/blitter_rmw_logic.cpp`
- **.onSlice()** (11 connections) — `src/core/Blitter.hpp`
- **8. Blitter (blitter.c)** (11 connections) — `docs/HATARI_MAPPING.md`
- **.write8()** (10 connections) — `src/core/Blitter.hpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.setBlitterLine()** (10 connections) — `src/io/Mfp.hpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (10 connections) — `CHANGELOG.md`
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
- **.copyToOperand()** (7 connections) — `tests/blitter_rmw_logic.cpp`
- *... and 64 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (16 shared connections)
- [Community 27](Community_27.md) (15 shared connections)
- [Community 460](Community_460.md) (11 shared connections)
- [Community 303](Community_303.md) (9 shared connections)
- [Community 65](Community_65.md) (8 shared connections)
- [Community 230](Community_230.md) (8 shared connections)
- [Community 653](Community_653.md) (7 shared connections)
- [Community 130](Community_130.md) (5 shared connections)
- [Community 18](Community_18.md) (4 shared connections)
- [Community 67](Community_67.md) (4 shared connections)
- [Community 36](Community_36.md) (4 shared connections)
- [Community 243](Community_243.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CPU_SWAP_GATE.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.hpp`
- `src/io/Fdc.cpp`
- `src/io/Mfp.hpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/fdc_force_interrupt_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 147 (46%)
- INFERRED: 176 (54%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*