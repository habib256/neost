# Community 244

> 125 nodes

## Key Concepts

- **Blitter** (57 connections) — `src/core/Blitter.hpp`
- **Blitter.cpp** (33 connections) — `src/core/Blitter.cpp`
- **Rig** (22 connections) — `tests/blitter_rmw_logic.cpp`
- **Divergences NeoST ↔ Hatari — inventaire par sous-système** (21 connections) — `docs/HATARI_DIVERGENCES.md`
- **.addBusWaitCycles()** (16 connections) — `src/core/Cpu68k.hpp`
- **.reset()** (15 connections) — `src/core/Blitter.hpp`
- **.noteCpuBusAccess()** (14 connections) — `src/core/Blitter.hpp`
- **.Rig()** (14 connections) — `tests/blitter_rmw_logic.cpp`
- **Blitter — refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **MegaSteRig** (12 connections) — `tests/blitter_rmw_logic.cpp`
- **.billDmaCycles()** (12 connections) — `src/io/Fdc.hpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (12 connections) — `docs/archive/CHANGELOG_0.6.md`
- **8. Blitter — `Blitter.cpp` ↔ `blitter.c`** (12 connections) — `docs/HATARI_MAPPING.md`
- **.onSlice()** (11 connections) — `src/core/Blitter.hpp`
- **.setBlitterLine()** (11 connections) — `src/io/Mfp.hpp`
- **.readWord()** (10 connections) — `src/core/Blitter.hpp`
- **.write8()** (10 connections) — `src/core/Blitter.hpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **Blitter::start()** (10 connections) — `src/core/Blitter.cpp`
- **.accessCycles()** (9 connections) — `src/core/Blitter.hpp`
- **.writeWord()** (9 connections) — `src/core/Blitter.hpp`
- **.rebaseQuantumAndSync()** (9 connections) — `src/core/Cpu68k.hpp`
- **Blitter::onSlice()** (9 connections) — `src/core/Blitter.cpp`
- **.inRun()** (9 connections) — `src/core/Cpu68k.hpp`
- *... and 100 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (19 shared connections)
- [Community 27](Community_27.md) (17 shared connections)
- [Community 899](Community_899.md) (12 shared connections)
- [Community 20](Community_20.md) (9 shared connections)
- [Community 52](Community_52.md) (8 shared connections)
- [Community 14](Community_14.md) (8 shared connections)
- [Community 505](Community_505.md) (7 shared connections)
- [Community 12](Community_12.md) (6 shared connections)
- [Community 752](Community_752.md) (5 shared connections)
- [Community 292](Community_292.md) (4 shared connections)
- [Community 200](Community_200.md) (4 shared connections)
- [Community 38](Community_38.md) (4 shared connections)

## Source Files

- `docs/BUS_FALCON_MESURES.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/HATARI_MEGASTE_AUDIT.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/CHANGELOG_0.5_et_avant.md`
- `docs/archive/CHANGELOG_0.6.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Scheduler.hpp`
- `src/io/Fdc.cpp`
- `src/io/Fdc.hpp`
- `src/io/Mfp.hpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 209 (50%)
- INFERRED: 205 (50%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*