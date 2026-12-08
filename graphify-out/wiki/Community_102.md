# Community 102

> 24 nodes

## Key Concepts

- **.wrPsg()** (10 connections) — `src/core/Bus.hpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **Divergences NeoST ↔ MAME — plan mémoire, bus errors, DMA, SCC** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **MFP 68901, RTC RP5C15, YM2149 — survol** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **.rdMfp()** (7 connections) — `src/core/Bus.hpp`
- **Docs à corriger** (7 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.wrMfp()** (6 connections) — `src/core/Bus.hpp`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.rdPsg()** (4 connections) — `src/core/Bus.hpp`
- **.read8()** (4 connections) — `src/core/YM2149.hpp`
- **Faux positifs** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.addMfpWaitCycles()** (3 connections) — `src/core/Cpu68k.hpp`
- **docs/HATARI_DIVERGENCES.md** (3 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Refermés** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **portReadHook_** (2 connections) — `src/core/YM2149.hpp`
- **Commentaires code (signalés au passage)** (2 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **DEV.md** (2 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **CHANGELOG.md** (1 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **docs/CYCLE_ACCURACY.md** (1 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **TODO.md** (1 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Blitter** (1 connections) — `docs/MAME_DIVERGENCES.md`
- **Écarts qu'une source de rang supérieur tranche** (1 connections) — `docs/MAME_DIVERGENCES.md`

## Relationships

- [Community 14](Community_14.md) (10 shared connections)
- [Community 27](Community_27.md) (5 shared connections)
- [Community 28](Community_28.md) (4 shared connections)
- [Community 6](Community_6.md) (4 shared connections)
- [Community 621](Community_621.md) (3 shared connections)
- [Community 18](Community_18.md) (3 shared connections)
- [Community 23](Community_23.md) (2 shared connections)
- [Community 230](Community_230.md) (2 shared connections)
- [Community 44](Community_44.md) (2 shared connections)
- [Community 558](Community_558.md) (2 shared connections)
- [Community 327](Community_327.md) (1 shared connections)
- [Community 653](Community_653.md) (1 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/YM2149.hpp`

## Audit Trail

- EXTRACTED: 34 (49%)
- INFERRED: 35 (51%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*