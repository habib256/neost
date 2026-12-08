# Community 150

> 25 nodes

## Key Concepts

- **.reset()** (56 connections) — `src/core/Machine.hpp`
- **.hardReset()** (55 connections) — `src/core/Machine.hpp`
- **.reconfigure()** (52 connections) — `src/core/Machine.hpp`
- **Audit Hatari, passes 1 à 4 : l'inventaire et ses premiers correctifs (2026-06-15)** (23 connections) — `CHANGELOG.md`
- **.reset()** (14 connections) — `src/core/Blitter.hpp`
- **Mega ST / Mega STE — RTC, SCU, cache, SCC** (11 connections) — `docs/IMPLEMENTED.md`
- **.resetFalconIo()** (10 connections) — `src/core/Bus.hpp`
- **.abortParked_()** (10 connections) — `src/core/Machine.hpp`
- **.setMegaSteSpeed()** (9 connections) — `src/core/Cpu68k.hpp`
- **.reset()** (9 connections) — `src/core/DmaSound.hpp`
- **.megaSteReset()** (6 connections) — `src/core/Bus.hpp`
- **.reset()** (5 connections) — `src/core/PsgAdcTap.hpp`
- **9. SCC Z85C30 et SCU (Mega STE) — `Scc.cpp`, `Scu.hpp` ↔ `scc.c`, `scu_vme.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **Refermés** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.powerOnDsp()** (4 connections) — `src/core/Machine.hpp`
- **.processIack()** (4 connections) — `src/io/Scc.hpp`
- **.reset()** (4 connections) — `src/io/Scu.hpp`
- **.megaSteCacheFlush()** (3 connections) — `src/core/Bus.hpp`
- **.setSpeakerGate()** (3 connections) — `src/core/Crossbar.hpp`
- **.setTaiDelay()** (3 connections) — `src/core/DmaSound.hpp`
- **.syncState()** (3 connections) — `src/io/Scu.hpp`
- **size_t** (2 connections)
- **Bug hunt 11ᵉ passe : 24 correctifs sur six sous-systèmes, save-state v51 (2026-10-20)** (2 connections) — `CHANGELOG.md`
- **Écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 10](Community_10.md) (16 shared connections)
- [Community 6](Community_6.md) (14 shared connections)
- [Community 653](Community_653.md) (13 shared connections)
- [Community 14](Community_14.md) (9 shared connections)
- [Community 27](Community_27.md) (9 shared connections)
- [Community 447](Community_447.md) (9 shared connections)
- [Community 230](Community_230.md) (8 shared connections)
- [Community 37](Community_37.md) (7 shared connections)
- [Community 467](Community_467.md) (7 shared connections)
- [Community 402](Community_402.md) (6 shared connections)
- [Community 281](Community_281.md) (6 shared connections)
- [Community 189](Community_189.md) (5 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Crossbar.hpp`
- `src/core/DmaSound.hpp`
- `src/core/Machine.hpp`
- `src/core/PsgAdcTap.hpp`
- `src/io/Scc.hpp`
- `src/io/Scu.hpp`

## Audit Trail

- EXTRACTED: 47 (18%)
- INFERRED: 209 (82%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*