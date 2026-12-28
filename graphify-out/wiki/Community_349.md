# Community 349

> 25 nodes

## Key Concepts

- **.wrPsg()** (10 connections) — `src/core/Bus.hpp`
- **.ioAccessWidth()** (10 connections) — `src/core/Bus.hpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.addPsgWaitCycles()** (8 connections) — `src/core/Cpu68k.hpp`
- **MFP 68901, RTC RP5C15, YM2149 — survol** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **.rdMfp()** (7 connections) — `src/core/Bus.hpp`
- **Docs à corriger** (7 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **5. PSG / YM2149 (psg.c, sound.c)** (7 connections) — `docs/HATARI_MAPPING.md`
- **.wrMfp()** (5 connections) — `src/core/Bus.hpp`
- **.rdPsg()** (4 connections) — `src/core/Bus.hpp`
- **.addMfpWaitCycles()** (4 connections) — `src/core/Cpu68k.hpp`
- **.read8()** (4 connections) — `src/core/YM2149.hpp`
- **Faux positifs** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.checkPendingInterrupts()** (3 connections) — `src/io/Mfp.hpp`
- **docs/HATARI_DIVERGENCES.md** (3 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Refermés** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **portReadHook_** (2 connections) — `src/core/YM2149.hpp`
- **Commentaires code (signalés au passage)** (2 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **DEV.md** (2 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **3.2 MFP 68901** (2 connections) — `TODO.md`
- **CHANGELOG.md** (1 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **docs/CYCLE_ACCURACY.md** (1 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **TODO.md** (1 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 41](Community_41.md) (10 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 27](Community_27.md) (5 shared connections)
- [Community 9](Community_9.md) (5 shared connections)
- [Community 13](Community_13.md) (4 shared connections)
- [Community 6](Community_6.md) (4 shared connections)
- [Community 20](Community_20.md) (3 shared connections)
- [Community 48](Community_48.md) (2 shared connections)
- [Community 272](Community_272.md) (2 shared connections)
- [Community 802](Community_802.md) (2 shared connections)
- [Community 505](Community_505.md) (1 shared connections)
- [Community 357](Community_357.md) (1 shared connections)

## Source Files

- `TODO.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 32 (40%)
- INFERRED: 49 (60%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*