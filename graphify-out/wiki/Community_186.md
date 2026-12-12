# Community 186

> 30 nodes

## Key Concepts

- **.read8()** (16 connections) — `src/core/Shifter.hpp`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.videoCounter()** (10 connections) — `src/core/Shifter.hpp`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **envFlag()** (7 connections) — `src/core/ShifterInternal.hpp`
- **A32 — le Shifter perd 1 586 lignes, le GLUE vidéo retrouve son nom (2026-08-28)** (7 connections) — `CHANGELOG.md`
- **Bug hunt multi-agents (2026-07-29)** (7 connections) — `CHANGELOG.md`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **P3 — Comportement / protocole (IRQ, registres, resets)** (5 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **Cycle 5 (2026-08-12) — LE FIX : datation par parité d'`into` ; la démo VIT** (5 connections) — `docs/CLOSURE_CHANTIER.md`
- **Shifter::lineLenEnv()** (4 connections) — `src/core/Shifter.cpp`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **.rdShifter()** (3 connections) — `src/core/Bus.hpp`
- **.lineStoppedOver()** (3 connections) — `src/core/Shifter.hpp`
- **.renderGlueFrame()** (3 connections) — `src/core/Shifter.hpp`
- **.syncCpuBus()** (3 connections) — `src/core/Shifter.hpp`
- **A32 : l'état du compteur vidéo n'est plus écrit que par ses méthodes (2026-11-11)** (3 connections) — `CHANGELOG.md`
- **Closure (Sync) boote : datation des écritures freq/res par parité d'accès (2026-08-12)** (3 connections) — `CHANGELOG.md`
- **Cycle 8 (2026-12-05) — STE, Mega STE et WS2 : la ligne stabilisée en haute résolution seule** (3 connections) — `docs/CLOSURE_CHANTIER.md`
- **.finishFrame()** (2 connections) — `src/core/Shifter.hpp`
- **.renderGlueFrame()** (2 connections) — `src/core/Shifter.hpp`
- **.restartVideoCounter()** (2 connections) — `src/core/Shifter.hpp`
- **Passe de cohérence doc ↔ code, 3ᵉ tour (2026-08-19)** (2 connections) — `CHANGELOG.md`
- *... and 5 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (13 shared connections)
- [Community 46](Community_46.md) (6 shared connections)
- [Community 396](Community_396.md) (5 shared connections)
- [Community 130](Community_130.md) (5 shared connections)
- [Community 353](Community_353.md) (4 shared connections)
- [Community 197](Community_197.md) (4 shared connections)
- [Community 242](Community_242.md) (4 shared connections)
- [Community 662](Community_662.md) (3 shared connections)
- [Community 214](Community_214.md) (2 shared connections)
- [Community 19](Community_19.md) (2 shared connections)
- [Community 27](Community_27.md) (2 shared connections)
- [Community 155](Community_155.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Bus.hpp`
- `src/core/Shifter.cpp`
- `src/core/Shifter.hpp`
- `src/core/ShifterInternal.hpp`

## Audit Trail

- EXTRACTED: 39 (37%)
- INFERRED: 67 (63%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*