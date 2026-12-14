# Community 332

> 22 nodes

## Key Concepts

- **.read8()** (16 connections) — `src/core/Shifter.hpp`
- **Vidéo (Shifter)** (16 connections) — `docs/IMPLEMENTED.md`
- **.addBusWaitCycles()** (15 connections) — `src/core/Cpu68k.hpp`
- **.videoCounter()** (9 connections) — `src/core/Shifter.hpp`
- **4. Ce qui RESTE — l'angle « précision cycle »** (8 connections) — `docs/CYCLE_ACCURACY.md`
- **A32 — le Shifter perd 1 586 lignes, le GLUE vidéo retrouve son nom (2026-08-28)** (7 connections) — `CHANGELOG.md`
- **.commitScanline()** (5 connections) — `src/core/Shifter.hpp`
- **Fdc::registerWait()** (5 connections) — `src/io/Fdc.cpp`
- **.syncCpuBus()** (4 connections) — `src/core/Shifter.hpp`
- **Shifter::syncCpuBus()** (4 connections) — `src/core/Shifter.cpp`
- **Validé** (4 connections) — `docs/IMPLEMENTED.md`
- **.rdShifter()** (3 connections) — `src/core/Bus.hpp`
- **Cpu68k::addMfpWaitCycles()** (3 connections) — `src/core/Cpu68k.cpp`
- **A32 : l'état du compteur vidéo n'est plus écrit que par ses méthodes (2026-11-11)** (3 connections) — `CHANGELOG.md`
- **P1 — Registres vidéo STE : 2 restes** (3 connections) — `docs/CYCLE_ACCURACY.md`
- **.glueSelfTest()** (2 connections) — `src/core/Shifter.hpp`
- **P3 — Précision « démos extrêmes »** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **✅ Beam-sync : CLOS (2026-07-09, complété 2026-08-06) — ex-P1 de tête** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **P2 — Blitter non-hog (`blitter.c:251,395`)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **P3 — Horloges & divers** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **Rechargement du compteur pendant VSYNC (2026-11-15)** (1 connections) — `docs/IMPLEMENTED.md`
- **Réveil STOP avec HBL préarmée (2026-11-15)** (1 connections) — `docs/IMPLEMENTED.md`

## Relationships

- [Community 27](Community_27.md) (8 shared connections)
- [Community 576](Community_576.md) (7 shared connections)
- [Community 5](Community_5.md) (6 shared connections)
- [Community 76](Community_76.md) (4 shared connections)
- [Community 10](Community_10.md) (4 shared connections)
- [Community 71](Community_71.md) (3 shared connections)
- [Community 46](Community_46.md) (3 shared connections)
- [Community 118](Community_118.md) (3 shared connections)
- [Community 13](Community_13.md) (3 shared connections)
- [Community 405](Community_405.md) (2 shared connections)
- [Community 319](Community_319.md) (2 shared connections)
- [Community 6](Community_6.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/IMPLEMENTED.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.cpp`
- `src/core/Cpu68k.hpp`
- `src/core/Shifter.cpp`
- `src/core/Shifter.hpp`
- `src/io/Fdc.cpp`

## Audit Trail

- EXTRACTED: 36 (40%)
- INFERRED: 54 (60%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*