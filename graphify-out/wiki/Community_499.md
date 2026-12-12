# Community 499

> 66 nodes

## Key Concepts

- **.run()** (27 connections) — `src/core/Cpu68k.hpp`
- **Bus::peripheralReset()** (14 connections) — `src/core/Bus.cpp`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **.reset()** (13 connections) — `src/core/Blitter.hpp`
- **Cartographie Hatari ↔ NeoST — audit de correspondance** (13 connections) — `docs/HATARI_MAPPING.md`
- **Machine::stepInstruction()** (12 connections) — `src/core/Machine.cpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- **8. Blitter (blitter.c)** (11 connections) — `docs/HATARI_MAPPING.md`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **Blitter::start()** (9 connections) — `src/core/Blitter.cpp`
- **.inRun()** (9 connections) — `src/core/Cpu68k.hpp`
- **.setBlitterLine()** (9 connections) — `src/io/Mfp.hpp`
- **.noteCpuBusAccess()** (8 connections) — `src/core/Blitter.hpp`
- **Blitter::onSlice()** (8 connections) — `src/core/Blitter.cpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (8 connections) — `CHANGELOG.md`
- **10. GEMDOS HD / cartouche / RTC / SCU / joysticks (gemdos.c, cart.c, rtc.c, scu_vme.c, joy.c)** (8 connections) — `docs/HATARI_MAPPING.md`
- **testBlitterResetRetention()** (7 connections) — `tests/blitter_reset_retention_logic.cpp`
- **Cœur & boot** (7 connections) — `docs/IMPLEMENTED.md`
- **.runSlice()** (6 connections) — `src/core/Blitter.hpp`
- **.step()** (6 connections) — `tests/blitter_rmw_logic.cpp`
- **.addStolenCycles()** (6 connections) — `src/core/Scheduler.hpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (6 connections) — `CHANGELOG.md`
- **P2 — Datation d'événements localisée** (6 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- *... and 41 more nodes in this community*

## Relationships

- [Community 71](Community_71.md) (26 shared connections)
- [Community 27](Community_27.md) (22 shared connections)
- [Community 6](Community_6.md) (21 shared connections)
- [Community 467](Community_467.md) (20 shared connections)
- [Community 475](Community_475.md) (12 shared connections)
- [Community 10](Community_10.md) (11 shared connections)
- [Community 25](Community_25.md) (9 shared connections)
- [Community 19](Community_19.md) (8 shared connections)
- [Community 191](Community_191.md) (7 shared connections)
- [Community 12](Community_12.md) (5 shared connections)
- [Community 13](Community_13.md) (5 shared connections)
- [Community 4](Community_4.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `TODO.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `extern/moira/Moira/Moira.h`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Bus.cpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.hpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 119 (39%)
- INFERRED: 185 (61%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*