# Community 102

> 40 nodes

## Key Concepts

- **La carte, point par point** (22 connections) — `docs/LIBRETRO.md`
- **testPacing()** (16 connections) — `tests/selftest_logic.cpp`
- **AudioPacer** (14 connections) — `src/core/Pacing.hpp`
- **FramePacer** (10 connections) — `src/core/Pacing.hpp`
- **retro_load_game()** (9 connections) — `src/libretro/neost_libretro.cpp`
- **retro_game_info** (8 connections) — `src/libretro/libretro.h`
- **cpuHz()** (7 connections) — `src/core/Pacing.hpp`
- **.resync()** (6 connections) — `src/core/Pacing.hpp`
- **.runDue()** (6 connections) — `src/core/Pacing.hpp`
- **frameMillis()** (6 connections) — `src/core/Pacing.hpp`
- **.samplesForFrame()** (5 connections) — `src/core/Pacing.hpp`
- **.due()** (5 connections) — `src/core/Pacing.hpp`
- **retro_unload_game()** (4 connections) — `src/libretro/neost_libretro.cpp`
- **reset** (4 connections) — `src/libretro/neost_libretro.cpp`
- **A28 — le servo audio et la cadence rentrent dans le cœur (2026-08-28)** (4 connections) — `CHANGELOG.md`
- **Principe** (4 connections) — `docs/LIBRETRO.md`
- **.freezeHostClocks()** (3 connections) — `src/core/Machine.hpp`
- **.applyMasterVolume()** (3 connections) — `src/core/Pacing.hpp`
- **.fps()** (3 connections) — `src/core/Pacing.hpp`
- **.advance()** (3 connections) — `src/core/Pacing.hpp`
- **frameNanos()** (3 connections) — `src/core/Pacing.hpp`
- **audioRateOption()** (3 connections) — `src/libretro/neost_libretro.cpp`
- **.clampStereo()** (2 connections) — `src/core/Pacing.hpp`
- **.volumeSmoothed()** (2 connections) — `src/core/Pacing.hpp`
- **.nextDueMs()** (2 connections) — `src/core/Pacing.hpp`
- *... and 15 more nodes in this community*

## Relationships

- [Community 85](Community_85.md) (8 shared connections)
- [Community 496](Community_496.md) (7 shared connections)
- [Community 460](Community_460.md) (5 shared connections)
- [Community 10](Community_10.md) (4 shared connections)
- [Community 632](Community_632.md) (4 shared connections)
- [Community 18](Community_18.md) (4 shared connections)
- [Community 13](Community_13.md) (3 shared connections)
- [Community 70](Community_70.md) (3 shared connections)
- [Community 94](Community_94.md) (2 shared connections)
- [Community 62](Community_62.md) (2 shared connections)
- [Community 609](Community_609.md) (2 shared connections)
- [Community 158](Community_158.md) (2 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/LIBRETRO.md`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/libretro/libretro.h`
- `src/libretro/neost_libretro.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 69 (60%)
- INFERRED: 46 (40%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*