# Community 38

> 89 nodes

## Key Concepts

- **La carte, point par point** (22 connections) — `docs/LIBRETRO.md`
- **.runFrame()** (18 connections) — `src/core/Machine.hpp`
- **Modèle d'horloge (`Machine::runFrame`)** (18 connections) — `DEV.md`
- **AvTracker** (17 connections) — `src/core/Pacing.hpp`
- **testPacing()** (16 connections) — `tests/selftest_logic.cpp`
- **AudioPacer** (14 connections) — `src/core/Pacing.hpp`
- **FramingLatch** (14 connections) — `src/core/Framing.hpp`
- **Clavier, souris, joystick (ACIA 6850 / IKBD HD6301)** (11 connections) — `docs/IMPLEMENTED.md`
- **FramePacer** (10 connections) — `src/core/Pacing.hpp`
- **Règles de l'adaptateur** (10 connections) — `docs/LIBRETRO.md`
- **2026-11-24 — Frontière libretro : ce qu'un cinquième frontend exige du cœur** (9 connections) — `CHANGELOG.md`
- **Libretro — carte de la frontière** (9 connections) — `docs/LIBRETRO.md`
- **Chasse aux P3 ; format d'état v67 (2026-11-12)** (8 connections) — `CHANGELOG.md`
- **cpuHz()** (7 connections) — `src/core/Pacing.hpp`
- **Av** (6 connections) — `src/core/Pacing.hpp`
- **.rollFrameInInstruction_()** (6 connections) — `src/core/Machine.hpp`
- **.resync()** (6 connections) — `src/core/Pacing.hpp`
- **.runDue()** (6 connections) — `src/core/Pacing.hpp`
- **frameMillis()** (6 connections) — `src/core/Pacing.hpp`
- **stScancode()** (6 connections) — `src/headless/main_headless.cpp`
- **setSink()** (6 connections) — `src/util/Log.cpp`
- **Instruction garée (coroutine de `runFrame`)** (6 connections) — `docs/CPU_SWAP_GATE.md`
- **.timerBPos()** (5 connections) — `src/core/Machine.hpp`
- **.syncToRollingFrames()** (5 connections) — `src/core/Scheduler.hpp`
- **.timerBLinePos()** (5 connections) — `src/core/Shifter.hpp`
- *... and 64 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (15 shared connections)
- [Community 13](Community_13.md) (12 shared connections)
- [Community 130](Community_130.md) (9 shared connections)
- [Community 51](Community_51.md) (8 shared connections)
- [Community 653](Community_653.md) (5 shared connections)
- [Community 37](Community_37.md) (4 shared connections)
- [Community 8](Community_8.md) (4 shared connections)
- [Community 632](Community_632.md) (4 shared connections)
- [Community 39](Community_39.md) (4 shared connections)
- [Community 239](Community_239.md) (3 shared connections)
- [Community 318](Community_318.md) (3 shared connections)
- [Community 23](Community_23.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `DEV.md`
- `docs/CASE_STUDIES.md`
- `docs/CPU_SWAP_GATE.md`
- `docs/IMPLEMENTED.md`
- `docs/LIBRETRO.md`
- `src/core/EmuFiber.hpp`
- `src/core/Framing.hpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/core/Scheduler.hpp`
- `src/core/Shifter.hpp`
- `src/headless/main_headless.cpp`
- `src/util/Log.cpp`
- `src/util/Log.hpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 124 (48%)
- INFERRED: 132 (52%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*