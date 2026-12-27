# Community 625

> 39 nodes

## Key Concepts

- **.wrPsg()** (10 connections) — `src/core/Bus.hpp`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **.addPsgWaitCycles()** (8 connections) — `src/core/Cpu68k.hpp`
- **Divergences NeoST ↔ MAME — plan mémoire, bus errors, DMA, SCC** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **MFP 68901, RTC RP5C15, YM2149 — survol** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **3. 🔬 Fidélité au silicium, hors cœur — par puce** (8 connections) — `TODO.md`
- **.rdMfp()** (7 connections) — `src/core/Bus.hpp`
- **.rdStePads()** (7 connections) — `src/core/Bus.hpp`
- **Docs à corriger** (7 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **5. PSG / YM2149 (psg.c, sound.c)** (7 connections) — `docs/HATARI_MAPPING.md`
- **.wrMfp()** (6 connections) — `src/core/Bus.hpp`
- **Bus errors et décodage IO** (5 connections) — `docs/MAME_DIVERGENCES.md`
- **.rdPsg()** (4 connections) — `src/core/Bus.hpp`
- **.addMfpWaitCycles()** (4 connections) — `src/core/Cpu68k.hpp`
- **.checkPendingInterrupts()** (4 connections) — `src/io/Mfp.hpp`
- **.read8()** (4 connections) — `src/core/YM2149.hpp`
- **Socle matériel (2026-12-04)** (4 connections) — `docs/FALCON_BRINGUP.md`
- **Faux positifs** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.rdFalconCfg()** (3 connections) — `src/core/Bus.hpp`
- **docs/HATARI_DIVERGENCES.md** (3 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Refermés** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **.claimsFpu()** (2 connections) — `src/core/Bus.hpp`
- **portReadHook_** (2 connections) — `src/core/YM2149.hpp`
- **2026-12-10 — Bus errors du TT et du Falcon rejoués, sources de grade A recensées** (2 connections) — `CHANGELOG.md`
- **Commentaires code (signalés au passage)** (2 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- *... and 14 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (20 shared connections)
- [Community 27](Community_27.md) (7 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 802](Community_802.md) (4 shared connections)
- [Community 71](Community_71.md) (4 shared connections)
- [Community 593](Community_593.md) (3 shared connections)
- [Community 24](Community_24.md) (2 shared connections)
- [Community 85](Community_85.md) (2 shared connections)
- [Community 272](Community_272.md) (2 shared connections)
- [Community 13](Community_13.md) (2 shared connections)
- [Community 54](Community_54.md) (2 shared connections)
- [Community 95](Community_95.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `TODO.md`
- `docs/FALCON_BRINGUP.md`
- `docs/HARDWARE_SOURCES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/YM2149.hpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 53 (49%)
- INFERRED: 55 (51%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*