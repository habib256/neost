# Community 752

> 47 nodes

## Key Concepts

- **.addMfpWaitCycles()** (13 connections) — `src/core/Cpu68k.hpp`
- **.wrPsg()** (10 connections) — `src/core/Bus.hpp`
- **.addPsgWaitCycles()** (10 connections) — `src/core/Cpu68k.hpp`
- **Cycles de bus du 68030** (9 connections) — `docs/FALCON_BRINGUP.md`
- **5. PSG / YM2149 — `YM2149.cpp`, `YM2149.hpp` ↔ `psg.c`, `sound.c`** (9 connections) — `docs/HATARI_MAPPING.md`
- **MFP 68901, RTC RP5C15, YM2149 — survol** (9 connections) — `docs/MAME_DIVERGENCES.md`
- **3. 🔬 Fidélité au silicium, hors cœur — par puce** (9 connections) — `TODO.md`
- **.rdMfp()** (8 connections) — `src/core/Bus.hpp`
- **.rdStePads()** (8 connections) — `src/core/Bus.hpp`
- **Socle matériel : interruptions, COMBEL, décodage, horloges** (8 connections) — `docs/FALCON_BRINGUP.md`
- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **Divergences NeoST ↔ MAME — plan mémoire, bus errors, DMA, SCC** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **.triggerBusError()** (7 connections) — `src/core/Cpu68k.hpp`
- **.wrMfp()** (6 connections) — `src/core/Bus.hpp`
- **.wrStePads()** (6 connections) — `src/core/Bus.hpp`
- **Bus errors et décodage IO** (5 connections) — `docs/MAME_DIVERGENCES.md`
- **3.5 Disquette et disques — WD1772, DMA, ACSI** (5 connections) — `TODO.md`
- **.rdPsg()** (4 connections) — `src/core/Bus.hpp`
- **.read8()** (4 connections) — `src/core/YM2149.hpp`
- **MFP — faux positifs** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **Attentes de bus** (4 connections) — `docs/IMPLEMENTED.md`
- **.rdFalconCfg()** (3 connections) — `src/core/Bus.hpp`
- **Registres du COMBEL** (3 connections) — `docs/FALCON_BRINGUP.md`
- **Bus — refermés** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **.addAciaWaitCycles()** (2 connections) — `src/core/Cpu68k.hpp`
- *... and 22 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (15 shared connections)
- [Community 27](Community_27.md) (12 shared connections)
- [Community 899](Community_899.md) (7 shared connections)
- [Community 200](Community_200.md) (6 shared connections)
- [Community 244](Community_244.md) (5 shared connections)
- [Community 61](Community_61.md) (4 shared connections)
- [Community 158](Community_158.md) (4 shared connections)
- [Community 6](Community_6.md) (4 shared connections)
- [Community 13](Community_13.md) (3 shared connections)
- [Community 52](Community_52.md) (2 shared connections)
- [Community 225](Community_225.md) (2 shared connections)
- [Community 112](Community_112.md) (2 shared connections)

## Source Files

- `TODO.md`
- `docs/FALCON_BRINGUP.md`
- `docs/HARDWARE_SOURCES.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/archive/CHANGELOG_0.7.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/YM2149.hpp`

## Audit Trail

- EXTRACTED: 68 (48%)
- INFERRED: 75 (52%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*