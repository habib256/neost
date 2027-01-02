# Community 448

> 49 nodes

## Key Concepts

- **GlueView** (25 connections) — `src/core/Shifter.hpp`
- **VideoCounter::read()** (20 connections) — `src/core/VideoCounter.cpp`
- **.read8()** (17 connections) — `src/core/Shifter.hpp`
- **.addBusWaitCycles()** (16 connections) — `src/core/Cpu68k.hpp`
- **kHblOff()** (12 connections) — `src/core/Machine.cpp`
- **.videoCounter()** (11 connections) — `src/core/Shifter.hpp`
- **2. Vidéo / Shifter / Glue — `Shifter.cpp`, `VideoGlue.cpp`, `VideoCounter.cpp` ↔ `video.c`, `spec512.c`, `conv_st.c`** (8 connections) — `docs/HATARI_MAPPING.md`
- **.writeShifterRes()** (7 connections) — `src/core/Shifter.hpp`
- **Vidéo (Shifter)** (7 connections) — `docs/IMPLEMENTED.md`
- **Bordures et GLUE** (6 connections) — `docs/IMPLEMENTED.md`
- **Frame** (5 connections) — `src/core/Shifter.hpp`
- **.syncCpuBus()** (4 connections) — `src/core/Shifter.hpp`
- **.detectPhaseScroll()** (4 connections) — `src/core/Shifter.hpp`
- **Shifter::syncCpuBus()** (4 connections) — `src/core/Shifter.cpp`
- **defaultWakeState()** (4 connections) — `src/core/VideoGlue.hpp`
- **.rdShifter()** (3 connections) — `src/core/Bus.hpp`
- **.lineStoppedOver()** (3 connections) — `src/core/Shifter.hpp`
- **A32 : l'état du compteur vidéo n'est plus écrit que par ses méthodes (2026-11-11)** (3 connections) — `docs/archive/CHANGELOG_0.6.md`
- **Wakestate WS3, branche STE, longueurs de ligne, lecture du compteur** (3 connections) — `docs/archive/IMPLEMENTED_RECITS_COEUR_VIDEO.md`
- **Shifter et pixels** (3 connections) — `docs/HATARI_DIVERGENCES.md`
- **Géométries 50/60/71 Hz** (3 connections) — `docs/IMPLEMENTED.md`
- **Spectrum 512 et palette** (3 connections) — `docs/IMPLEMENTED.md`
- **⭐ ÉTAT COURANT (posé le 2026-08-27 — lire CECI avant tout le reste)** (3 connections) — `docs/MOIRA_WINUAE_CONVERGENCE.md`
- **.blankLines()** (2 connections) — `src/core/Shifter.hpp`
- **.catchUp()** (2 connections) — `src/core/Shifter.hpp`
- *... and 24 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (15 shared connections)
- [Community 49](Community_49.md) (9 shared connections)
- [Community 27](Community_27.md) (8 shared connections)
- [Community 6](Community_6.md) (6 shared connections)
- [Community 396](Community_396.md) (4 shared connections)
- [Community 718](Community_718.md) (4 shared connections)
- [Community 244](Community_244.md) (3 shared connections)
- [Community 363](Community_363.md) (3 shared connections)
- [Community 97](Community_97.md) (3 shared connections)
- [Community 899](Community_899.md) (2 shared connections)
- [Community 14](Community_14.md) (2 shared connections)
- [Community 665](Community_665.md) (2 shared connections)

## Source Files

- `docs/HATARI_DIVERGENCES.md`
- `docs/HATARI_MAPPING.md`
- `docs/IMPLEMENTED.md`
- `docs/MOIRA_WINUAE_CONVERGENCE.md`
- `docs/archive/CHANGELOG_0.6.md`
- `docs/archive/IMPLEMENTED_RECITS_COEUR_VIDEO.md`
- `src/core/Bus.hpp`
- `src/core/Cpu68k.hpp`
- `src/core/Machine.cpp`
- `src/core/Shifter.cpp`
- `src/core/Shifter.hpp`
- `src/core/VideoCounter.cpp`
- `src/core/VideoGlue.hpp`

## Audit Trail

- EXTRACTED: 65 (44%)
- INFERRED: 84 (56%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*