# Community 79

> 23 nodes

## Key Concepts

- **7. Bus, mémoire, bus error — `Bus.cpp` ↔ `ioMem*.c`, `cpu/memory.c`, `stMemory.c`** (9 connections) — `docs/HATARI_DIVERGENCES.md`
- **Divergences NeoST ↔ MAME — plan mémoire, bus errors, DMA, SCC** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **MFP 68901, RTC RP5C15, YM2149 — survol** (8 connections) — `docs/MAME_DIVERGENCES.md`
- **.rdMfp()** (7 connections) — `src/core/Bus.hpp`
- **.triggerBusError()** (7 connections) — `src/core/Cpu68k.hpp`
- **12. CPU 68000 et intégration — `Cpu68k.cpp`, `extern/moira` ↔ `cpu/newcpu.c`, `gencpu.c`, `hatari-glue.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.peripheralReset()** (6 connections) — `src/core/Bus.hpp`
- **.wrMfp()** (6 connections) — `src/core/Bus.hpp`
- **.rdStePads()** (5 connections) — `src/core/Bus.hpp`
- **.wrStePads()** (5 connections) — `src/core/Bus.hpp`
- **Bus errors et décodage IO** (5 connections) — `docs/MAME_DIVERGENCES.md`
- **Faux positifs** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.addMfpWaitCycles()** (3 connections) — `src/core/Cpu68k.hpp`
- **Refermés** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **Refermés** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Verrous du cœur : verdicts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Blitter** (1 connections) — `docs/MAME_DIVERGENCES.md`
- **Écarts qu'une source de rang supérieur tranche** (1 connections) — `docs/MAME_DIVERGENCES.md`

## Relationships

- [Community 14](Community_14.md) (8 shared connections)
- [Community 114](Community_114.md) (5 shared connections)
- [Community 27](Community_27.md) (5 shared connections)
- [Community 460](Community_460.md) (4 shared connections)
- [Community 61](Community_61.md) (4 shared connections)
- [Community 37](Community_37.md) (3 shared connections)
- [Community 6](Community_6.md) (3 shared connections)
- [Community 653](Community_653.md) (2 shared connections)
- [Community 402](Community_402.md) (2 shared connections)
- [Community 191](Community_191.md) (2 shared connections)
- [Community 118](Community_118.md) (2 shared connections)
- [Community 28](Community_28.md) (2 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/MAME_DIVERGENCES.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`

## Audit Trail

- EXTRACTED: 32 (45%)
- INFERRED: 39 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*