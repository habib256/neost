# Community 474

> 24 nodes

## Key Concepts

- **Machine::onHbl()** (24 connections) — `src/core/Machine.cpp`
- **.nativeTiming()** (11 connections) — `src/core/Shifter.hpp`
- **Machine::retimeVidelLine_()** (10 connections) — `src/core/Machine.cpp`
- **.lineStartAt_()** (9 connections) — `src/core/Machine.hpp`
- **Machine::onRender()** (8 connections) — `src/core/Machine.cpp`
- **.liveLineDisplayed()** (8 connections) — `src/core/Shifter.hpp`
- **.videlGrid()** (8 connections) — `src/core/Shifter.hpp`
- **4. Ce qui RESTE — l'angle « précision cycle »** (8 connections) — `docs/CYCLE_ACCURACY.md`
- **.videlLine()** (7 connections) — `src/core/Shifter.hpp`
- **.rasterLines()** (6 connections) — `src/core/Shifter.hpp`
- **Shifter::timerBPosForLine()** (6 connections) — `src/core/VideoGlue.cpp`
- **.commitScanline()** (5 connections) — `src/core/Shifter.hpp`
- **.syncFrameEnd_()** (5 connections) — `src/core/Machine.hpp`
- **Shifter::beamLineActive()** (5 connections) — `src/core/VideoCounter.cpp`
- **.videlVblAt()** (4 connections) — `src/core/Shifter.hpp`
- **.videlLiveLines()** (3 connections) — `src/core/Shifter.hpp`
- **.videlStartLine()** (3 connections) — `src/core/Shifter.hpp`
- **P1 — Registres vidéo STE : 2 restes** (3 connections) — `docs/CYCLE_ACCURACY.md`
- **.retimeVidelLine_()** (2 connections) — `src/core/Machine.hpp`
- **P2 — Restes vidéo « plan »** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **P3 — Précision « démos extrêmes »** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **✅ Beam-sync : CLOS (2026-07-09, complété 2026-08-06) — ex-P1 de tête** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **P2 — Blitter non-hog (`blitter.c:251,395`)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **P3 — Horloges & divers** (1 connections) — `docs/CYCLE_ACCURACY.md`

## Relationships

- [Community 6](Community_6.md) (18 shared connections)
- [Community 5](Community_5.md) (14 shared connections)
- [Community 10](Community_10.md) (7 shared connections)
- [Community 803](Community_803.md) (5 shared connections)
- [Community 170](Community_170.md) (5 shared connections)
- [Community 769](Community_769.md) (4 shared connections)
- [Community 46](Community_46.md) (4 shared connections)
- [Community 272](Community_272.md) (3 shared connections)
- [Community 27](Community_27.md) (3 shared connections)
- [Community 13](Community_13.md) (3 shared connections)
- [Community 319](Community_319.md) (2 shared connections)
- [Community 49](Community_49.md) (1 shared connections)

## Source Files

- `docs/CYCLE_ACCURACY.md`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/core/VideoCounter.cpp`
- `src/core/VideoGlue.cpp`

## Audit Trail

- EXTRACTED: 60 (55%)
- INFERRED: 50 (45%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*