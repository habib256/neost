# Community 79

> 32 nodes

## Key Concepts

- **La carte, point par point** (22 connections) — `docs/LIBRETRO.md`
- **testPacing()** (16 connections) — `tests/selftest_logic.cpp`
- **FramingLatch** (14 connections) — `src/core/Framing.hpp`
- **Clavier, souris, joystick (ACIA 6850 / IKBD HD6301)** (11 connections) — `docs/IMPLEMENTED.md`
- **FramePacer** (10 connections) — `src/core/Pacing.hpp`
- **Règles de l'adaptateur** (10 connections) — `docs/LIBRETRO.md`
- **.armAudioClocks()** (9 connections) — `src/core/Machine.hpp`
- **retro_serialize_size()** (9 connections) — `src/libretro/neost_libretro.cpp`
- **2026-11-24 — Frontière libretro : ce qu'un cinquième frontend exige du cœur** (9 connections) — `CHANGELOG.md`
- **cpuHz()** (7 connections) — `src/core/Pacing.hpp`
- **.resync()** (6 connections) — `src/core/Pacing.hpp`
- **.runDue()** (6 connections) — `src/core/Pacing.hpp`
- **frameMillis()** (6 connections) — `src/core/Pacing.hpp`
- **setSink()** (6 connections) — `src/util/Log.cpp`
- **.samplesForFrame()** (5 connections) — `src/core/Pacing.hpp`
- **.due()** (5 connections) — `src/core/Pacing.hpp`
- **A28 — le servo audio et la cadence rentrent dans le cœur (2026-08-28)** (4 connections) — `CHANGELOG.md`
- **.freezeHostClocks()** (3 connections) — `src/core/Machine.hpp`
- **.fps()** (3 connections) — `src/core/Pacing.hpp`
- **.advance()** (3 connections) — `src/core/Pacing.hpp`
- **frameNanos()** (3 connections) — `src/core/Pacing.hpp`
- **.reset()** (2 connections) — `src/core/Framing.hpp`
- **.nextDueMs()** (2 connections) — `src/core/Pacing.hpp`
- **Restes de la chasse : fiches, horloge GEMDOS, STX, Android ; format d'état v65 (2026-11-12)** (2 connections) — `CHANGELOG.md`
- **latchBot** (1 connections) — `src/core/Framing.hpp`
- *... and 7 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (9 shared connections)
- [Community 139](Community_139.md) (6 shared connections)
- [Community 184](Community_184.md) (5 shared connections)
- [Community 503](Community_503.md) (5 shared connections)
- [Community 248](Community_248.md) (4 shared connections)
- [Community 18](Community_18.md) (4 shared connections)
- [Community 314](Community_314.md) (3 shared connections)
- [Community 190](Community_190.md) (3 shared connections)
- [Community 13](Community_13.md) (3 shared connections)
- [Community 177](Community_177.md) (3 shared connections)
- [Community 44](Community_44.md) (3 shared connections)
- [Community 130](Community_130.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/IMPLEMENTED.md`
- `docs/LIBRETRO.md`
- `src/core/Framing.hpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/libretro/neost_libretro.cpp`
- `src/util/Log.cpp`
- `tests/selftest_logic.cpp`

## Audit Trail

- EXTRACTED: 51 (39%)
- INFERRED: 80 (61%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*