# Community 690

> 22 nodes

## Key Concepts

- **Refermés** (14 connections) — `docs/HATARI_DIVERGENCES.md`
- **.billCycles()** (13 connections) — `src/core/Blitter.hpp`
- **.stealBusCycles()** (10 connections) — `src/core/Bus.hpp`
- **.billDmaCycles()** (10 connections) — `src/io/Fdc.hpp`
- **Les cycles volés par le blitter avancent enfin l'horloge des timers (2026-08-25)** (10 connections) — `CHANGELOG.md`
- **.rebaseQuantumAndSync()** (9 connections) — `src/core/Cpu68k.hpp`
- **.inRun()** (9 connections) — `src/core/Cpu68k.hpp`
- **Le palier P1 de l'audit est soldé : A16-A24, neuf corrections en une passe (2026-08-27)** (7 connections) — `CHANGELOG.md`
- **12. CPU 68000 et intégration — `Cpu68k.cpp`, `extern/moira` ↔ `cpu/newcpu.c`, `gencpu.c`, `hatari-glue.c`** (7 connections) — `docs/HATARI_DIVERGENCES.md`
- **.addStolenCycles()** (6 connections) — `src/core/Scheduler.hpp`
- **P1 — Timing systémique (dérives d'horloge, phase CPU↔faisceau)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Questions du 68000** (5 connections) — `TODO.md`
- **.coreChecksum()** (3 connections) — `src/core/Cpu68k.hpp`
- **Bus prêté à un DMA, BR/BG (2026-11-11)** (3 connections) — `docs/FX68K_BENCH.md`
- **.lineLenEnv()** (2 connections) — `src/core/Shifter.hpp`
- **2026-11-30 — Moira amont : `67e7a468` → `57a7035f`** (2 connections) — `CHANGELOG.md`
- **IACK MFP +4 cyc (raster Super Hang-On verrouillé à l'oracle) + chaîne son STE fidèle (2026-08-06/07)** (2 connections) — `CHANGELOG.md`
- **Verrous du cœur : verdicts** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts voulus — ne pas réaligner** (2 connections) — `docs/HATARI_DIVERGENCES.md`
- **Scheduler** (1 connections)
- **Faux positifs** (1 connections) — `docs/HATARI_DIVERGENCES.md`
- **Écarts ouverts** (1 connections) — `docs/HATARI_DIVERGENCES.md`

## Relationships

- [Community 71](Community_71.md) (14 shared connections)
- [Community 27](Community_27.md) (10 shared connections)
- [Community 12](Community_12.md) (5 shared connections)
- [Community 130](Community_130.md) (4 shared connections)
- [Community 593](Community_593.md) (3 shared connections)
- [Community 545](Community_545.md) (2 shared connections)
- [Community 834](Community_834.md) (2 shared connections)
- [Community 20](Community_20.md) (2 shared connections)
- [Community 779](Community_779.md) (2 shared connections)
- [Community 183](Community_183.md) (1 shared connections)
- [Community 296](Community_296.md) (1 shared connections)
- [Community 14](Community_14.md) (1 shared connections)

## Source Files

- `CHANGELOG.md`
- `TODO.md`
- `docs/FX68K_BENCH.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Blitter.hpp`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`
- `src/io/Fdc.hpp`

## Audit Trail

- EXTRACTED: 30 (32%)
- INFERRED: 63 (68%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*