# Community 289

> 24 nodes

## Key Concepts

- **Machine::onHbl()** (24 connections) — `src/core/Machine.cpp`
- **Vidéo (Shifter)** (16 connections) — `docs/IMPLEMENTED.md`
- **.lineStartAt_()** (9 connections) — `src/core/Machine.hpp`
- **Machine::onRender()** (8 connections) — `src/core/Machine.cpp`
- **.videlGrid()** (8 connections) — `src/core/Shifter.hpp`
- **4. Ce qui RESTE — l'angle « précision cycle »** (8 connections) — `docs/CYCLE_ACCURACY.md`
- **.videlLine()** (7 connections) — `src/core/Shifter.hpp`
- **Shifter::timerBPosForLine()** (6 connections) — `src/core/VideoGlue.cpp`
- **.commitScanline()** (5 connections) — `src/core/Shifter.hpp`
- **.syncFrameEnd_()** (5 connections) — `src/core/Machine.hpp`
- **Shifter::commitLinesBeforeBeam()** (4 connections) — `src/core/VideoCounter.cpp`
- **.videlVblAt()** (4 connections) — `src/core/Shifter.hpp`
- **Geometry** (3 connections) — `tools/libretro_frontend.py`
- **.videlLiveLines()** (3 connections) — `src/core/Shifter.hpp`
- **.videlStartLine()** (3 connections) — `src/core/Shifter.hpp`
- **.retimeVidelLine_()** (2 connections) — `src/core/Machine.hpp`
- **.glueSelfTest()** (2 connections) — `src/core/Shifter.hpp`
- **.syncCpuBus()** (2 connections) — `src/core/Shifter.hpp`
- **P1 — Registres vidéo STE : 2 restes** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **P2 — Restes vidéo « plan »** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **P3 — Précision « démos extrêmes »** (2 connections) — `docs/CYCLE_ACCURACY.md`
- **✅ Beam-sync : CLOS (2026-07-09, complété 2026-08-06) — ex-P1 de tête** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **P2 — Blitter non-hog (`blitter.c:251,395`)** (1 connections) — `docs/CYCLE_ACCURACY.md`
- **P3 — Horloges & divers** (1 connections) — `docs/CYCLE_ACCURACY.md`

## Relationships

- [Community 6](Community_6.md) (13 shared connections)
- [Community 5](Community_5.md) (11 shared connections)
- [Community 10](Community_10.md) (9 shared connections)
- [Community 242](Community_242.md) (6 shared connections)
- [Community 27](Community_27.md) (4 shared connections)
- [Community 14](Community_14.md) (4 shared connections)
- [Community 46](Community_46.md) (3 shared connections)
- [Community 86](Community_86.md) (3 shared connections)
- [Community 24](Community_24.md) (3 shared connections)
- [Community 118](Community_118.md) (2 shared connections)
- [Community 319](Community_319.md) (2 shared connections)
- [Community 287](Community_287.md) (2 shared connections)

## Source Files

- `docs/CYCLE_ACCURACY.md`
- `docs/IMPLEMENTED.md`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/core/VideoCounter.cpp`
- `src/core/VideoGlue.cpp`
- `tools/libretro_frontend.py`

## Audit Trail

- EXTRACTED: 46 (46%)
- INFERRED: 55 (54%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*