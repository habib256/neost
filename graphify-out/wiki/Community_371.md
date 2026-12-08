# Community 371

> 45 nodes

## Key Concepts

- **.videl()** (21 connections) — `src/core/Bus.hpp`
- **Machine::onHbl()** (21 connections) — `src/core/Machine.cpp`
- **Modèle d'horloge (`Machine::runFrame`)** (18 connections) — `DEV.md`
- **Machine::onTimerB()** (11 connections) — `src/core/Machine.cpp`
- **Machine::retimeVidelLine_()** (10 connections) — `src/core/Machine.cpp`
- **.lineStartAt_()** (8 connections) — `src/core/Machine.hpp`
- **Machine::onRender()** (8 connections) — `src/core/Machine.cpp`
- **4. Ce qui RESTE — l'angle « précision cycle »** (8 connections) — `docs/CYCLE_ACCURACY.md`
- **.videlGrid()** (7 connections) — `src/core/Shifter.hpp`
- **.videlLine()** (7 connections) — `src/core/Shifter.hpp`
- **Précision cycle — modèle, acquis, restant (oracle : Hatari)** (7 connections) — `docs/CYCLE_ACCURACY.md`
- **.timerBStartOfLine()** (6 connections) — `src/io/Mfp.hpp`
- **.rasterLines()** (6 connections) — `src/core/Shifter.hpp`
- **Shifter::timerBPosForLine()** (6 connections) — `src/core/VideoGlue.cpp`
- **2. Le modèle d'Hatari (l'architecture cible)** (6 connections) — `docs/CYCLE_ACCURACY.md`
- **.syncFrameEnd_()** (5 connections) — `src/core/Machine.hpp`
- **.timerBPos()** (5 connections) — `src/core/Machine.hpp`
- **.timerBPosLine()** (5 connections) — `src/core/Machine.hpp`
- **.timerBLinePos()** (5 connections) — `src/core/Shifter.hpp`
- **3. Ce qui est ACQUIS (phases 0-6 + extensions)** (4 connections) — `docs/CYCLE_ACCURACY.md`
- **Geometry** (3 connections) — `tools/libretro_frontend.py`
- **.rdVidel()** (3 connections) — `src/core/Bus.hpp`
- **.wrVidel()** (3 connections) — `src/core/Bus.hpp`
- **.requestParkedAbort()** (3 connections) — `src/core/Machine.hpp`
- **.videlLiveLines()** (3 connections) — `src/core/Shifter.hpp`
- *... and 20 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (27 shared connections)
- [Community 10](Community_10.md) (19 shared connections)
- [Community 6](Community_6.md) (14 shared connections)
- [Community 14](Community_14.md) (8 shared connections)
- [Community 155](Community_155.md) (5 shared connections)
- [Community 27](Community_27.md) (5 shared connections)
- [Community 153](Community_153.md) (3 shared connections)
- [Community 102](Community_102.md) (3 shared connections)
- [Community 59](Community_59.md) (2 shared connections)
- [Community 650](Community_650.md) (2 shared connections)
- [Community 306](Community_306.md) (2 shared connections)
- [Community 632](Community_632.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/CYCLE_ACCURACY.md`
- `src/core/Bus.hpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/core/VideoGlue.cpp`
- `src/io/Mfp.hpp`
- `tools/libretro_frontend.py`

## Audit Trail

- EXTRACTED: 77 (47%)
- INFERRED: 88 (53%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*