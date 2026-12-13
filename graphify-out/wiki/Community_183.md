# Community 183

> 69 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Cartographie Hatari ↔ NeoST — audit de correspondance** (13 connections) — `docs/HATARI_MAPPING.md`
- **.wrPsg()** (10 connections) — `src/core/Bus.hpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **.syncTo()** (9 connections) — `src/core/Scheduler.hpp`
- **10. GEMDOS HD / cartouche / RTC / SCU / joysticks (gemdos.c, cart.c, rtc.c, scu_vme.c, joy.c)** (8 connections) — `docs/HATARI_MAPPING.md`
- **Docs à corriger** (7 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.addStolenCycles()** (6 connections) — `src/core/Scheduler.hpp`
- **Prochains travaux de précision** (6 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **3. MFP 68901 (mfp.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **5. PSG / YM2149 (psg.c, sound.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **9. CPU / cycles / ordonnanceur (cycInt.c, cycles.c, clocks_timings.c, hatari-glue.c, newcpu.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.updateTimers()** (5 connections) — `src/io/Mfp.hpp`
- **.setDispatchHooks()** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **function** (5 connections)
- **P1 — Timing systémique (dérives d'horloge, phase CPU↔faisceau)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.peripheralReset()** (4 connections) — `src/core/Bus.hpp`
- **.ctz64()** (4 connections) — `src/core/Scheduler.hpp`
- **.runBlitterTo()** (4 connections) — `src/core/Scheduler.hpp`
- **USART MFP — réception (actualisé le 2026-10-18)** (4 connections) — `docs/HATARI_MAPPING.md`
- **.serialize()** (3 connections) — `src/io/GemdosHd.hpp`
- *... and 44 more nodes in this community*

## Relationships

- [Community 187](Community_187.md) (22 shared connections)
- [Community 142](Community_142.md) (12 shared connections)
- [Community 6](Community_6.md) (10 shared connections)
- [Community 214](Community_214.md) (9 shared connections)
- [Community 354](Community_354.md) (4 shared connections)
- [Community 252](Community_252.md) (4 shared connections)
- [Community 14](Community_14.md) (3 shared connections)
- [Community 7](Community_7.md) (3 shared connections)
- [Community 292](Community_292.md) (3 shared connections)
- [Community 71](Community_71.md) (3 shared connections)
- [Community 289](Community_289.md) (3 shared connections)
- [Community 13](Community_13.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_MAPPING.md`
- `docs/PERFORMANCE.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/Scheduler.hpp`
- `src/io/GemdosHd.hpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 122 (65%)
- INFERRED: 67 (35%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*