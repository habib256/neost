# Community 505

> 59 nodes

## Key Concepts

- **La carte, point par point** (25 connections) — `docs/LIBRETRO.md`
- **AvTracker** (17 connections) — `src/core/Pacing.hpp`
- **FramingLatch** (16 connections) — `src/core/Framing.hpp`
- **.saveStateWithMedia()** (16 connections) — `src/core/Machine.hpp`
- **Clavier, souris, joystick (ACIA 6850 / IKBD HD6301)** (12 connections) — `docs/IMPLEMENTED.md`
- **Règles de l'adaptateur** (12 connections) — `docs/LIBRETRO.md`
- **.switchTos()** (11 connections) — `src/core/Machine.hpp`
- **Libretro — carte de la frontière** (10 connections) — `docs/LIBRETRO.md`
- **.setWriteOverlay()** (9 connections) — `src/io/Acsi.hpp`
- **.armAudioClocks()** (9 connections) — `src/core/Machine.hpp`
- **retro_serialize_size()** (9 connections) — `src/libretro/neost_libretro.cpp`
- **2026-11-24 — Frontière libretro : ce qu'un cinquième frontend exige du cœur** (9 connections) — `CHANGELOG.md`
- **.switchTosImage()** (8 connections) — `src/core/Machine.hpp`
- **Comparaison des cœurs libretro** (7 connections) — `docs/LIBRETRO.md`
- **Mesures : coût d'un état face à une trame** (7 connections) — `docs/LIBRETRO.md`
- **Av** (6 connections) — `src/core/Pacing.hpp`
- **.setHostJournal()** (6 connections) — `src/io/GemdosHd.hpp`
- **.setFrameFiberDefault()** (6 connections) — `src/core/Machine.hpp`
- **setSink()** (6 connections) — `src/util/Log.cpp`
- **2026-11-27 — Trois passes adversariales de chasse aux défauts : cinq corrigés** (6 connections) — `CHANGELOG.md`
- **vector** (5 connections)
- **L'image : zoom adaptatif et shaders** (5 connections) — `docs/LIBRETRO.md`
- **Zoom adaptatif : ce que libretro permet** (5 connections) — `docs/LIBRETRO.md`
- **Change** (4 connections) — `src/core/Pacing.hpp`
- **.updateOverscan()** (4 connections) — `src/core/Framing.hpp`
- *... and 34 more nodes in this community*

## Relationships

- [Community 10](Community_10.md) (20 shared connections)
- [Community 48](Community_48.md) (9 shared connections)
- [Community 76](Community_76.md) (7 shared connections)
- [Community 470](Community_470.md) (6 shared connections)
- [Community 298](Community_298.md) (6 shared connections)
- [Community 290](Community_290.md) (5 shared connections)
- [Community 499](Community_499.md) (5 shared connections)
- [Community 371](Community_371.md) (4 shared connections)
- [Community 405](Community_405.md) (3 shared connections)
- [Community 70](Community_70.md) (3 shared connections)
- [Community 452](Community_452.md) (3 shared connections)
- [Community 233](Community_233.md) (3 shared connections)

## Source Files

- `CHANGELOG.md`
- `docs/IMPLEMENTED.md`
- `docs/LIBRETRO.md`
- `src/core/Framing.hpp`
- `src/core/Machine.hpp`
- `src/core/Pacing.hpp`
- `src/io/Acsi.hpp`
- `src/io/FalconIde.hpp`
- `src/io/Fdc.hpp`
- `src/io/GemdosHd.hpp`
- `src/libretro/neost_libretro.cpp`
- `src/util/Log.cpp`
- `src/util/Log.hpp`

## Audit Trail

- EXTRACTED: 93 (46%)
- INFERRED: 109 (54%)
- AMBIGUOUS: 0 (0%)

---

*Part of the graphify knowledge wiki. See [index](index.md) to navigate.*