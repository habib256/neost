# Community 242

> 54 nodes

## Key Concepts

- **Machine::onHbl()** (24 connections) — `src/core/Machine.cpp`
- **.runFrame()** (22 connections) — `src/core/Machine.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (17 connections) — `DEV.md`
- **4. Ce qui RESTE — l'angle « précision cycle »** (10 connections) — `docs/CYCLE_ACCURACY.md`
- **.lineStartAt_()** (9 connections) — `src/core/Machine.hpp`
- **Machine::onRender()** (8 connections) — `src/core/Machine.cpp`
- **.videlGrid()** (8 connections) — `src/core/Shifter.hpp`
- **Chasse aux P3 ; format d'état v67 (2026-11-12)** (8 connections) — `docs/archive/CHANGELOG_0.6.md`
- **.videlLine()** (7 connections) — `src/core/Shifter.hpp`
- **TOS 2.06 : la VBL écrase le contexte sur la pile temporaire (2026-11-04)** (7 connections) — `docs/CASE_STUDIES.md`
- **Précision cycle : modèle d'ordonnancement, constantes de datation et méthode de comparaison à Hatari** (7 connections) — `docs/CYCLE_ACCURACY.md`
- **Shifter::timerBPosForLine()** (6 connections) — `src/core/VideoGlue.cpp`
- **Instruction garée (coroutine de `runFrame`)** (6 connections) — `docs/CPU_SWAP_GATE.md`
- **2. Le modèle d'Hatari (l'architecture cible)** (6 connections) — `docs/CYCLE_ACCURACY.md`
- **.endTimeslice()** (5 connections) — `src/core/Cpu68k.hpp`
- **.rollFrameInInstruction_()** (5 connections) — `src/core/Machine.hpp`
- **.firstEdgeSubAtOrAfter()** (5 connections) — `src/io/Mfp.hpp`
- **.syncFrameEnd_()** (5 connections) — `src/core/Machine.hpp`
- **.timerBPos()** (5 connections) — `src/core/Machine.hpp`
- **.timerBLinePos()** (5 connections) — `src/core/Shifter.hpp`
- **cpuHzInt()** (5 connections) — `src/core/Pacing.hpp`
- **.videlVblAt()** (4 connections) — `src/core/Shifter.hpp`
- **busHzExact()** (4 connections) — `src/core/Pacing.hpp`
- **3. Ce qui est ACQUIS (phases 0-6 + extensions)** (4 connections) — `docs/CYCLE_ACCURACY.md`
- **3.1 Ordonnanceur — du balayage linéaire au minimum tenu à jour** (4 connections) — `docs/PERFORMANCE.md`
- *... and 29 more nodes in this community*

## Relationships

- [Community 5](Community_5.md) (19 shared connections)
- [Community 7](Community_7.md) (16 shared connections)
- [Community 10](Community_10.md) (10 shared connections)
- [Community 647](Community_647.md) (9 shared connections)
- [Community 27](Community_27.md) (5 shared connections)
- [Community 6](Community_6.md) (5 shared connections)
- [Community 32](Community_32.md) (4 shared connections)
- [Community 284](Community_284.md) (4 shared connections)
- [Community 36](Community_36.md) (4 shared connections)
- [Community 13](Community_13.md) (3 shared connections)
- [Community 319](Community_319.md) (3 shared connections)
- [Community 59](Community_59.md) (2 shared connections)

## Source Files

- `DEV.md`
- `docs/CASE_STUDIES.md`
- `docs/CPU_SWAP_GATE.md`
- `docs/CYCLE_ACCURACY.md`
- `docs/PERFORMANCE.md`
- `docs/archive/CHANGELOG_0.6.md`
- `docs/archive/IMPLEMENTED_RECITS_COEUR_VIDEO.md`
- `src/core/Cpu68k.hpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.cpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/core/Shifter.hpp`
- `src/core/VideoGlue.cpp`
- `src/io/Mfp.hpp`

## Audit Trail

- EXTRACTED: 76 (42%)
- INFERRED: 105 (58%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*