# Community 131

> 52 nodes

## Key Concepts

- **Cas tranchés — diagnostics de terrain** (35 connections) — `docs/CASE_STUDIES.md`
- **Modèle d'horloge (`Machine::runFrame`)** (19 connections) — `DEV.md`
- **.runFrame()** (18 connections) — `src/core/Machine.hpp`
- **.recordColorWrite()** (9 connections) — `src/core/Shifter.hpp`
- **Chasse aux P3 ; format d'état v67 (2026-11-12)** (8 connections) — `CHANGELOG.md`
- **cpuHz()** (7 connections) — `src/core/Pacing.hpp`
- **.rollFrameInInstruction_()** (6 connections) — `src/core/Machine.hpp`
- **Vroom STE : vérifier la conduite et l'arrêt audio (2026-11-05)** (6 connections) — `docs/CASE_STUDIES.md`
- **Instruction garée (coroutine de `runFrame`)** (6 connections) — `docs/CPU_SWAP_GATE.md`
- **Random** (5 connections) — `src/util/Spectrum512.cpp`
- **.timerBPos()** (5 connections) — `src/core/Machine.hpp`
- **.timerBLinePos()** (5 connections) — `src/core/Shifter.hpp`
- **Blitter** (5 connections) — `docs/IMPLEMENTED.md`
- **cpuHzInt()** (4 connections) — `src/core/Pacing.hpp`
- **TOS 2.06 : la VBL écrase le contexte sur la pile temporaire (2026-11-04)** (4 connections) — `docs/CASE_STUDIES.md`
- **Abort** (3 connections) — `src/core/EmuFiber.hpp`
- **.endTimeslice()** (3 connections) — `src/core/Cpu68k.hpp`
- **.requestParkedAbort()** (3 connections) — `src/core/Machine.hpp`
- **busHzExact()** (3 connections) — `src/core/Pacing.hpp`
- **frameNanos()** (3 connections) — `src/core/Pacing.hpp`
- **Blit HOG : la trame continue, l'hôte reprend la main (2026-11-11)** (3 connections) — `CHANGELOG.md`
- **Blit HOG long sur le web et Android (2026-11-12)** (3 connections) — `CHANGELOG.md`
- **Les bandes de Super Hang-On : UNE trame de transitoire faisait sauter le cadre pendant 0,6 s (2026-09-02)** (3 connections) — `CHANGELOG.md`
- **.yield()** (2 connections) — `src/core/EmuFiber.hpp`
- **.setWakeState()** (2 connections) — `src/core/Shifter.hpp`
- *... and 27 more nodes in this community*

## Relationships

- [Community 6](Community_6.md) (9 shared connections)
- [Community 130](Community_130.md) (7 shared connections)
- [Community 10](Community_10.md) (6 shared connections)
- [Community 71](Community_71.md) (4 shared connections)
- [Community 5](Community_5.md) (4 shared connections)
- [Community 405](Community_405.md) (4 shared connections)
- [Community 20](Community_20.md) (4 shared connections)
- [Community 27](Community_27.md) (3 shared connections)
- [Community 303](Community_303.md) (3 shared connections)
- [Community 823](Community_823.md) (3 shared connections)
- [Community 212](Community_212.md) (3 shared connections)
- [Community 592](Community_592.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/CASE_STUDIES.md`
- `docs/CPU_SWAP_GATE.md`
- `docs/IMPLEMENTED.md`
- `src/core/Cpu68k.hpp`
- `src/core/EmuFiber.hpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/core/Shifter.hpp`
- `src/util/Spectrum512.cpp`

## Audit Trail

- EXTRACTED: 65 (44%)
- INFERRED: 82 (56%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*