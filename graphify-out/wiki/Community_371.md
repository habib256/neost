# Community 371

> 30 nodes

## Key Concepts

- **Machine::onHbl()** (21 connections) — `src/core/Machine.cpp`
- **Vidéo (Shifter)** (16 connections) — `docs/IMPLEMENTED.md`
- **4. Ce qui RESTE — l'angle « précision cycle »** (8 connections) — `docs/CYCLE_ACCURACY.md`
- **kHblOff()** (7 connections) — `src/core/Machine.cpp`
- **Précision cycle — modèle, acquis, restant (oracle : Hatari)** (7 connections) — `docs/CYCLE_ACCURACY.md`
- **2. Le modèle d'Hatari (l'architecture cible)** (6 connections) — `docs/CYCLE_ACCURACY.md`
- **.syncFrameEnd_()** (5 connections) — `src/core/Machine.hpp`
- **.commitScanline()** (4 connections) — `src/core/Shifter.hpp`
- **.syncCpuBus()** (4 connections) — `src/core/Shifter.hpp`
- **3. Ce qui est ACQUIS (phases 0-6 + extensions)** (4 connections) — `docs/CYCLE_ACCURACY.md`
- **Geometry** (3 connections) — `tools/libretro_frontend.py`
- **.videlLiveLines()** (3 connections) — `src/core/Shifter.hpp`
- **.videlStartLine()** (3 connections) — `src/core/Shifter.hpp`
- **P1 — Registres vidéo STE : 2 restes** (3 connections) — `docs/CYCLE_ACCURACY.md`
- **.retimeVidelLine_()** (2 connections) — `src/core/Machine.hpp`
- **.glueSelfTest()** (2 connections) — `src/core/Shifter.hpp`
- **Commentaires code (signalés au passage)** (2 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- **P2 — Restes vidéo « plan »** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **P2 — Son DMA STE (`dmaSnd.c:737`)** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **1. Pourquoi — le timing au cycle change le comportement** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **2.1 Une horloge globale, des compteurs par instruction (`cycles.c`)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **2.2 Ordonnanceur d'événements datés (`cycInt.c`)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **2.3 Unité interne CPU↔MFP (anti-arrondi)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **2.4 Vidéo au cycle (`video.c`)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **2.5 MFP (`mfp.c`) et FDC (`fdc.c`)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- *... and 5 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (8 shared connections)
- [Community 5](Community_5.md) (6 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 27](Community_27.md) (4 shared connections)
- [Community 13](Community_13.md) (4 shared connections)
- [Community 70](Community_70.md) (3 shared connections)
- [Community 8](Community_8.md) (3 shared connections)
- [Community 154](Community_154.md) (3 shared connections)
- [Community 138](Community_138.md) (2 shared connections)
- [Community 6](Community_6.md) (2 shared connections)
- [Community 87](Community_87.md) (2 shared connections)
- [Community 256](Community_256.md) (2 shared connections)

## Source Files

- `docs/CYCLE_ACCURACY.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `tools/libretro_frontend.py`

## Audit Trail

- EXTRACTED: 38 (45%)
- INFERRED: 46 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*