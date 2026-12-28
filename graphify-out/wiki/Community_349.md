# Community 349

> 28 nodes

## Key Concepts

- **.wrPsg()** (10 connections) — `src/core/Bus.hpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.addPsgWaitCycles()** (8 connections) — `src/core/Cpu68k.hpp`
- **Divergences NeoST ↔ MAME — plan mémoire, bus errors, DMA, SCC** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **MFP 68901, RTC RP5C15, YM2149 — survol** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **.rdMfp()** (7 connections) — `src/core/Bus.hpp`
- **.rdStePads()** (7 connections) — `src/core/Bus.hpp`
- **Docs à corriger** (7 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **5. PSG / YM2149 (psg.c, sound.c)** (7 connections) — `docs/HATARI_MAPPING.md`
- **.wrMfp()** (5 connections) — `src/core/Bus.hpp`
- **Bus errors et décodage IO** (5 connections) — `docs/MAME_DIVERGENCES.md`
- **.rdPsg()** (4 connections) — `src/core/Bus.hpp`
- **Faux positifs** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.addMfpWaitCycles()** (3 connections) — `src/core/Cpu68k.hpp`
- **.checkPendingInterrupts()** (3 connections) — `src/io/Mfp.hpp`
- **Audit de cartographie Hatari ↔ NeoST — tables du 2026-07-08 (archive)** (3 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **docs/HATARI_DIVERGENCES.md** (3 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **2026-12-10 — Bus errors du TT et du Falcon rejoués, sources de grade A recensées** (2 connections) — `CHANGELOG.md`
- **Commentaires code (signalés au passage)** (2 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **DEV.md** (2 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Sources et usages dans NeoST** (2 connections) — `docs/HARDWARE_SOURCES.md`
- **CHANGELOG.md** (1 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **docs/CYCLE_ACCURACY.md** (1 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **TODO.md** (1 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 3 more nodes in this community*

## Relationships

- [Community 876](Community_876.md) (9 shared connections)
- [Community 14](Community_14.md) (6 shared connections)
- [Community 27](Community_27.md) (6 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 802](Community_802.md) (4 shared connections)
- [Community 244](Community_244.md) (3 shared connections)
- [Community 13](Community_13.md) (3 shared connections)
- [Community 756](Community_756.md) (2 shared connections)
- [Community 9](Community_9.md) (2 shared connections)
- [Community 232](Community_232.md) (2 shared connections)
- [Community 677](Community_677.md) (2 shared connections)
- [Community 363](Community_363.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HARDWARE_SOURCES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 40 (47%)
- INFERRED: 46 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*