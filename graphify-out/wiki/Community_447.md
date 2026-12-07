# Community 447

> 29 nodes

## Key Concepts

- **.read8()** (16 connections) — `src/core/Shifter.hpp`
- **Vidéo (Shifter)** (16 connections) — `docs/IMPLEMENTED.md`
- **.onHbl()** (10 connections) — `src/core/Machine.hpp`
- **4. Ce qui RESTE — l'angle « précision cycle »** (8 connections) — `docs/CYCLE_ACCURACY.md`
- **Précision cycle — modèle, acquis, restant (oracle : Hatari)** (7 connections) — `docs/CYCLE_ACCURACY.md`
- **2. Le modèle d'Hatari (l'architecture cible)** (6 connections) — `docs/CYCLE_ACCURACY.md`
- **.commitAnchor()** (5 connections) — `src/core/Shifter.hpp`
- **.syncFrameEnd_()** (5 connections) — `src/core/Machine.hpp`
- **Shifter::commitScanline()** (5 connections) — `src/core/VideoCounter.cpp`
- **.commitScanline()** (4 connections) — `src/core/Shifter.hpp`
- **.syncCpuBus()** (4 connections) — `src/core/Shifter.hpp`
- **3. Ce qui est ACQUIS (phases 0-6 + extensions)** (4 connections) — `docs/CYCLE_ACCURACY.md`
- **Geometry** (3 connections) — `tools/libretro_frontend.py`
- **.rdShifter()** (3 connections) — `src/core/Bus.hpp`
- **P1 — Registres vidéo STE : 2 restes** (3 connections) — `docs/CYCLE_ACCURACY.md`
- **.glueSelfTest()** (2 connections) — `src/core/Shifter.hpp`
- **P2 — Restes vidéo « plan »** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **P3 — Précision « démos extrêmes »** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **1. Pourquoi — le timing au cycle change le comportement** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **2.1 Une horloge globale, des compteurs par instruction (`cycles.c`)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **2.2 Ordonnanceur d'événements datés (`cycInt.c`)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **2.3 Unité interne CPU↔MFP (anti-arrondi)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **2.4 Vidéo au cycle (`video.c`)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **2.5 MFP (`mfp.c`) et FDC (`fdc.c`)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **5. Décisions rouvertes (2026-11-03)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- *... and 4 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (7 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 161](Community_161.md) (5 shared connections)
- [Community 13](Community_13.md) (4 shared connections)
- [Community 154](Community_154.md) (4 shared connections)
- [Community 10](Community_10.md) (3 shared connections)
- [Community 138](Community_138.md) (3 shared connections)
- [Community 27](Community_27.md) (3 shared connections)
- [Community 402](Community_402.md) (2 shared connections)
- [Community 632](Community_632.md) (2 shared connections)
- [Community 571](Community_571.md) (2 shared connections)
- [Community 113](Community_113.md) (2 shared connections)

## Source Files

- `docs/CYCLE_ACCURACY.md`
- `docs/IMPLEMENTED.md`
- `src/core/Bus.hpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/core/VideoCounter.cpp`
- `tools/libretro_frontend.py`

## Audit Trail

- EXTRACTED: 41 (48%)
- INFERRED: 44 (52%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*