# Community 438

> 20 nodes

## Key Concepts

- **.addBusWaitCycles()** (16 connections) — `src/core/Cpu68k.hpp`
- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (10 connections) — `CHANGELOG.md`
- **8. Blitter (blitter.c)** (10 connections) — `docs/HATARI_MAPPING.md`
- **.rebaseQuantumAndSync()** (9 connections) — `src/core/Cpu68k.hpp`
- **.inRun()** (9 connections) — `src/core/Cpu68k.hpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (7 connections) — `CHANGELOG.md`
- **.addStolenCycles()** (6 connections) — `src/core/Scheduler.hpp`
- **.onSlice()** (5 connections) — `src/core/Blitter.hpp`
- **Fdc::registerWait()** (5 connections) — `src/io/Fdc.cpp`
- **testFdcForceInterrupt()** (5 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **P1 — Timing systémique (dérives d'horloge, phase CPU↔faisceau)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.finishTransfer()** (3 connections) — `src/core/Blitter.hpp`
- **Cpu68k::addMfpWaitCycles()** (3 connections) — `src/core/Cpu68k.cpp`
- **.lineLenEnv()** (2 connections) — `src/core/Shifter.hpp`
- **main()** (2 connections) — `tests/fdc_force_interrupt_logic.cpp`
- **IACK MFP +4 cyc (raster Super Hang-On verrouillé à l'oracle) + chaîne son STE fidèle (2026-08-06/07)** (2 connections) — `CHANGELOG.md`
- **Scheduler** (1 connections)

## Relationships

- [Community 244](Community_244.md) (15 shared connections)
- [Community 27](Community_27.md) (13 shared connections)
- [Community 505](Community_505.md) (5 shared connections)
- [Community 12](Community_12.md) (3 shared connections)
- [Community 130](Community_130.md) (3 shared connections)
- [Community 95](Community_95.md) (2 shared connections)
- [Community 627](Community_627.md) (2 shared connections)
- [Community 154](Community_154.md) (2 shared connections)
- [Community 899](Community_899.md) (2 shared connections)
- [Community 9](Community_9.md) (2 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 292](Community_292.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.cpp`
- `src/core/Cpu68k.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`
- `src/io/Fdc.cpp`
- `tests/fdc_force_interrupt_logic.cpp`

## Audit Trail

- EXTRACTED: 32 (31%)
- INFERRED: 71 (69%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*