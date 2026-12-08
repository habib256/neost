# Community 149

> 17 nodes

## Key Concepts

- **.reset()** (56 connections) — `src/core/Machine.hpp`
- **.hardReset()** (55 connections) — `src/core/Machine.hpp`
- **.reset()** (14 connections) — `src/core/Blitter.hpp`
- **Mega ST / Mega STE — RTC, SCU, cache, SCC** (11 connections) — `docs/IMPLEMENTED.md`
- **.resetFalconIo()** (10 connections) — `src/core/Bus.hpp`
- **.abortParked_()** (10 connections) — `src/core/Machine.hpp`
- **.setBlitterLine()** (10 connections) — `src/io/Mfp.hpp`
- **.setMegaSteSpeed()** (9 connections) — `src/core/Cpu68k.hpp`
- **.megaSteReset()** (5 connections) — `src/core/Bus.hpp`
- **9. SCC Z85C30 et SCU (Mega STE) — `Scc.cpp`, `Scu.hpp` ↔ `scc.c`, `scu_vme.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **Refermés** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.processIack()** (4 connections) — `src/io/Scc.hpp`
- **.reset()** (4 connections) — `src/io/Scu.hpp`
- **.setSpeakerGate()** (3 connections) — `src/core/Crossbar.hpp`
- **.syncState()** (3 connections) — `src/io/Scu.hpp`
- **Écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 653](Community_653.md) (13 shared connections)
- [Community 6](Community_6.md) (10 shared connections)
- [Community 153](Community_153.md) (10 shared connections)
- [Community 37](Community_37.md) (8 shared connections)
- [Community 10](Community_10.md) (8 shared connections)
- [Community 189](Community_189.md) (7 shared connections)
- [Community 14](Community_14.md) (6 shared connections)
- [Community 27](Community_27.md) (6 shared connections)
- [Community 281](Community_281.md) (6 shared connections)
- [Community 306](Community_306.md) (5 shared connections)
- [Community 402](Community_402.md) (5 shared connections)
- [Community 627](Community_627.md) (5 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Crossbar.hpp`
- `src/core/Machine.hpp`
- `src/io/Mfp.hpp`
- `src/io/Scc.hpp`
- `src/io/Scu.hpp`

## Audit Trail

- EXTRACTED: 31 (17%)
- INFERRED: 149 (83%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*