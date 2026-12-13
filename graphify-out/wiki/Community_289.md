# Community 289

> 25 nodes

## Key Concepts

- **Vidéo (Shifter)** (16 connections) — `docs/IMPLEMENTED.md`
- **4. Ce qui RESTE — l'angle « précision cycle »** (8 connections) — `docs/CYCLE_ACCURACY.md`
- **Précision cycle — modèle, acquis, restant (oracle : Hatari)** (7 connections) — `docs/CYCLE_ACCURACY.md`
- **2. Le modèle d'Hatari (l'architecture cible)** (6 connections) — `docs/CYCLE_ACCURACY.md`
- **.commitScanline()** (5 connections) — `src/core/Shifter.hpp`
- **.syncFrameEnd_()** (5 connections) — `src/core/Machine.hpp`
- **.onHbl()** (4 connections) — `src/core/Machine.hpp`
- **3. Ce qui est ACQUIS (phases 0-6 + extensions)** (4 connections) — `docs/CYCLE_ACCURACY.md`
- **Geometry** (3 connections) — `tools/libretro_frontend.py`
- **.glueSelfTest()** (2 connections) — `src/core/Shifter.hpp`
- **.syncCpuBus()** (2 connections) — `src/core/Shifter.hpp`
- **P1 — Registres vidéo STE : 2 restes** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **P2 — Restes vidéo « plan »** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **P3 — Précision « démos extrêmes »** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **1. Pourquoi — le timing au cycle change le comportement** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **2.1 Une horloge globale, des compteurs par instruction (`cycles.c`)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **2.2 Ordonnanceur d'événements datés (`cycInt.c`)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **2.3 Unité interne CPU↔MFP (anti-arrondi)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **2.4 Vidéo au cycle (`video.c`)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **2.5 MFP (`mfp.c`) et FDC (`fdc.c`)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **5. Décisions rouvertes (2026-11-03)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **6. Méthode de validation** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **✅ Beam-sync : CLOS (2026-07-09, complété 2026-08-06) — ex-P1 de tête** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **P2 — Blitter non-hog (`blitter.c:251,395`)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **P3 — Horloges & divers** (1 connections) — `docs/CYCLE_ACCURACY.md`

## Relationships

- [Community 5](Community_5.md) (5 shared connections)
- [Community 10](Community_10.md) (4 shared connections)
- [Community 6](Community_6.md) (3 shared connections)
- [Community 86](Community_86.md) (3 shared connections)
- [Community 13](Community_13.md) (2 shared connections)
- [Community 46](Community_46.md) (2 shared connections)
- [Community 39](Community_39.md) (1 shared connections)
- [Community 242](Community_242.md) (1 shared connections)
- [Community 24](Community_24.md) (1 shared connections)
- [Community 232](Community_232.md) (1 shared connections)
- [Community 106](Community_106.md) (1 shared connections)
- [Community 27](Community_27.md) (1 shared connections)

## Source Files

- `docs/CYCLE_ACCURACY.md`
- `docs/IMPLEMENTED.md`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `tools/libretro_frontend.py`

## Audit Trail

- EXTRACTED: 29 (54%)
- INFERRED: 25 (46%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*