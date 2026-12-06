# Community 408

> 25 nodes

## Key Concepts

- **Vidéo (Shifter)** (13 connections) — `docs/IMPLEMENTED.md`
- **kHblOff()** (8 connections) — `src/core/Machine.cpp`
- **4. Ce qui RESTE — l'angle « précision cycle »** (8 connections) — `docs/CYCLE_ACCURACY.md`
- **.onHbl()** (7 connections) — `src/core/Machine.hpp`
- **Précision cycle — modèle, acquis, restant (oracle : Hatari)** (7 connections) — `docs/CYCLE_ACCURACY.md`
- **2. Le modèle d'Hatari (l'architecture cible)** (6 connections) — `docs/CYCLE_ACCURACY.md`
- **.commitScanline()** (4 connections) — `src/core/Shifter.hpp`
- **Shifter::wakestate()** (4 connections) — `src/core/VideoGlue.cpp`
- **3. Ce qui est ACQUIS (phases 0-6 + extensions)** (4 connections) — `docs/CYCLE_ACCURACY.md`
- **Geometry** (3 connections) — `tools/libretro_frontend.py`
- **P1 — Registres vidéo STE : 2 restes** (3 connections) — `docs/CYCLE_ACCURACY.md`
- **.glueSelfTest()** (2 connections) — `src/core/Shifter.hpp`
- **Commentaires code (signalés au passage)** (2 connections) — `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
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
- **P3 — Précision « démos extrêmes »** (1 connections) — `docs/CYCLE_ACCURACY.md`

## Relationships

- [Community 10](Community_10.md) (4 shared connections)
- [Community 6](Community_6.md) (3 shared connections)
- [Community 5](Community_5.md) (3 shared connections)
- [Community 91](Community_91.md) (2 shared connections)
- [Community 212](Community_212.md) (2 shared connections)
- [Community 44](Community_44.md) (2 shared connections)
- [Community 62](Community_62.md) (2 shared connections)
- [Community 69](Community_69.md) (2 shared connections)
- [Community 27](Community_27.md) (2 shared connections)
- [Community 191](Community_191.md) (1 shared connections)
- [Community 252](Community_252.md) (1 shared connections)
- [Community 183](Community_183.md) (1 shared connections)

## Source Files

- `docs/CYCLE_ACCURACY.md`
- `docs/IMPLEMENTED.md`
- `docs/archive/HATARI_MAPPING_AUDIT_2026-07.md`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/core/VideoGlue.cpp`
- `tools/libretro_frontend.py`

## Audit Trail

- EXTRACTED: 35 (60%)
- INFERRED: 23 (40%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*