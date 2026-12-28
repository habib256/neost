# Community 244

> 104 nodes

## Key Concepts

- **Blitter** (64 connections) — `src/core/Blitter.hpp`
- **Rig** (22 connections) — `tests/blitter_rmw_logic.cpp`
- **.reset()** (14 connections) — `src/core/Blitter.hpp`
- **.Rig()** (14 connections) — `tests/blitter_rmw_logic.cpp`
- **MegaSteRig** (12 connections) — `tests/blitter_rmw_logic.cpp`
- **.noteCpuBusAccess()** (12 connections) — `src/core/Blitter.hpp`
- **.write8()** (10 connections) — `src/core/Blitter.hpp`
- **Blitter::start()** (10 connections) — `src/core/Blitter.cpp`
- **.setBlitterLine()** (10 connections) — `src/io/Mfp.hpp`
- **.readWord()** (9 connections) — `src/core/Blitter.hpp`
- **.writeWord()** (9 connections) — `src/core/Blitter.hpp`
- **Blitter::onSlice()** (9 connections) — `src/core/Blitter.cpp`
- **.accessCycles()** (8 connections) — `src/core/Blitter.hpp`
- **.controlWritten()** (8 connections) — `src/core/Blitter.hpp`
- **.write16()** (8 connections) — `src/core/Blitter.hpp`
- **.write32()** (8 connections) — `src/core/Blitter.hpp`
- **Écarts voulus — ne pas réaligner** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.copyToOperand()** (7 connections) — `tests/blitter_rmw_logic.cpp`
- **.falconBusControl()** (7 connections) — `src/core/Bus.hpp`
- **testBlitterResetRetention()** (7 connections) — `tests/blitter_reset_retention_logic.cpp`
- **.runSlice()** (6 connections) — `src/core/Blitter.hpp`
- **.writeRegisters()** (6 connections) — `src/core/Blitter.hpp`
- **.setScheduler()** (6 connections) — `src/core/Cpu68k.hpp`
- **.configureCopy()** (6 connections) — `tests/blitter_rmw_logic.cpp`
- **regWriteMask()** (6 connections) — `src/core/Blitter.cpp`
- *... and 79 more nodes in this community*

## Relationships

- [Community 778](Community_778.md) (21 shared connections)
- [Community 438](Community_438.md) (15 shared connections)
- [Community 505](Community_505.md) (11 shared connections)
- [Community 48](Community_48.md) (8 shared connections)
- [Community 154](Community_154.md) (7 shared connections)
- [Community 20](Community_20.md) (7 shared connections)
- [Community 899](Community_899.md) (6 shared connections)
- [Community 27](Community_27.md) (6 shared connections)
- [Community 9](Community_9.md) (5 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 10](Community_10.md) (4 shared connections)
- [Community 14](Community_14.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/BUS_FALCON_MESURES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/io/Mfp.hpp`
- `tests/blitter_reset_retention_logic.cpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 163 (57%)
- INFERRED: 122 (43%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*