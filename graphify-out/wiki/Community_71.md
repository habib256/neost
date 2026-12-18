# Community 71

> 121 nodes

## Key Concepts

- **Blitter** (57 connections) — `src/core/Blitter.hpp`
- **Audit Hatari, passes 1 à 4 : l'inventaire et ses premiers correctifs (2026-06-15)** (23 connections) — `CHANGELOG.md`
- **Rig** (22 connections) — `tests/blitter_rmw_logic.cpp`
- **.addBusWaitCycles()** (15 connections) — `src/core/Cpu68k.hpp`
- **.reset()** (14 connections) — `src/core/Blitter.hpp`
- **.Rig()** (14 connections) — `tests/blitter_rmw_logic.cpp`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **Cartographie Hatari ↔ NeoST — audit de correspondance** (13 connections) — `docs/HATARI_MAPPING.md`
- **MegaSteRig** (12 connections) — `tests/blitter_rmw_logic.cpp`
- **.onSlice()** (11 connections) — `src/core/Blitter.hpp`
- **.write8()** (10 connections) — `src/core/Blitter.hpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (10 connections) — `CHANGELOG.md`
- **8. Blitter (blitter.c)** (10 connections) — `docs/HATARI_MAPPING.md`
- **.readWord()** (9 connections) — `src/core/Blitter.hpp`
- **.writeWord()** (9 connections) — `src/core/Blitter.hpp`
- **.rebaseQuantumAndSync()** (9 connections) — `src/core/Cpu68k.hpp`
- **Blitter::start()** (9 connections) — `src/core/Blitter.cpp`
- **.inRun()** (9 connections) — `src/core/Cpu68k.hpp`
- **10. GEMDOS HD / cartouche / RTC / SCU / joysticks (gemdos.c, cart.c, rtc.c, scu_vme.c, joy.c)** (9 connections) — `docs/HATARI_MAPPING.md`
- **.controlWritten()** (8 connections) — `src/core/Blitter.hpp`
- **.noteCpuBusAccess()** (8 connections) — `src/core/Blitter.hpp`
- **.write16()** (8 connections) — `src/core/Blitter.hpp`
- **.write32()** (8 connections) — `src/core/Blitter.hpp`
- *... and 96 more nodes in this community*

## Relationships

- [Community 319](Community_319.md) (21 shared connections)
- [Community 27](Community_27.md) (17 shared connections)
- [Community 20](Community_20.md) (15 shared connections)
- [Community 6](Community_6.md) (14 shared connections)
- [Community 95](Community_95.md) (14 shared connections)
- [Community 130](Community_130.md) (7 shared connections)
- [Community 314](Community_314.md) (7 shared connections)
- [Community 419](Community_419.md) (7 shared connections)
- [Community 292](Community_292.md) (6 shared connections)
- [Community 233](Community_233.md) (6 shared connections)
- [Community 592](Community_592.md) (6 shared connections)
- [Community 405](Community_405.md) (5 shared connections)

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
- `src/core/Cpu68k.cpp`
- `src/core/Cpu68k.hpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/io/Fdc.cpp`
- `src/io/GemdosHd.hpp`
- `src/io/Mfp.hpp`
- `tests/blitter_rmw_logic.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 187 (47%)
- INFERRED: 210 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*