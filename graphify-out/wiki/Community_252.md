# Community 252

> 29 nodes

## Key Concepts

- **Ce qui est implémenté — par sous-système** (18 connections) — `docs/IMPLEMENTED.md`
- **Scu** (17 connections) — `src/io/Scu.hpp`
- **Mega ST / Mega STE — RTC, SCU, cache, SCC** (10 connections) — `docs/IMPLEMENTED.md`
- **Référence d’implémentation : composant NeoST ↔ Hatari** (7 connections) — `DEV.md`
- **persistableConfig()** (6 connections) — `src/gui/AppConfig.cpp`
- **Cœur & boot** (6 connections) — `docs/IMPLEMENTED.md`
- **9. SCC Z85C30 et SCU (Mega STE) — `Scc.cpp`, `Scu.hpp` ↔ `scc.c`, `scu_vme.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **Refermés** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.wrScu()** (4 connections) — `src/core/Bus.hpp`
- **.reset()** (4 connections) — `src/io/Scu.hpp`
- **Disque dur GEMDOS (`GemdosHd`)** (4 connections) — `DEV.md`
- **.rdScu()** (3 connections) — `src/core/Bus.hpp`
- **.processIack()** (3 connections) — `src/io/Scc.hpp`
- **.read8()** (3 connections) — `src/io/Scu.hpp`
- **.syncState()** (3 connections) — `src/io/Scu.hpp`
- **Bus, bus error & cartouches de diagnostic** (3 connections) — `docs/IMPLEMENTED.md`
- **Ports, cartouches et clés** (3 connections) — `docs/IMPLEMENTED.md`
- **.write8()** (2 connections) — `src/io/Scu.hpp`
- **Écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **FPU MC68881** (2 connections) — `docs/IMPLEMENTED.md`
- **gpr1** (1 connections) — `src/io/Scu.hpp`
- **gpr2** (1 connections) — `src/io/Scu.hpp`
- **sysInterrupter** (1 connections) — `src/io/Scu.hpp`
- **sysIntMask** (1 connections) — `src/io/Scu.hpp`
- **sysIntState** (1 connections) — `src/io/Scu.hpp`
- *... and 4 more nodes in this community*

## Relationships

- [Community 9](Community_9.md) (5 shared connections)
- [Community 20](Community_20.md) (4 shared connections)
- [Community 14](Community_14.md) (3 shared connections)
- [Community 27](Community_27.md) (3 shared connections)
- [Community 85](Community_85.md) (3 shared connections)
- [Community 7](Community_7.md) (3 shared connections)
- [Community 87](Community_87.md) (3 shared connections)
- [Community 54](Community_54.md) (2 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 699](Community_699.md) (2 shared connections)
- [Community 127](Community_127.md) (1 shared connections)
- [Community 237](Community_237.md) (1 shared connections)

## Source Files

- `DEV.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `src/core/Bus.hpp`
- `src/gui/AppConfig.cpp`
- `src/io/Scc.hpp`
- `src/io/Scu.hpp`

## Audit Trail

- EXTRACTED: 48 (54%)
- INFERRED: 41 (46%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*