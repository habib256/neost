# Community 325

> 31 nodes

## Key Concepts

- **.wrPsg()** (10 connections) — `src/core/Bus.hpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **Divergences NeoST ↔ MAME — plan mémoire, bus errors, DMA, SCC** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **MFP 68901, RTC RP5C15, YM2149 — survol** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **.rdMfp()** (7 connections) — `src/core/Bus.hpp`
- **.rdStePads()** (7 connections) — `src/core/Bus.hpp`
- **.triggerBusError()** (7 connections) — `src/core/Cpu68k.hpp`
- **Docs à corriger** (7 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.wrMfp()** (6 connections) — `src/core/Bus.hpp`
- **.wrStePads()** (5 connections) — `src/core/Bus.hpp`
- **Bus errors et décodage IO** (5 connections) — `docs/MAME_DIVERGENCES.md`
- **.rdPsg()** (4 connections) — `src/core/Bus.hpp`
- **.read8()** (4 connections) — `src/core/YM2149.hpp`
- **.checkPendingInterrupts()** (3 connections) — `src/io/Mfp.hpp`
- **docs/HATARI_DIVERGENCES.md** (3 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Faux positifs** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **Refermés** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **.addMfpWaitCycles()** (2 connections) — `src/core/Cpu68k.hpp`
- **portReadHook_** (2 connections) — `src/core/YM2149.hpp`
- **2026-12-10 — Bus errors du TT et du Falcon rejoués, sources de grade A recensées** (2 connections) — `CHANGELOG.md`
- **Commentaires code (signalés au passage)** (2 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **DEV.md** (2 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Sources et usages dans NeoST** (2 connections) — `docs/HARDWARE_SOURCES.md`
- **Refermés** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **CHANGELOG.md** (1 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- *... and 6 more nodes in this community*

## Relationships

- [Community 41](Community_41.md) (10 shared connections)
- [Community 14](Community_14.md) (9 shared connections)
- [Community 27](Community_27.md) (7 shared connections)
- [Community 28](Community_28.md) (5 shared connections)
- [Community 71](Community_71.md) (4 shared connections)
- [Community 187](Community_187.md) (4 shared connections)
- [Community 6](Community_6.md) (4 shared connections)
- [Community 24](Community_24.md) (2 shared connections)
- [Community 142](Community_142.md) (2 shared connections)
- [Community 499](Community_499.md) (1 shared connections)
- [Community 467](Community_467.md) (1 shared connections)
- [Community 13](Community_13.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HARDWARE_SOURCES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 43 (49%)
- INFERRED: 45 (51%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*