# Community 174

> 25 nodes

## Key Concepts

- **.videl()** (30 connections) — `src/core/Bus.hpp`
- **Machine::onHbl()** (24 connections) — `src/core/Machine.cpp`
- **.lineStartAt_()** (9 connections) — `src/core/Machine.hpp`
- **Machine::onRender()** (8 connections) — `src/core/Machine.cpp`
- **.videlGrid()** (8 connections) — `src/core/Shifter.hpp`
- **4. Ce qui RESTE — l'angle « précision cycle »** (8 connections) — `docs/CYCLE_ACCURACY.md`
- **.videlLine()** (7 connections) — `src/core/Shifter.hpp`
- **Shifter::finishVidelFrame()** (6 connections) — `src/core/Shifter.cpp`
- **Shifter::timerBPosForLine()** (6 connections) — `src/core/VideoGlue.cpp`
- **.commitScanline()** (5 connections) — `src/core/Shifter.hpp`
- **.syncFrameEnd_()** (5 connections) — `src/core/Machine.hpp`
- **Shifter::commitLinesBeforeBeam()** (4 connections) — `src/core/VideoCounter.cpp`
- **.videlVblAt()** (4 connections) — `src/core/Shifter.hpp`
- **.rdVidel()** (3 connections) — `src/core/Bus.hpp`
- **.videlLiveLines()** (3 connections) — `src/core/Shifter.hpp`
- **.videlStartLine()** (3 connections) — `src/core/Shifter.hpp`
- **P1 — Registres vidéo STE : 2 restes** (3 connections) — `docs/CYCLE_ACCURACY.md`
- **.falconMonitorType()** (2 connections) — `src/core/Bus.hpp`
- **.retimeVidelLine_()** (2 connections) — `src/core/Machine.hpp`
- **Videl** (2 connections)
- **P2 — Restes vidéo « plan »** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **P3 — Précision « démos extrêmes »** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **✅ Beam-sync : CLOS (2026-07-09, complété 2026-08-06) — ex-P1 de tête** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **P2 — Blitter non-hog (`blitter.c:251,395`)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **P3 — Horloges & divers** (1 connections) — `docs/CYCLE_ACCURACY.md`

## Relationships

- [Community 5](Community_5.md) (12 shared connections)
- [Community 6](Community_6.md) (10 shared connections)
- [Community 10](Community_10.md) (8 shared connections)
- [Community 14](Community_14.md) (6 shared connections)
- [Community 95](Community_95.md) (6 shared connections)
- [Community 284](Community_284.md) (4 shared connections)
- [Community 182](Community_182.md) (4 shared connections)
- [Community 543](Community_543.md) (3 shared connections)
- [Community 472](Community_472.md) (3 shared connections)
- [Community 27](Community_27.md) (3 shared connections)
- [Community 13](Community_13.md) (3 shared connections)
- [Community 757](Community_757.md) (3 shared connections)

## Source Files

- `docs/CYCLE_ACCURACY.md`
- `src/core/Bus.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.cpp`
- `src/core/Shifter.hpp`
- `src/core/VideoCounter.cpp`
- `src/core/VideoGlue.cpp`

## Audit Trail

- EXTRACTED: 53 (45%)
- INFERRED: 65 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*