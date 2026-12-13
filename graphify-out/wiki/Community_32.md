# Community 32

> 64 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **Cartographie Hatari ↔ NeoST — audit de correspondance** (13 connections) — `docs/HATARI_MAPPING.md`
- **8. Blitter (blitter.c)** (11 connections) — `docs/HATARI_MAPPING.md`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **testMfpGpipComposite()** (10 connections) — `tests/mfp_gpip_composite_logic.cpp`
- **.rebaseQuantumAndSync()** (9 connections) — `src/core/Cpu68k.hpp`
- **.inRun()** (9 connections) — `src/core/Cpu68k.hpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **.syncTo()** (9 connections) — `src/core/Scheduler.hpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (8 connections) — `CHANGELOG.md`
- **.setXsintLine()** (7 connections) — `src/io/Mfp.hpp`
- **serialLoopbackSelfTest()** (7 connections) — `src/headless/main_headless.cpp`
- **.addStolenCycles()** (6 connections) — `src/core/Scheduler.hpp`
- **3. MFP 68901 (mfp.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **9. CPU / cycles / ordonnanceur (cycInt.c, cycles.c, clocks_timings.c, hatari-glue.c, newcpu.c)** (6 connections) — `docs/HATARI_MAPPING.md`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.setMfp()** (5 connections) — `src/core/DmaSound.hpp`
- **.updateTimers()** (5 connections) — `src/io/Mfp.hpp`
- **.setDispatchHooks()** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **function** (5 connections)
- **P1 — Timing systémique (dérives d'horloge, phase CPU↔faisceau)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.setHasDmaSound()** (4 connections) — `src/io/Mfp.hpp`
- *... and 39 more nodes in this community*

## Relationships

- [Community 87](Community_87.md) (26 shared connections)
- [Community 71](Community_71.md) (15 shared connections)
- [Community 102](Community_102.md) (10 shared connections)
- [Community 6](Community_6.md) (10 shared connections)
- [Community 187](Community_187.md) (8 shared connections)
- [Community 27](Community_27.md) (7 shared connections)
- [Community 10](Community_10.md) (5 shared connections)
- [Community 12](Community_12.md) (4 shared connections)
- [Community 699](Community_699.md) (4 shared connections)
- [Community 130](Community_130.md) (4 shared connections)
- [Community 24](Community_24.md) (4 shared connections)
- [Community 405](Community_405.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/PERFORMANCE.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Blitter.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/DmaSound.hpp`
- `src/core/Scheduler.hpp`
- `src/headless/main_headless.cpp`
- `src/io/Mfp.hpp`
- `tests/mfp_gpip_composite_logic.cpp`

## Audit Trail

- EXTRACTED: 122 (55%)
- INFERRED: 100 (45%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*