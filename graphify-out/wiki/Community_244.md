# Community 244

> 160 nodes

## Key Concepts

- **Blitter** (57 connections) — `src/core/Blitter.hpp`
- **Blitter.cpp** (33 connections) — `src/core/Blitter.cpp`
- **Audit Hatari, passes 1 à 4 : l'inventaire et ses premiers correctifs (2026-06-15)** (23 connections) — `CHANGELOG.md`
- **Rig** (22 connections) — `tests/blitter_rmw_logic.cpp`
- **Divergences NeoST ↔ Hatari — inventaire par sous-système** (21 connections) — `docs/HATARI_DIVERGENCES.md`
- **.addBusWaitCycles()** (16 connections) — `src/core/Cpu68k.hpp`
- **.Rig()** (14 connections) — `tests/blitter_rmw_logic.cpp`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **Cartographie Hatari ↔ NeoST — audit de correspondance** (13 connections) — `docs/HATARI_MAPPING.md`
- **MegaSteRig** (12 connections) — `tests/blitter_rmw_logic.cpp`
- **.noteCpuBusAccess()** (12 connections) — `src/core/Blitter.hpp`
- **.onSlice()** (11 connections) — `src/core/Blitter.hpp`
- **.setBlitterLine()** (11 connections) — `src/io/Mfp.hpp`
- **.write8()** (10 connections) — `src/core/Blitter.hpp`
- **.wrPsg()** (10 connections) — `src/core/Bus.hpp`
- **Blitter::start()** (10 connections) — `src/core/Blitter.cpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (10 connections) — `CHANGELOG.md`
- **8. Blitter (blitter.c)** (10 connections) — `docs/HATARI_MAPPING.md`
- **.readWord()** (9 connections) — `src/core/Blitter.hpp`
- **.writeWord()** (9 connections) — `src/core/Blitter.hpp`
- **.rebaseQuantumAndSync()** (9 connections) — `src/core/Cpu68k.hpp`
- **Blitter::onSlice()** (9 connections) — `src/core/Blitter.cpp`
- **.inRun()** (9 connections) — `src/core/Cpu68k.hpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 135 more nodes in this community*

## Relationships

- [Community 3](Community_3.md) (29 shared connections)
- [Community 27](Community_27.md) (20 shared connections)
- [Community 6](Community_6.md) (15 shared connections)
- [Community 9](Community_9.md) (13 shared connections)
- [Community 14](Community_14.md) (12 shared connections)
- [Community 899](Community_899.md) (11 shared connections)
- [Community 505](Community_505.md) (11 shared connections)
- [Community 20](Community_20.md) (11 shared connections)
- [Community 756](Community_756.md) (10 shared connections)
- [Community 438](Community_438.md) (7 shared connections)
- [Community 5](Community_5.md) (7 shared connections)
- [Community 13](Community_13.md) (6 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/BUS_FALCON_MESURES.md`
- `docs/CPU_SWAP_GATE.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`
- `src/headless/main_headless.cpp`
- `src/io/Fdc.cpp`
- `src/io/GemdosHd.cpp`
- `src/io/Mfp.hpp`
- `src/io/Scu.hpp`

## Audit Trail

- EXTRACTED: 261 (50%)
- INFERRED: 257 (50%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*