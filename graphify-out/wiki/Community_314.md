# Community 314

> 22 nodes

## Key Concepts

- **.write8()** (23 connections) — `src/core/DmaSound.hpp`
- **.read8()** (9 connections) — `src/core/DmaSound.hpp`
- **.armFrameEnd()** (6 connections) — `src/core/DmaSound.hpp`
- **.updateDac()** (6 connections) — `src/core/DmaSound.hpp`
- **DmaSound::resbReset()** (6 connections) — `src/core/DmaSound.cpp`
- **.fifoRefill()** (5 connections) — `src/core/DmaSound.hpp`
- **.recordEvent()** (5 connections) — `src/core/DmaSound.hpp`
- **DmaSound::liveCounter()** (5 connections) — `src/core/DmaSound.cpp`
- **DmaSound::onHbl()** (5 connections) — `src/core/DmaSound.cpp`
- **.liveCounter()** (4 connections) — `src/core/DmaSound.hpp`
- **.rdDmaSnd()** (3 connections) — `src/core/Bus.hpp`
- **.wrDmaSnd()** (3 connections) — `src/core/Bus.hpp`
- **.catchUpMicrowire()** (3 connections) — `src/core/DmaSound.hpp`
- **.decodeMicrowire()** (3 connections) — `src/core/DmaSound.hpp`
- **.startNewFrame()** (3 connections) — `src/core/DmaSound.hpp`
- **DmaSound::fifoPull()** (3 connections) — `src/core/DmaSound.cpp`
- **Le compteur du son DMA** (3 connections) — `docs/STCPU_BENCH.md`
- **.fifoSetStereo()** (2 connections) — `src/core/DmaSound.hpp`
- **.mwMaskRead()** (2 connections) — `src/core/DmaSound.hpp`
- **fetchWindowOpen** (2 connections) — `src/core/DmaSound.hpp`
- **Systematic Error : le masque Microwire écrit en plein décalage (2026-11-11)** (2 connections) — `docs/CASE_STUDIES.md`
- **P2 — Son DMA STE (`dmaSnd.c:737`)** (2 connections) — `docs/CYCLE_ACCURACY.md`

## Relationships

- [Community 13](Community_13.md) (17 shared connections)
- [Community 54](Community_54.md) (7 shared connections)
- [Community 88](Community_88.md) (5 shared connections)
- [Community 39](Community_39.md) (5 shared connections)
- [Community 6](Community_6.md) (3 shared connections)
- [Community 352](Community_352.md) (3 shared connections)
- [Community 644](Community_644.md) (3 shared connections)
- [Community 452](Community_452.md) (2 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 508](Community_508.md) (2 shared connections)
- [Community 230](Community_230.md) (1 shared connections)
- [Community 632](Community_632.md) (1 shared connections)

## Source Files

- `docs/CASE_STUDIES.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/STCPU_BENCH.md`
- `src/core/Bus.hpp`
- `src/core/DmaSound.cpp`
- `src/core/DmaSound.hpp`

## Audit Trail

- EXTRACTED: 46 (58%)
- INFERRED: 33 (42%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*