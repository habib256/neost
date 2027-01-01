# Community 71

> 23 nodes

## Key Concepts

- **.addBusWaitCycles()** (16 connections) — `src/core/Cpu68k.hpp`
- **.read8()** (16 connections) — `src/core/Shifter.hpp`
- **Vidéo (Shifter)** (15 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.videoCounter()** (9 connections) — `src/core/Shifter.hpp`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **envFlag()** (7 connections) — `src/core/ShifterInternal.hpp`
- **A32 — le Shifter perd 1 586 lignes, le GLUE vidéo retrouve son nom (2026-08-28)** (7 connections) — `CHANGELOG.md`
- **Bug hunt multi-agents (2026-07-29)** (7 connections) — `CHANGELOG.md`
- **.commitScanline()** (5 connections) — `src/core/Shifter.hpp`
- **Fdc::registerWait()** (5 connections) — `src/io/Fdc.cpp`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **.syncCpuBus()** (4 connections) — `src/core/Shifter.hpp`
- **Shifter::commitLinesBeforeBeam()** (4 connections) — `src/core/VideoCounter.cpp`
- **Shifter::lineLenEnv()** (4 connections) — `src/core/Shifter.cpp`
- **Shifter::syncCpuBus()** (4 connections) — `src/core/Shifter.cpp`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.rdShifter()** (3 connections) — `src/core/Bus.hpp`
- **.lineStoppedOver()** (3 connections) — `src/core/Shifter.hpp`
- **A32 : l'état du compteur vidéo n'est plus écrit que par ses méthodes (2026-11-11)** (3 connections) — `CHANGELOG.md`
- **.glueSelfTest()** (2 connections) — `src/core/Shifter.hpp`
- **Passe de cohérence doc ↔ code, 3ᵉ tour (2026-08-19)** (2 connections) — `CHANGELOG.md`

## Relationships

- [Community 95](Community_95.md) (13 shared connections)
- [Community 5](Community_5.md) (10 shared connections)
- [Community 27](Community_27.md) (7 shared connections)
- [Community 24](Community_24.md) (7 shared connections)
- [Community 244](Community_244.md) (5 shared connections)
- [Community 757](Community_757.md) (5 shared connections)
- [Community 396](Community_396.md) (5 shared connections)
- [Community 61](Community_61.md) (4 shared connections)
- [Community 130](Community_130.md) (4 shared connections)
- [Community 13](Community_13.md) (3 shared connections)
- [Community 10](Community_10.md) (3 shared connections)
- [Community 752](Community_752.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Shifter.cpp`
- `src/core/Shifter.hpp`
- `src/core/ShifterInternal.hpp`
- `src/core/VideoCounter.cpp`
- `src/io/Fdc.cpp`

## Audit Trail

- EXTRACTED: 39 (32%)
- INFERRED: 83 (68%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*