# Community 70

> 40 nodes

## Key Concepts

- **.read8()** (16 connections) — `src/core/Shifter.hpp`
- **Vidéo (Shifter)** (16 connections) — `docs/IMPLEMENTED.md`
- **Refermés** (12 connections) — `docs/HATARI_DIVERGENCES.md`
- **.videoCounter()** (10 connections) — `src/core/Shifter.hpp`
- **.finishFrame()** (8 connections) — `src/core/Shifter.hpp`
- **.writeShifterRes()** (8 connections) — `src/core/Shifter.hpp`
- **4. Ce qui RESTE — l'angle « précision cycle »** (8 connections) — `docs/CYCLE_ACCURACY.md`
- **2. Vidéo (GLUE, MMU, Shifter) — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`** (8 connections) — `docs/HATARI_DIVERGENCES.md`
- **.updateGlueRes()** (7 connections) — `src/core/Shifter.hpp`
- **Bug hunt multi-agents (2026-07-29)** (7 connections) — `CHANGELOG.md`
- **.recordSyncWrite()** (6 connections) — `src/core/Shifter.hpp`
- **.syncFrameEnd_()** (5 connections) — `src/core/Machine.hpp`
- **2. Vidéo / Shifter / Glue (video.c, spec512.c, conv_st.c)** (5 connections) — `docs/HATARI_MAPPING.md`
- **Synchronisation CPU dans Vector Rally et Obsession** (5 connections) — `docs/LIBRETRO.md`
- **.commitScanline()** (4 connections) — `src/core/Shifter.hpp`
- **.renderGlueFrame()** (4 connections) — `src/core/Shifter.hpp`
- **.syncCpuBus()** (4 connections) — `src/core/Shifter.hpp`
- **looksLikeMsaHeader()** (4 connections) — `src/io/Fdc.cpp`
- **Écarts voulus — ne pas réaligner** (4 connections) — `docs/HATARI_DIVERGENCES.md`
- **Validé** (4 connections) — `docs/IMPLEMENTED.md`
- **.rdShifter()** (3 connections) — `src/core/Bus.hpp`
- **.lineStoppedOver()** (3 connections) — `src/core/Shifter.hpp`
- **.writeVideoCounterByte()** (3 connections) — `src/core/Shifter.hpp`
- **.detectPhaseScroll()** (3 connections) — `src/core/Shifter.hpp`
- **A32 : l'état du compteur vidéo n'est plus écrit que par ses méthodes (2026-11-11)** (3 connections) — `CHANGELOG.md`
- *... and 15 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (13 shared connections)
- [Community 189](Community_189.md) (11 shared connections)
- [Community 396](Community_396.md) (7 shared connections)
- [Community 138](Community_138.md) (6 shared connections)
- [Community 14](Community_14.md) (5 shared connections)
- [Community 25](Community_25.md) (5 shared connections)
- [Community 13](Community_13.md) (5 shared connections)
- [Community 253](Community_253.md) (4 shared connections)
- [Community 27](Community_27.md) (3 shared connections)
- [Community 100](Community_100.md) (3 shared connections)
- [Community 321](Community_321.md) (3 shared connections)
- [Community 10](Community_10.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/CLOSURE_CHANTIER.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/LIBRETRO.md`
- `src/core/Bus.hpp`
- `src/core/Machine.hpp`
- `src/core/Shifter.hpp`
- `src/io/Fdc.cpp`

## Audit Trail

- EXTRACTED: 53 (38%)
- INFERRED: 87 (62%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*