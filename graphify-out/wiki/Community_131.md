# Community 131

> 41 nodes

## Key Concepts

- **machineHas68030()** (33 connections) — `src/core/MachineType.hpp`
- **.mmuTranslate()** (24 connections) — `src/core/Bus.hpp`
- **2. Plan mémoire figé** (18 connections) — `docs/HYPOTHESES_ST.md`
- **.peek8()** (14 connections) — `src/core/Bus.hpp`
- **.read8Slow()** (14 connections) — `src/core/Bus.hpp`
- **.busFault()** (13 connections) — `src/core/Bus.hpp`
- **.busFaultN()** (12 connections) — `src/core/Bus.hpp`
- **.normalizeAddress()** (12 connections) — `src/core/Bus.hpp`
- **memConfigForBytes()** (10 connections) — `src/core/MachineType.hpp`
- **.buildIoFault()** (9 connections) — `src/core/Bus.hpp`
- **.busFaultNSlow()** (9 connections) — `src/core/Bus.hpp`
- **.romWindowSize()** (9 connections) — `src/core/Bus.hpp`
- **.stRamWindowEnd()** (9 connections) — `src/core/Bus.hpp`
- **Plan mémoire et MMU** (9 connections) — `docs/MAME_DIVERGENCES.md`
- **.hostRamPtr()** (8 connections) — `src/core/Bus.hpp`
- **.write8Slow()** (8 connections) — `src/core/Bus.hpp`
- **.protectedBusCycle()** (8 connections) — `src/core/Bus.hpp`
- **.steCartWindow()** (8 connections) — `src/core/Bus.hpp`
- **ramBanks()** (8 connections) — `src/core/Bus.cpp`
- **.peekMapped8()** (7 connections) — `src/core/Bus.hpp`
- **.rebuildMmuCache()** (7 connections) — `src/core/Bus.hpp`
- **mmuBank0Size()** (7 connections) — `src/core/Bus.cpp`
- **Performance du cœur : ~2,4× sur la même machine, à sortie octet-identique (2026-08-02)** (7 connections) — `CHANGELOG.md`
- **.steCartRelocated()** (6 connections) — `src/core/Bus.hpp`
- **mmuFastLimit_** (5 connections) — `src/core/Bus.hpp`
- *... and 16 more nodes in this community*

## Relationships

- [Community 14](Community_14.md) (27 shared connections)
- [Community 207](Community_207.md) (24 shared connections)
- [Community 9](Community_9.md) (9 shared connections)
- [Community 399](Community_399.md) (8 shared connections)
- [Community 449](Community_449.md) (6 shared connections)
- [Community 509](Community_509.md) (6 shared connections)
- [Community 508](Community_508.md) (6 shared connections)
- [Community 218](Community_218.md) (5 shared connections)
- [Community 152](Community_152.md) (3 shared connections)
- [Community 130](Community_130.md) (3 shared connections)
- [Community 88](Community_88.md) (2 shared connections)
- [Community 314](Community_314.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HYPOTHESES_ST.md`
- `docs/IMPLEMENTED.md`
- `docs/MAME_DIVERGENCES.md`
- `docs/PERFORMANCE.md`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/MachineType.hpp`

## Audit Trail

- EXTRACTED: 83 (36%)
- INFERRED: 146 (64%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*