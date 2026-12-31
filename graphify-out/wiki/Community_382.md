# Community 382

> 27 nodes

## Key Concepts

- **Machine::onHbl()** (24 connections) — `src/core/Machine.cpp`
- **.nativeTiming()** (13 connections) — `src/core/Shifter.hpp`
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
- **Shifter::commitLinesBeforeBeam()** (4 connections) — `src/core/VideoCounter.cpp`
- **Shifter::updateRasterWindow()** (4 connections) — `src/core/VideoCounter.cpp`
- **.videlVblAt()** (4 connections) — `src/core/Shifter.hpp`
- **.videlLiveLines()** (3 connections) — `src/core/Shifter.hpp`
- **.videlStartLine()** (3 connections) — `src/core/Shifter.hpp`
- **P1 — Registres vidéo STE : 2 restes** (3 connections) — `docs/CYCLE_ACCURACY.md`
- **.retimeVidelLine_()** (2 connections) — `src/core/Machine.hpp`
- **.setRasterWindow()** (2 connections) — `src/core/Bus.hpp`
- **P2 — Restes vidéo « plan »** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **P2 — Son DMA STE (`dmaSnd.c:737`)** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **P3 — Précision « démos extrêmes »** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **✅ Beam-sync : CLOS (2026-07-09, complété 2026-08-06) — ex-P1 de tête** (1 connections) — `docs/CYCLE_ACCURACY.md`
- *... and 2 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (17 shared connections)
- [Community 5](Community_5.md) (17 shared connections)
- [Community 10](Community_10.md) (6 shared connections)
- [Community 95](Community_95.md) (6 shared connections)
- [Community 174](Community_174.md) (5 shared connections)
- [Community 20](Community_20.md) (4 shared connections)
- [Community 757](Community_757.md) (4 shared connections)
- [Community 42](Community_42.md) (3 shared connections)
- [Community 171](Community_171.md) (3 shared connections)
- [Community 27](Community_27.md) (3 shared connections)
- [Community 541](Community_541.md) (2 shared connections)
- [Community 13](Community_13.md) (2 shared connections)

## Source Files

- `docs/CYCLE_ACCURACY.md`
- `src/core/Bus.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/core/VideoCounter.cpp`
- `src/core/VideoGlue.cpp`

## Audit Trail

- EXTRACTED: 64 (57%)
- INFERRED: 49 (43%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*