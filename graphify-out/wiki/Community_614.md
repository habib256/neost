# Community 614

> 34 nodes

## Key Concepts

- **Ce qui est implémenté — par sous-système** (18 connections) — `docs/IMPLEMENTED.md`
- **Vidéo (Shifter)** (13 connections) — `docs/IMPLEMENTED.md`
- **4. Ce qui RESTE — l'angle « précision cycle »** (8 connections) — `docs/CYCLE_ACCURACY.md`
- **Précision cycle — modèle, acquis, restant (oracle : Hatari)** (7 connections) — `docs/CYCLE_ACCURACY.md`
- **.beamPos()** (6 connections) — `src/core/Shifter.hpp`
- **.renderTtLine()** (6 connections) — `src/core/Shifter.hpp`
- **2. Le modèle d'Hatari (l'architecture cible)** (6 connections) — `docs/CYCLE_ACCURACY.md`
- **.commitScanline()** (5 connections) — `src/core/Shifter.hpp`
- **.syncFrameEnd_()** (5 connections) — `src/core/Machine.hpp`
- **Shifter::beforeTtPaletteChange()** (4 connections) — `src/core/Shifter.cpp`
- **Shifter::commitLinesBeforeBeam()** (4 connections) — `src/core/VideoCounter.cpp`
- **3. Ce qui est ACQUIS (phases 0-6 + extensions)** (4 connections) — `docs/CYCLE_ACCURACY.md`
- **Validé** (4 connections) — `docs/IMPLEMENTED.md`
- **Geometry** (3 connections) — `tools/libretro_frontend.py`
- **Bus, bus error & cartouches de diagnostic** (3 connections) — `docs/IMPLEMENTED.md`
- **Ports, cartouches et clés** (3 connections) — `docs/IMPLEMENTED.md`
- **.glueSelfTest()** (2 connections) — `src/core/Shifter.hpp`
- **P1 — Registres vidéo STE : 2 restes** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **P2 — Restes vidéo « plan »** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **P3 — Précision « démos extrêmes »** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **FPU MC68881** (2 connections) — `docs/IMPLEMENTED.md`
- **1. Pourquoi — le timing au cycle change le comportement** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **2.1 Une horloge globale, des compteurs par instruction (`cycles.c`)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **2.2 Ordonnanceur d'événements datés (`cycInt.c`)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **2.3 Unité interne CPU↔MFP (anti-arrondi)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- *... and 9 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (6 shared connections)
- [Community 242](Community_242.md) (4 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 707](Community_707.md) (3 shared connections)
- [Community 46](Community_46.md) (2 shared connections)
- [Community 142](Community_142.md) (2 shared connections)
- [Community 10](Community_10.md) (2 shared connections)
- [Community 289](Community_289.md) (2 shared connections)
- [Community 232](Community_232.md) (2 shared connections)
- [Community 27](Community_27.md) (2 shared connections)
- [Community 151](Community_151.md) (2 shared connections)
- [Community 39](Community_39.md) (1 shared connections)

## Source Files

- `docs/CYCLE_ACCURACY.md`
- `docs/IMPLEMENTED.md`
- `src/core/Machine.hpp`
- `src/core/Shifter.cpp`
- `src/core/Shifter.hpp`
- `src/core/VideoCounter.cpp`
- `tools/libretro_frontend.py`

## Audit Trail

- EXTRACTED: 58 (66%)
- INFERRED: 30 (34%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*