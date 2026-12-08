# Community 321

> 27 nodes

## Key Concepts

- **.wrPsg()** (10 connections) — `src/core/Bus.hpp`
- **.ioAccessWidth()** (10 connections) — `src/core/Bus.hpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **Divergences NeoST ↔ MAME — plan mémoire, bus errors, DMA, SCC** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **MFP 68901, RTC RP5C15, YM2149 — survol** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **.rdMfp()** (7 connections) — `src/core/Bus.hpp`
- **Docs à corriger** (7 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.wrMfp()** (6 connections) — `src/core/Bus.hpp`
- **.rdStePads()** (5 connections) — `src/core/Bus.hpp`
- **.wrStePads()** (5 connections) — `src/core/Bus.hpp`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Bus errors et décodage IO** (5 connections) — `docs/MAME_DIVERGENCES.md`
- **.checkPendingInterrupts()** (4 connections) — `src/io/Mfp.hpp`
- **Faux positifs** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.addMfpWaitCycles()** (3 connections) — `src/core/Cpu68k.hpp`
- **docs/HATARI_DIVERGENCES.md** (3 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Socle matériel (2026-12-04)** (3 connections) — `docs/FALCON_BRINGUP.md`
- **Refermés** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **Commentaires code (signalés au passage)** (2 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **DEV.md** (2 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **CHANGELOG.md** (1 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **docs/CYCLE_ACCURACY.md** (1 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **TODO.md** (1 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 2 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (10 shared connections)
- [Community 293](Community_293.md) (5 shared connections)
- [Community 88](Community_88.md) (5 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 27](Community_27.md) (4 shared connections)
- [Community 28](Community_28.md) (4 shared connections)
- [Community 8](Community_8.md) (4 shared connections)
- [Community 116](Community_116.md) (3 shared connections)
- [Community 230](Community_230.md) (3 shared connections)
- [Community 37](Community_37.md) (3 shared connections)
- [Community 18](Community_18.md) (2 shared connections)
- [Community 13](Community_13.md) (2 shared connections)

## Source Files

- `docs/FALCON_BRINGUP.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 36 (41%)
- INFERRED: 52 (59%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*