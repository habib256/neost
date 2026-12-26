# Community 299

> 27 nodes

## Key Concepts

- **Scu** (17 connections) — `src/io/Scu.hpp`
- **illegalOpcodeHook()** (10 connections) — `extern/moira/Moira/MoiraInterface.h`
- **10. GEMDOS HD / cartouche / RTC / SCU / joysticks (gemdos.c, cart.c, rtc.c, scu_vme.c, joy.c)** (9 connections) — `docs/HATARI_MAPPING.md`
- **Référence d’implémentation : composant NeoST ↔ Hatari** (7 connections) — `DEV.md`
- **Disque dur GEMDOS (`GemdosHd`)** (5 connections) — `DEV.md`
- **9. SCC Z85C30 et SCU (Mega STE) — `Scc.cpp`, `Scu.hpp` ↔ `scc.c`, `scu_vme.c`** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **Refermés** (5 connections) — `docs/HATARI_DIVERGENCES.md`
- **.serialize()** (4 connections) — `src/io/GemdosHd.hpp`
- **.trap()** (4 connections) — `src/io/GemdosHd.hpp`
- **.processIack()** (4 connections) — `src/io/Scc.hpp`
- **.reset()** (4 connections) — `src/io/Scu.hpp`
- **Patch local : instruction illégale délégable (`illegalOpcodeHook`) (2026-10-01)** (4 connections) — `extern/moira/NEOST_VENDOR.md`
- **.syncState()** (3 connections) — `src/io/Scu.hpp`
- **Disque hôte GEMDOS : un appel n'est plus jamais servi deux fois (2026-10-01)** (2 connections) — `CHANGELOG.md`
- **Écarts ouverts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **.gatedLevel()** (1 connections) — `src/io/Scu.hpp`
- **gpr1** (1 connections) — `src/io/Scu.hpp`
- **gpr2** (1 connections) — `src/io/Scu.hpp`
- **sysInterrupter** (1 connections) — `src/io/Scu.hpp`
- **sysIntMask** (1 connections) — `src/io/Scu.hpp`
- **sysIntState** (1 connections) — `src/io/Scu.hpp`
- **vmeInterrupter** (1 connections) — `src/io/Scu.hpp`
- **vmeIntMask** (1 connections) — `src/io/Scu.hpp`
- **vmeIntState** (1 connections) — `src/io/Scu.hpp`
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- *... and 2 more nodes in this community*

## Relationships

- [Community 71](Community_71.md) (5 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 24](Community_24.md) (4 shared connections)
- [Community 10](Community_10.md) (4 shared connections)
- [Community 27](Community_27.md) (3 shared connections)
- [Community 17](Community_17.md) (2 shared connections)
- [Community 475](Community_475.md) (2 shared connections)
- [Community 20](Community_20.md) (2 shared connections)
- [Community 757](Community_757.md) (1 shared connections)
- [Community 784](Community_784.md) (1 shared connections)
- [Community 292](Community_292.md) (1 shared connections)
- [Community 834](Community_834.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `extern/moira/Moira/MoiraInterface.h`
- `extern/moira/NEOST_VENDOR.md`
- `src/io/GemdosHd.hpp`
- `src/io/Scc.hpp`
- `src/io/Scu.hpp`

## Audit Trail

- EXTRACTED: 34 (49%)
- INFERRED: 35 (51%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*