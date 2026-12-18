# Community 505

> 65 nodes

## Key Concepts

- **La carte, point par point** (25 connections) — `docs/LIBRETRO.md`
- **Où en est le cœur** (20 connections) — `docs/LIBRETRO.md`
- **AvTracker** (17 connections) — `src/core/Pacing.hpp`
- **FramingLatch** (16 connections) — `src/core/Framing.hpp`
- **.saveStateWithMedia()** (16 connections) — `src/core/Machine.hpp`
- **Clavier, souris, joystick (ACIA 6850 / IKBD HD6301)** (12 connections) — `docs/IMPLEMENTED.md`
- **Règles de l'adaptateur** (12 connections) — `docs/LIBRETRO.md`
- **Libretro — carte de la frontière** (10 connections) — `docs/LIBRETRO.md`
- **.setWriteOverlay()** (9 connections) — `src/io/Acsi.hpp`
- **.armAudioClocks()** (9 connections) — `src/core/Machine.hpp`
- **retro_load_game()** (9 connections) — `src/libretro/neost_libretro.cpp`
- **retro_serialize_size()** (9 connections) — `src/libretro/neost_libretro.cpp`
- **2026-11-24 — Frontière libretro : ce qu'un cinquième frontend exige du cœur** (9 connections) — `CHANGELOG.md`
- **retro_game_info** (8 connections) — `src/libretro/libretro.h`
- **.setOverlayOrigin()** (8 connections) — `src/io/Acsi.hpp`
- **Av** (6 connections) — `src/core/Pacing.hpp`
- **.setHostJournal()** (6 connections) — `src/io/GemdosHd.hpp`
- **.setMediaPathResolver()** (6 connections) — `src/io/Fdc.hpp`
- **setSink()** (6 connections) — `src/util/Log.cpp`
- **L'image : zoom adaptatif et shaders** (5 connections) — `docs/LIBRETRO.md`
- **Zoom adaptatif : ce que libretro permet** (5 connections) — `docs/LIBRETRO.md`
- **Change** (4 connections) — `src/core/Pacing.hpp`
- **.updateOverscan()** (4 connections) — `src/core/Framing.hpp`
- **.floppyCommandActive()** (4 connections) — `src/io/Fdc.hpp`
- **retro_unload_game()** (4 connections) — `src/libretro/neost_libretro.cpp`
- *... and 40 more nodes in this community*

## Relationships

- [Community 48](Community_48.md) (14 shared connections)
- [Community 303](Community_303.md) (13 shared connections)
- [Community 10](Community_10.md) (8 shared connections)
- [Community 470](Community_470.md) (7 shared connections)
- [Community 103](Community_103.md) (6 shared connections)
- [Community 541](Community_541.md) (6 shared connections)
- [Community 499](Community_499.md) (6 shared connections)
- [Community 9](Community_9.md) (5 shared connections)
- [Community 298](Community_298.md) (5 shared connections)
- [Community 292](Community_292.md) (4 shared connections)
- [Community 12](Community_12.md) (4 shared connections)
- [Community 94](Community_94.md) (4 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/IMPLEMENTED.md`
- `docs/LIBRETRO.md`
- `src/core/Bus.hpp`
- `src/core/Framing.hpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/io/Acsi.hpp`
- `src/io/FalconIde.hpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.hpp`
- `src/libretro/libretro.h`
- `src/libretro/neost_libretro.cpp`
- `src/util/Log.cpp`
- `src/util/Log.hpp`

## Audit Trail

- EXTRACTED: 101 (45%)
- INFERRED: 121 (55%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*