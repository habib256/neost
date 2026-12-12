# Community 191

> 70 nodes

## Key Concepts

- **Scheduler** (54 connections) — `src/core/Scheduler.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (17 connections) — `DEV.md`
- **DEV.md — Guide développeur NeoST** (14 connections) — `DEV.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **Machine::stepInstruction()** (12 connections) — `src/core/Machine.cpp`
- **Machine::runFrameBody_()** (11 connections) — `src/core/Machine.cpp`
- **.runMfpTimersTo()** (10 connections) — `src/core/Scheduler.hpp`
- **.inRun()** (9 connections) — `src/core/Cpu68k.hpp`
- **.scanNextDue()** (9 connections) — `src/core/Scheduler.hpp`
- **.syncTo()** (9 connections) — `src/core/Scheduler.hpp`
- **Blitter::onSlice()** (8 connections) — `src/core/Blitter.cpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (8 connections) — `CHANGELOG.md`
- **Architecture** (8 connections) — `DEV.md`
- **.addStolenCycles()** (6 connections) — `src/core/Scheduler.hpp`
- **StateSources** (5 connections) — `src/core/Scheduler.hpp`
- **.timerBPos()** (5 connections) — `src/core/Machine.hpp`
- **.endRun()** (5 connections) — `src/core/Scheduler.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **.timerBLinePos()** (5 connections) — `src/core/Shifter.hpp`
- **function** (5 connections)
- **P1 — Timing systémique (dérives d'horloge, phase CPU↔faisceau)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.clearPreStartWindow()** (4 connections) — `src/core/Blitter.hpp`
- **.beginFrame_()** (4 connections) — `src/core/Machine.hpp`
- **.finalizeFrame_()** (4 connections) — `src/core/Machine.hpp`
- **.rollFrameInInstruction_()** (4 connections) — `src/core/Machine.hpp`
- *... and 45 more nodes in this community*

## Relationships

- [Community 214](Community_214.md) (32 shared connections)
- [Community 6](Community_6.md) (24 shared connections)
- [Community 10](Community_10.md) (17 shared connections)
- [Community 71](Community_71.md) (10 shared connections)
- [Community 27](Community_27.md) (8 shared connections)
- [Community 26](Community_26.md) (4 shared connections)
- [Community 87](Community_87.md) (4 shared connections)
- [Community 292](Community_292.md) (3 shared connections)
- [Community 14](Community_14.md) (3 shared connections)
- [Community 95](Community_95.md) (2 shared connections)
- [Community 398](Community_398.md) (2 shared connections)
- [Community 82](Community_82.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/PERFORMANCE.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Blitter.cpp`
- `src/core/Blitter.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`

## Audit Trail

- EXTRACTED: 136 (60%)
- INFERRED: 92 (40%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*