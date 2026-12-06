# Community 37

> 108 nodes

## Key Concepts

- **Blitter** (64 connections) — `src/core/Blitter.hpp`
- **Rig** (22 connections) — `tests/blitter_rmw_logic.cpp`
- **.Rig()** (14 connections) — `tests/blitter_rmw_logic.cpp`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **.reset()** (13 connections) — `src/core/Blitter.hpp`
- **MegaSteRig** (12 connections) — `tests/blitter_rmw_logic.cpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **.readWord()** (9 connections) — `src/core/Blitter.hpp`
- **.write8()** (9 connections) — `src/core/Blitter.hpp`
- **.writeWord()** (9 connections) — `src/core/Blitter.hpp`
- **Blitter::start()** (9 connections) — `src/core/Blitter.cpp`
- **.inRun()** (9 connections) — `src/core/Cpu68k.hpp`
- **.setBlitterLine()** (9 connections) — `src/io/Mfp.hpp`
- **.controlWritten()** (8 connections) — `src/core/Blitter.hpp`
- **.noteCpuBusAccess()** (8 connections) — `src/core/Blitter.hpp`
- **Blitter::onSlice()** (8 connections) — `src/core/Blitter.cpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (8 connections) — `CHANGELOG.md`
- **Écarts voulus — ne pas réaligner** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.write16()** (7 connections) — `src/core/Blitter.hpp`
- **.write32()** (7 connections) — `src/core/Blitter.hpp`
- **.copyToOperand()** (7 connections) — `tests/blitter_rmw_logic.cpp`
- **.onSlice()** (6 connections) — `src/core/Blitter.hpp`
- **.runSlice()** (6 connections) — `src/core/Blitter.hpp`
- *... and 83 more nodes in this community*

## Relationships

- [Community 423](Community_423.md) (22 shared connections)
- [Community 27](Community_27.md) (11 shared connections)
- [Community 116](Community_116.md) (9 shared connections)
- [Community 39](Community_39.md) (9 shared connections)
- [Community 230](Community_230.md) (8 shared connections)
- [Community 6](Community_6.md) (8 shared connections)
- [Community 452](Community_452.md) (7 shared connections)
- [Community 41](Community_41.md) (7 shared connections)
- [Community 67](Community_67.md) (5 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 7](Community_7.md) (4 shared connections)
- [Community 142](Community_142.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/IMPLEMENTED.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `tests/blitter_rmw_logic.cpp`

## Audit Trail

- EXTRACTED: 164 (54%)
- INFERRED: 139 (46%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*