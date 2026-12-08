# Community 321

> 31 nodes

## Key Concepts

- **.wrPsg()** (10 connections) — `src/core/Bus.hpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **Divergences NeoST ↔ MAME — plan mémoire, bus errors, DMA, SCC** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **MFP 68901, RTC RP5C15, YM2149 — survol** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **.rdMfp()** (7 connections) — `src/core/Bus.hpp`
- **.triggerBusError()** (7 connections) — `src/core/Cpu68k.hpp`
- **Docs à corriger** (7 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **12. CPU 68000 et intégration — `Cpu68k.cpp`, `extern/moira` ↔ `cpu/newcpu.c`, `gencpu.c`, `hatari-glue.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.wrMfp()** (6 connections) — `src/core/Bus.hpp`
- **.rdStePads()** (5 connections) — `src/core/Bus.hpp`
- **.wrStePads()** (5 connections) — `src/core/Bus.hpp`
- **Bus errors et décodage IO** (5 connections) — `docs/MAME_DIVERGENCES.md`
- **Faux positifs** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.addMfpWaitCycles()** (3 connections) — `src/core/Cpu68k.hpp`
- **Audit de cartographie Hatari ↔ NeoST — tables du 2026-07-08 (archive)** (3 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **docs/HATARI_DIVERGENCES.md** (3 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Socle matériel (2026-12-04)** (3 connections) — `docs/FALCON_BRINGUP.md`
- **Refermés** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **Commentaires code (signalés au passage)** (2 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **DEV.md** (2 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Refermés** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Verrous du cœur : verdicts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **CHANGELOG.md** (1 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **docs/CYCLE_ACCURACY.md** (1 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **TODO.md** (1 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- *... and 6 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (7 shared connections)
- [Community 27](Community_27.md) (7 shared connections)
- [Community 553](Community_553.md) (5 shared connections)
- [Community 8](Community_8.md) (4 shared connections)
- [Community 88](Community_88.md) (4 shared connections)
- [Community 6](Community_6.md) (4 shared connections)
- [Community 28](Community_28.md) (3 shared connections)
- [Community 18](Community_18.md) (2 shared connections)
- [Community 230](Community_230.md) (2 shared connections)
- [Community 154](Community_154.md) (2 shared connections)
- [Community 232](Community_232.md) (2 shared connections)
- [Community 587](Community_587.md) (2 shared connections)

## Source Files

- `docs/FALCON_BRINGUP.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`

## Audit Trail

- EXTRACTED: 43 (49%)
- INFERRED: 44 (51%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*