# Community 244

> 145 nodes

## Key Concepts

- **Blitter** (57 connections) — `src/core/Blitter.hpp`
- **Rig** (22 connections) — `tests/blitter_rmw_logic.cpp`
- **Divergences NeoST ↔ Hatari — inventaire par sous-système** (21 connections) — `docs/HATARI_DIVERGENCES.md`
- **.reset()** (15 connections) — `src/core/Blitter.hpp`
- **.noteCpuBusAccess()** (14 connections) — `src/core/Blitter.hpp`
- **.Rig()** (14 connections) — `tests/blitter_rmw_logic.cpp`
- **Blitter — refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **MegaSteRig** (12 connections) — `tests/blitter_rmw_logic.cpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (12 connections) — `docs/archive/CHANGELOG_0.6.md`
- **8. Blitter — `Blitter.cpp` ↔ `blitter.c`** (12 connections) — `docs/HATARI_MAPPING.md`
- **.onSlice()** (11 connections) — `src/core/Blitter.hpp`
- **.setBlitterLine()** (11 connections) — `src/io/Mfp.hpp`
- **Arbitrage du Falcon et mesures de bus** (11 connections) — `docs/BUS_FALCON_MESURES.md`
- **.readWord()** (10 connections) — `src/core/Blitter.hpp`
- **.write8()** (10 connections) — `src/core/Blitter.hpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.accessCycles()** (9 connections) — `src/core/Blitter.hpp`
- **.writeWord()** (9 connections) — `src/core/Blitter.hpp`
- **.rebaseQuantumAndSync()** (9 connections) — `src/core/Cpu68k.hpp`
- **Blitter::onSlice()** (9 connections) — `src/core/Blitter.cpp`
- **.inRun()** (9 connections) — `src/core/Cpu68k.hpp`
- **.controlWritten()** (8 connections) — `src/core/Blitter.hpp`
- **.write16()** (8 connections) — `src/core/Blitter.hpp`
- **.write32()** (8 connections) — `src/core/Blitter.hpp`
- *... and 120 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (29 shared connections)
- [Community 899](Community_899.md) (25 shared connections)
- [Community 20](Community_20.md) (11 shared connections)
- [Community 52](Community_52.md) (11 shared connections)
- [Community 27](Community_27.md) (10 shared connections)
- [Community 505](Community_505.md) (6 shared connections)
- [Community 718](Community_718.md) (5 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 193](Community_193.md) (5 shared connections)
- [Community 292](Community_292.md) (4 shared connections)
- [Community 272](Community_272.md) (4 shared connections)
- [Community 3](Community_3.md) (4 shared connections)

## Source Files

- `docs/BUS_FALCON_MESURES.md`
- `docs/EXTENSIONS.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/HATARI_MEGASTE_AUDIT.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/CHANGELOG_0.5_et_avant.md`
- `docs/archive/CHANGELOG_0.6.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `docs/archive/LIBRETRO_MESURES_2026-12.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Scheduler.hpp`
- `src/headless/main_headless.cpp`
- `src/io/Mfp.hpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 218 (52%)
- INFERRED: 200 (48%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*